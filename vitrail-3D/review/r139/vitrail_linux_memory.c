/* SPDX-License-Identifier: MIT */
#include "vitrail_linux_memory.h"
#include "vitrail_read_trace.h"
#include "remesa/memory_uapi.h"
#include "remesa/render_stage_uapi.h"
#include "remesa/render_scene_uapi.h"
#include "remesa/render_context_uapi.h"
#include "remesa/render_copy_uapi.h"
#include <drm_fourcc.h>
#include <errno.h>
#include <stddef.h>
#include <stdlib.h>
#include <stdio.h>
#include <string.h>
#include <time.h>
#include <sys/ioctl.h>
_Static_assert(sizeof(struct remesa_memory_request) == 4152,
               "fixed native/i386 memory ABI");
_Static_assert(REMESA_PERSISTENT_BUFFERS <= REMESA_MEMORY_OBJECTS,
               "userspace BO pool exceeds the Linux per-file object table");
struct held {
   uint32_t id;
   size_t bytes;
   uint64_t gpu_va;
   void *cpu;
   bool write, poison, external_cpu;
};
struct remesa_linux_memory {
   int fd;
   uint64_t context, copy_operation;
   bool owned_session, bulk_read, staged, stage_owned_context,
      stage_graph_active, stage_graph_detached, stage_fill_available,
      stage_masked_available;
   uint64_t stage_last_kernel_operation, stage_graph_operation;
   struct remesa_memory_recorder recorder;
   struct held objects[REMESA_MEMORY_OBJECTS];
   struct {
      uint32_t id, action;
      uint64_t calls, bytes;
   } stage_profile[512];
   unsigned stage_profile_count;
   uint64_t private_session, private_sequence, private_operation;
   uint32_t private_maximum, private_pds_id;
   bool private_attempted, private_active, private_poison, scene_attempted;
   unsigned private_protocol;
   struct remesa_scene_probe_request scene_response;
   struct remesa_texture_qualify_request texture_response;
   struct remesa_texture_session_request texture_session_request,
      texture_session_response;
   bool texture_session_recorded;
   struct remesa_scene_packet texture_session_packet;
   struct remesa_scene_packet texture_graph_last_packet;
   uint64_t texture_session_host_operation;
   uint64_t texture_graph_serial;
   uint64_t texture_update_sequence;
   uint32_t texture_session_version;
   bool texture_graph, texture_graph_linked, texture_graph_detached;
   struct remesa_texture_vertices_request texture_update_request,
      texture_update_response;
   bool texture_update_recorded;
   unsigned scene_protocol;
   uint32_t gears_access[18];
   struct remesa_gears_scene_probe_request gears_response;
   struct remesa_matrix_submit_request matrix_response;
   bool matrix_recorded, matrix_continuous, matrix_session_open;
   uint32_t matrix_color, matrix_depth;
   struct remesa_scene_packet general_packet;
   uint64_t general_host_operation;
   uint64_t general_update_sequence;
   uint32_t general_budget, general_version;
   bool general_adapter_active, general_record, general_recorded;
   struct remesa_general_session_request general_request, general_response;
   bool general_parameter_recorded;
   struct remesa_general_parameter_request general_parameter_request,
      general_parameter_response;
};
/* No staged resource object can accidentally dispatch into the old privileged
 * endpoint even if its fd happens to be held by root. */
static int
memory_ioctl(struct remesa_linux_memory *d, unsigned long command, void *r)
{
   if (d->staged && command != DRM_IOCTL_REMESA_RENDER_STAGE &&
       command != DRM_IOCTL_REMESA_RENDER_SCENE &&
       command != DRM_IOCTL_REMESA_RENDER_COPY) {
      errno = EOPNOTSUPP;
      return -1;
   }
   if (d->staged && command == DRM_IOCTL_REMESA_RENDER_STAGE && r) {
      const struct remesa_memory_request *q = r;
      uint32_t id = q->id;
      if (q->action == REMESA_MEM_CREATE)
         id = 0;
      unsigned i = 0;
      while (i < d->stage_profile_count &&
             (d->stage_profile[i].id != id ||
              d->stage_profile[i].action != q->action))
         i++;
      if (i == d->stage_profile_count &&
          i < sizeof(d->stage_profile) / sizeof(d->stage_profile[0])) {
         d->stage_profile[i].id = id;
         d->stage_profile[i].action = q->action;
         d->stage_profile_count++;
      }
      if (i < d->stage_profile_count) {
         d->stage_profile[i].calls++;
         if (q->action == REMESA_MEM_READ || q->action == REMESA_MEM_WRITE)
            d->stage_profile[i].bytes += q->length;
         else if (q->action == REMESA_MEM_CREATE)
            d->stage_profile[i].bytes += q->bytes;
      }
   }
   uint64_t submit_begin = 0;
   if ((command == DRM_IOCTL_REMESA_TEXTURE_SESSION ||
        command == DRM_IOCTL_REMESA_RENDER_SCENE) &&
       getenv("REMESA_DRI_TRACE")) {
      struct timespec ts;
      if (!clock_gettime(CLOCK_MONOTONIC, &ts))
         submit_begin =
            (uint64_t)ts.tv_sec * 1000000u + (uint64_t)ts.tv_nsec / 1000u;
   }
   int result = ioctl(d->fd, command, r);
   const int original_errno = errno;
   if (submit_begin) {
      struct timespec ts;
      uint64_t done = 0;
      if (!clock_gettime(CLOCK_MONOTONIC, &ts))
         done = (uint64_t)ts.tv_sec * 1000000u + (uint64_t)ts.tv_nsec / 1000u;
      const struct remesa_texture_session_request *q = r;
      int saved = original_errno;
      fprintf(
         stderr,
         "HRE_SCENE_IOCTL_TIMING cmd=%#lx action=%u flags=%u ioctl_us=%llu result=%d errno=%d phase=%u retired=%u\n",
         command, q->action, q->flags,
         (unsigned long long)(done - submit_begin), result,
         result < 0 ? saved : 0, q->phase, q->retired);
      errno = saved;
   }
   if (d->staged && command == DRM_IOCTL_REMESA_RENDER_STAGE && r &&
       getenv("REMESA_DRI_TRACE")) {
      const struct remesa_memory_request *q = r;
      int saved = errno;
      fprintf(
         stderr,
         "HRE_STAGE_IOCTL fd=%d action=%u context=%llu id=%u bytes=%llu result=%d errno=%d\n",
         d->fd, q->action, (unsigned long long)q->context, q->id,
         (unsigned long long)q->bytes, result, result < 0 ? saved : 0);
      errno = saved;
   }
   if (d->staged && command == DRM_IOCTL_REMESA_RENDER_SCENE &&
       getenv("REMESA_STAGE_PROFILE")) {
      uint64_t calls = 0, bytes = 0;
      for (unsigned i = 0; i < d->stage_profile_count; i++) {
         calls += d->stage_profile[i].calls;
         bytes += d->stage_profile[i].bytes;
      }
      fprintf(stderr, "HRE_STAGE_PROFILE calls=%llu bytes=%llu result=%d ids=",
              (unsigned long long)calls, (unsigned long long)bytes, result);
      for (unsigned i = 0; i < d->stage_profile_count; i++)
         fprintf(stderr, "%u/%u:%llu/%llu,", d->stage_profile[i].id,
                 d->stage_profile[i].action,
                 (unsigned long long)d->stage_profile[i].calls,
                 (unsigned long long)d->stage_profile[i].bytes);
      fputc('\n', stderr);
      memset(d->stage_profile, 0, sizeof d->stage_profile);
      d->stage_profile_count = 0;
   }
   errno = original_errno;
   return result;
}
static struct held *
find(struct remesa_linux_memory *d, uint32_t id)
{
   for (unsigned i = 0; i < REMESA_MEMORY_OBJECTS; i++)
      if (d->objects[i].id == id && id)
         return &d->objects[i];
   return NULL;
}
static bool
texture_graph_topology_frozen(const struct remesa_linux_memory *d)
{
   return (d->staged && d->stage_graph_active && !d->stage_graph_detached) ||
          (d->private_active && d->private_protocol == 3 &&
           (!d->texture_graph || !d->texture_graph_detached));
}
static int
call(struct remesa_linux_memory *d, struct remesa_memory_request *r)
{
   struct remesa_memory_request before;
   int e;
   r->version = REMESA_MEMORY_VERSION;
   r->context = d->context;
   before = *r;
   if (d->staged && (r->action == REMESA_MEM_IMPORT_HANDLE ||
                     r->action == REMESA_MEM_IMPORT_SCANOUT))
      return EOPNOTSUPP;
   if (d->recorder.record &&
       d->recorder.record(d->recorder.priv, &before, NULL, 0, 0, true))
      return EOWNERDEAD;
   e = memory_ioctl(
      d, d->staged ? DRM_IOCTL_REMESA_RENDER_STAGE : DRM_IOCTL_REMESA_MEMORY,
      r);
   int saved_error = e < 0 ? errno : 0;
   if (d->recorder.record &&
       d->recorder.record(d->recorder.priv, &before, r, e, saved_error, false))
      return EOWNERDEAD;
   errno = saved_error;
   /* No retry, including EINTR. Any possible partial mutation poisons ownership. */
   if (e < 0) {
      /* The kernel validates active primary scanout before taking references or
   * mutating the session. A denied IMPORT_SCANOUT is therefore a clean
   * refusal, allowing Xorg to use its ordinary CPU path. Keep other EACCES
   * results ambiguous and quarantined. */
      if (r->action == REMESA_MEM_IMPORT_SCANOUT && errno == EACCES)
         return EACCES;
      return errno == EINVAL || errno == ENOTTY || errno == EOPNOTSUPP ||
                   errno == ENOENT || errno == ENOMEM || errno == ENOSPC ||
                   errno == EBUSY
                ? errno
                : EOWNERDEAD;
   }
   if (e || r->version != before.version ||
       (r->action == REMESA_MEM_OPEN && !d->staged
           ? (!r->context || before.context)
           : r->context != before.context) ||
       r->action != before.action || r->flags != before.flags ||
       r->bytes != before.bytes || r->va != before.va ||
       r->offset != before.offset || r->length != before.length ||
       r->reserved ||
       (r->action != REMESA_MEM_CREATE &&
        r->action != REMESA_MEM_IMPORT_HANDLE &&
        r->action != REMESA_MEM_IMPORT_SCANOUT && r->id != before.id) ||
       (r->action == REMESA_MEM_CREATE &&
        (!r->id || !REMESA_MEMORY_ID_GENERATION(r->id))) ||
       ((r->action == REMESA_MEM_IMPORT_HANDLE ||
         r->action == REMESA_MEM_IMPORT_SCANOUT) &&
        (!r->id || !REMESA_MEMORY_ID_GENERATION(r->id))) ||
       (r->action != REMESA_MEM_READ && r->action != REMESA_MEM_INFO &&
        memcmp(r->data, before.data, sizeof(r->data))))
      return EOWNERDEAD;
   return 0;
}
static int
simple(void *priv, uint32_t id, unsigned action)
{
   struct remesa_linux_memory *d = priv;
   struct held *b = find(d, id);
   struct remesa_memory_request r = {0};
   int e;
   if (!b)
      return EINVAL;
   if (b->poison)
      return EOWNERDEAD;
   if (b->external_cpu)
      return EBUSY;
   if (texture_graph_topology_frozen(d) &&
       (action == REMESA_MEM_PIN || action == REMESA_MEM_UNPIN ||
        action == REMESA_MEM_UNMAP || action == REMESA_MEM_DESTROY))
      return EBUSY;
   r.action = action;
   r.id = id;
   e = call(d, &r);
   if (e == EOWNERDEAD)
      b->poison = true;
   return e;
}
static int
create(void *priv, size_t bytes, uint32_t *id)
{
   struct remesa_linux_memory *d = priv;
   struct held *b = NULL;
   struct remesa_memory_request r = {0};
   int e;
   if (!id)
      return EINVAL;
   *id = 0;
   if (texture_graph_topology_frozen(d)) {
      if (getenv("REMESA_DRI_TRACE"))
         fprintf(
            stderr,
            "HRE_MEMORY_CREATE_BLOCKED graph_frozen staged=%u stage_active=%u stage_detached=%u private_active=%u protocol=%u graph=%u graph_detached=%u bytes=%zu\n",
            (unsigned)d->staged, (unsigned)d->stage_graph_active,
            (unsigned)d->stage_graph_detached, (unsigned)d->private_active,
            d->private_protocol, (unsigned)d->texture_graph,
            (unsigned)d->texture_graph_detached, bytes);
      return EBUSY;
   }
   /* Match the qualified Linux service, before issuing any mutation. */
   if (!bytes || bytes % 4096 || bytes > 128u * 1024u * 1024u)
      return EINVAL;
   for (unsigned i = 0; i < REMESA_MEMORY_OBJECTS; i++)
      if (!d->objects[i].id && !d->objects[i].poison) {
         b = &d->objects[i];
         break;
      }
   if (!b)
      return ENOSPC;
   r.action = REMESA_MEM_CREATE;
   r.bytes = bytes;
   e = call(d, &r);
   if (e) {
      if (e == EOWNERDEAD)
         b->poison = true;
      return e;
   }
   if (find(d, r.id)) {
      b->poison = true;
      return EOWNERDEAD;
   }
   b->id = r.id;
   b->bytes = bytes;
   *id = r.id;
   return 0;
}
static int
pin(void *d, uint32_t id)
{
   return simple(d, id, REMESA_MEM_PIN);
}
static int
unpin(void *d, uint32_t id)
{
   return simple(d, id, REMESA_MEM_UNPIN);
}
static int
sync_device(void *d, uint32_t id)
{
   return simple(d, id, REMESA_MEM_SYNC);
}
static int
destroy(void *priv, uint32_t id)
{
   struct remesa_linux_memory *d = priv;
   struct held *b = find(d, id);
   int e;
   if (!b)
      return EINVAL;
   if (b->cpu || b->external_cpu)
      return EBUSY;
   e = simple(d, id, REMESA_MEM_DESTROY);
   if (!e)
      memset(b, 0, sizeof(*b));
   return e;
}
static int
gpu_map(void *priv, uint32_t id, uint64_t va, size_t bytes)
{
   struct remesa_linux_memory *d = priv;
   struct held *b = find(d, id);
   struct remesa_memory_request r = {0};
   int e;
   if (!b || bytes != b->bytes)
      return EINVAL;
   if (b->poison)
      return EOWNERDEAD;
   /* Qualified SGX MMU virtual addresses are 32-bit, despite the wide UAPI. */
   if (texture_graph_topology_frozen(d))
      return EBUSY;
   if (!va || va % 4096 || va >= UINT64_C(0x100000000) ||
       bytes > UINT64_C(0x100000000) - va)
      return EINVAL;
   if (b->gpu_va || b->cpu || b->external_cpu)
      return EBUSY;
   r.action = REMESA_MEM_MAP;
   r.id = id;
   r.va = va;
   e = call(d, &r);
   if (e == EOWNERDEAD)
      b->poison = true;
   if (!e)
      b->gpu_va = va;
   return e;
}
static int
gpu_unmap(void *d, uint32_t id, uint64_t va, size_t bytes)
{
   struct held *b = find(d, id);
   int e;
   if (!b || bytes != b->bytes || !va || va != b->gpu_va)
      return EINVAL;
   if (b->cpu || b->external_cpu)
      return EBUSY;
   if (((struct remesa_linux_memory *)d)->matrix_session_open &&
       (id == ((struct remesa_linux_memory *)d)->matrix_color ||
        id == ((struct remesa_linux_memory *)d)->matrix_depth)) {
      e = remesa_linux_memory_matrix_close(d);
      if (e)
         return e;
   }
   e = simple(d, id, REMESA_MEM_UNMAP);
   if (!e)
      b->gpu_va = 0;
   return e;
}
static int
transfer(struct remesa_linux_memory *d, struct held *b, bool write)
{
   const bool trace = !write && remesa_read_trace_enabled();
   const uint64_t start = remesa_read_trace_clock(trace);
   size_t attempted = 0, completed = 0, bytes = 0;
   int result = 0;
   for (size_t off = 0; off < b->bytes; off += REMESA_MEMORY_CHUNK) {
      struct remesa_memory_request r = {0};
      int e;
      r.action = write ? REMESA_MEM_WRITE : REMESA_MEM_READ;
      r.id = b->id;
      r.offset = off;
      r.length = b->bytes - off > REMESA_MEMORY_CHUNK
                    ? REMESA_MEMORY_CHUNK
                    : (uint32_t)(b->bytes - off);
      if (write)
         memcpy(r.data, (char *)b->cpu + off, r.length);
      if (trace)
         attempted++;
      e = call(d, &r);
      if (e) {
         b->poison = true;
         result = EOWNERDEAD;
         break;
      }
      if (!write)
         memcpy((char *)b->cpu + off, r.data, r.length);
      if (trace) {
         completed++;
         bytes += r.length;
      }
   }
   if (trace) {
      const int saved = errno;
      fprintf(stderr, "HRE_READ_TRANSFER staged=%u context=%llu bo=%u path=chunk attempted=%zu completed=%zu bytes=%zu bo_bytes=%zu total_us=%lld errno=%d\n",
              (unsigned)d->staged, (unsigned long long)d->context, b->id,
              attempted, completed, bytes, b->bytes,
              remesa_read_trace_elapsed(start, remesa_read_trace_clock(true)), result);
      errno = saved;
   }
   return result;
}
_Static_assert(sizeof(struct remesa_memory_bulk_read_request) == 64,
               "fixed CPU bulk READ ABI");
_Static_assert(offsetof(struct remesa_memory_bulk_read_request, copied_bytes) ==
                  48,
               "bulk READ response prefix");
int
remesa_linux_memory_bulk_read_enable(struct remesa_linux_memory *d, bool enable)
{
   if (!d)
      return EINVAL;
   if (d->private_poison)
      return EOWNERDEAD;
   if (d->recorder.record || d->staged)
      return EOPNOTSUPP;
   for (unsigned i = 0; i < REMESA_MEMORY_OBJECTS; i++) {
      if (d->objects[i].poison)
         return EOWNERDEAD;
      if (d->objects[i].cpu || d->objects[i].external_cpu)
         return EBUSY;
   }
   d->bulk_read = enable;
   return 0;
}
static int
bulk_read(struct remesa_linux_memory *d, struct held *b)
{
   struct remesa_memory_bulk_read_request
      r = {.version = REMESA_MEMORY_BULK_READ_VERSION,
           .id = b->id,
           .context = d->context,
           .bytes = b->bytes,
           .destination = (uint64_t)(uintptr_t)b->cpu},
      before = r;
   int e = memory_ioctl(d, DRM_IOCTL_REMESA_MEMORY_BULK_READ, &r);
   /* Even ENOTTY/ENOMEM/EINTR can never silently select another transport after
  * entry. The caller's lease/mirror stay retained exactly like failed READ. */
   if (e ||
       memcmp(&r, &before,
              offsetof(struct remesa_memory_bulk_read_request, copied_bytes)) ||
       r.copied_bytes != before.bytes || r.error || r.reserved_output) {
      b->poison = true;
      return EOWNERDEAD;
   }
   return 0;
}
static int
cpu_map(void *priv, uint32_t id, bool write, void **out)
{
   struct remesa_linux_memory *d = priv;
   struct held *b = find(d, id);
   struct remesa_memory_request r = {0};
   int e;
   if (!out || !b)
      return EINVAL;
   *out = NULL;
   if (b->poison)
      return EOWNERDEAD;
   if (b->cpu || b->external_cpu)
      return EBUSY;
   const bool trace = !write && remesa_read_trace_enabled();
   b->cpu = malloc(b->bytes);
   if (!b->cpu)
      return ENOMEM;
   r.action = REMESA_MEM_LEASE;
   r.id = id;
   r.flags = write;
   const uint64_t t = remesa_read_trace_clock(trace);
   e = call(d, &r);
   if (trace) {
      const int saved = errno;
      fprintf(stderr, "HRE_READ_LEASE staged=%u context=%llu bo=%u op=lease bo_bytes=%zu total_us=%lld errno=%d\n",
              (unsigned)d->staged, (unsigned long long)d->context, id, b->bytes,
              remesa_read_trace_elapsed(t, remesa_read_trace_clock(true)), e);
      errno = saved;
   }
   if (e) {
      free(b->cpu);
      b->cpu = NULL;
      if (e == EOWNERDEAD)
         b->poison = true;
      return e;
   }
   b->write = write;
   const bool use_bulk = d->bulk_read && b->bytes <= REMESA_MEMORY_BULK_READ_MAX_BYTES;
   const uint64_t t_bulk = remesa_read_trace_clock(trace && use_bulk);
   e = use_bulk ? bulk_read(d, b) : transfer(d, b, false);
   if (trace && use_bulk) {
      const int saved = errno;
      fprintf(stderr, "HRE_READ_TRANSFER staged=%u context=%llu bo=%u path=bulk attempted=1 completed=%u bytes=%zu bo_bytes=%zu total_us=%lld errno=%d\n",
              (unsigned)d->staged, (unsigned long long)d->context, b->id,
              (unsigned)!e, e ? (size_t)0 : b->bytes, b->bytes,
              remesa_read_trace_elapsed(t_bulk, remesa_read_trace_clock(true)), e);
      errno = saved;
   }
   if (e)
      return e;
   *out = b->cpu;
   return 0;
}
static int
cpu_unmap(void *priv, uint32_t id, bool write)
{
   struct remesa_linux_memory *d = priv;
   struct held *b = find(d, id);
   int e;
   if (!b || !b->cpu || write != b->write)
      return EINVAL;
   if (b->poison)
      return EOWNERDEAD;
   if (write) {
      e = transfer(d, b, true);
      if (e)
         return e;
   }
   const bool trace = !write && remesa_read_trace_enabled();
   const uint64_t t = remesa_read_trace_clock(trace);
   e = simple(d, id, REMESA_MEM_UNLEASE);
   if (trace) {
      const int saved = errno;
      fprintf(stderr, "HRE_READ_LEASE staged=%u context=%llu bo=%u op=unlease bo_bytes=%zu total_us=%lld errno=%d\n",
              (unsigned)d->staged, (unsigned long long)d->context, id, b->bytes,
              remesa_read_trace_elapsed(t, remesa_read_trace_clock(true)), e);
      errno = saved;
   }
   if (e) {
      b->poison = true;
      return EOWNERDEAD;
   }
   free(b->cpu);
   b->cpu = NULL;
   return 0;
}
static enum remesa_dispatch
dispatch(void *d, const struct remesa_gpu_submit *s)
{
   (void)d;
   (void)s;
   return REMESA_NOT_ISSUED;
}
static int
poll_receipt(void *d, uint64_t c, uint64_t op, uint64_t ns,
             struct remesa_gpu_receipt *r)
{
   (void)d;
   (void)c;
   (void)op;
   (void)ns;
   (void)r;
   return EOPNOTSUPP;
}
static int
release(void *d, uint64_t c, uint64_t op)
{
   (void)d;
   (void)c;
   (void)op;
   return EOPNOTSUPP;
}
static int
import_scanout_op(void *priv, uint32_t fb_id, uint32_t handle, uint32_t width,
                  uint32_t height, uint32_t pitch, uint32_t *id, size_t *bytes)
{
   struct remesa_memory_scanout s = {.handle = handle,
                                     .framebuffer_id = fb_id,
                                     .width = width,
                                     .height = height,
                                     .pitch = pitch,
                                     .format = DRM_FORMAT_XRGB8888};
   return remesa_linux_memory_import_scanout(priv, &s, id, bytes);
}
static int
external_cpu_begin_op(void *priv, uint32_t id, bool write)
{
   return remesa_linux_memory_external_cpu_begin(priv, id, write);
}
static int
external_cpu_end_op(void *priv, uint32_t id, bool write)
{
   return remesa_linux_memory_external_cpu_end(priv, id, write);
}
static const struct remesa_persistent_ops ops = {
   .create = create,
   .import_scanout = import_scanout_op,
   .external_cpu_begin = external_cpu_begin_op,
   .external_cpu_end = external_cpu_end_op,
   .pin = pin,
   .gpu_map = gpu_map,
   .gpu_unmap = gpu_unmap,
   .unpin = unpin,
   .destroy = destroy,
   .cpu_map = cpu_map,
   .cpu_unmap = cpu_unmap,
   .sync_for_device = sync_device,
   .dispatch = dispatch,
   .poll = poll_receipt,
   .release = release};
const struct remesa_persistent_ops *
remesa_linux_memory_ops(void)
{
   return &ops;
}
int
remesa_linux_memory_attach(int fd, uint64_t context,
                           struct remesa_linux_memory **out)
{
   struct remesa_linux_memory *d;
   if (!out || fd < 0 || !context)
      return EINVAL;
   *out = NULL;
   d = calloc(1, sizeof(*d));
   if (!d)
      return ENOMEM;
   d->fd = fd;
   d->context = context;
   *out = d;
   return 0;
}
int
remesa_linux_memory_begin_recorded(int fd, struct remesa_linux_memory **out,
                                   const struct remesa_memory_recorder *recorder)
{
   struct remesa_linux_memory *d;
   struct remesa_memory_request r = {0};
   int e;
   if (!out || fd < 0)
      return EINVAL;
   *out = NULL;
   d = calloc(1, sizeof(*d));
   if (!d)
      return ENOMEM;
   d->fd = fd;
   if (recorder)
      d->recorder = *recorder;
   r.action = REMESA_MEM_OPEN;
   e = call(d, &r);
   if (e) { /* A corrupted/uncertain OPEN may own mappings: retain fd externally. */
      free(d);
      return e;
   }
   d->context = r.context;
   d->owned_session = true;
   *out = d;
   return 0;
}
/* Borrow an already-created context from the exact render fd. Resource-only
 * transport: never select this as a working native renderer. The caller
 * retains ownership of fd/context, including on ambiguous OPEN/CLOSE. */
int
remesa_linux_memory_begin_staged(int fd, uint64_t context,
                                 struct remesa_linux_memory **out)
{
   struct remesa_linux_memory *d;
   struct remesa_memory_request r = {0};
   int e;
   if (!out || fd < 0 || !context)
      return EINVAL;
   *out = NULL;
   d = calloc(1, sizeof(*d));
   if (!d)
      return ENOMEM;
   d->fd = fd;
   d->context = context;
   d->staged = true;
   r.action = REMESA_MEM_OPEN;
   e = call(d, &r);
   if (e) {
      free(d);
      return e;
   }
   d->owned_session = true;
   *out = d;
   return 0;
}
static int
render_context_exchange(int fd, unsigned action, uint64_t *context)
{
   struct remesa_render_context_request r = {
      .version = REMESA_RENDER_CONTEXT_VERSION,
      .action = action,
      .context = *context};
   int e = ioctl(fd, DRM_IOCTL_REMESA_RENDER_CONTEXT, &r);
   if (e < 0) {
      int why = errno;
      return why == EINVAL || why == EOPNOTSUPP || why == ENOTTY ||
                   why == EACCES || why == EBUSY
                ? why
                : EOWNERDEAD;
   }
   if (e || r.version != REMESA_RENDER_CONTEXT_VERSION || r.action != action ||
       r.flags || r.reserved || r.reserved_output ||
       r.capabilities != REMESA_RENDER_CAP_FILE_CONTEXT ||
       (action == REMESA_RENDER_CONTEXT_CREATE ? !r.context : r.context != 0))
      return EOWNERDEAD;
   *context = r.context;
   return 0;
}
int
remesa_linux_memory_begin_render(int fd, struct remesa_linux_memory **out)
{
   struct remesa_render_copy_request q = {.version = REMESA_RENDER_COPY_VERSION,
                                          .action = REMESA_RENDER_COPY_QUERY},
                                     before = q;
   uint64_t context = 0;
   int e;
   if (fd < 0 || !out)
      return EINVAL;
   *out = NULL;
   e = ioctl(fd, DRM_IOCTL_REMESA_RENDER_COPY, &q);
   if (e)
      return e < 0 ? errno : EIO;
   if (q.reserved_output ||
       memcmp(&q, &before,
              offsetof(struct remesa_render_copy_request, capabilities)))
      return EPROTO;
   {
      const unsigned caps =
         REMESA_RENDER_COPY_CAP_TYPED | REMESA_RENDER_COPY_CAP_ADMITTED |
         REMESA_RENDER_COPY_CAP_STAGE | REMESA_RENDER_COPY_CAP_HRE_ADMITTED;
      /* TEST_ONLY is an additional kernel-reported capability of the supervised
   * qualification build, not a userspace opt-in. Accept either exact report;
   * all mandatory HRE capabilities still have to be present. */
      unsigned base=q.capabilities & ~(REMESA_RENDER_COPY_CAP_STAGE_FILL |
                                       REMESA_RENDER_COPY_CAP_STAGE_MASKED_LAB);
      if (base != caps && base != (caps | REMESA_RENDER_COPY_CAP_TEST_ONLY))
         return EOPNOTSUPP;
   }
   e = render_context_exchange(fd, REMESA_RENDER_CONTEXT_CREATE, &context);
   if (e)
      return e;
   e = remesa_linux_memory_begin_staged(fd, context, out);
   if (e) {
      if (e == EOWNERDEAD)
         return e;
      return render_context_exchange(fd, REMESA_RENDER_CONTEXT_DESTROY,
                                     &context)
                ? EOWNERDEAD
                : e;
   }
   (*out)->stage_owned_context = true;
   (*out)->stage_fill_available=!!(q.capabilities&REMESA_RENDER_COPY_CAP_STAGE_FILL);
   (*out)->stage_masked_available=!!(q.capabilities&REMESA_RENDER_COPY_CAP_STAGE_MASKED_LAB);
   return 0;
}
int
remesa_linux_memory_detach(struct remesa_linux_memory *d)
{
   if (!d)
      return EINVAL;
   if (d->private_poison)
      return EOWNERDEAD;
   if (d->private_active || d->stage_graph_active)
      return EBUSY;
   for (unsigned i = 0; i < REMESA_MEMORY_OBJECTS; i++)
      if (d->objects[i].id || d->objects[i].poison)
         return EBUSY;
   if (d->matrix_session_open) {
      int e = remesa_linux_memory_matrix_close(d);
      if (e)
         return e;
   }
   if (d->owned_session) {
      struct remesa_memory_request r = {0};
      r.action = REMESA_MEM_CLOSE;
      int e = call(d, &r);
      if (e)
         return e;
      d->owned_session = false;
   }
   if (d->stage_owned_context) {
      int e = render_context_exchange(d->fd, REMESA_RENDER_CONTEXT_DESTROY,
                                      &d->context);
      if (e) {
         d->private_poison = true;
         return EOWNERDEAD;
      }
   }
   free(d);
   return 0;
}

uint64_t
remesa_linux_memory_context(const struct remesa_linux_memory *d)
{
   return d ? d->context : 0;
}

int
remesa_linux_memory_inventory_snapshot(const struct remesa_linux_memory *d,
                                       struct remesa_linux_memory_inventory *out)
{
   if (!d || !out ||
       (uintptr_t)out % _Alignof(struct remesa_linux_memory_inventory) ||
       sizeof(*out) > UINTPTR_MAX - (uintptr_t)out)
      return EINVAL;
   uintptr_t at = (uintptr_t)out, owner = (uintptr_t)d;
   if (sizeof(*d) > UINTPTR_MAX - owner ||
       (at < owner + sizeof(*d) && owner < at + sizeof(*out)))
      return EINVAL;
   struct remesa_linux_memory_inventory snapshot = {.context = d->context,
                                                    .version = 1};
   for (unsigned i = 0; i < REMESA_MEMORY_OBJECTS; i++) {
      const struct held *b = &d->objects[i];
      if (b->cpu) {
         uintptr_t base = (uintptr_t)b->cpu;
         if (b->bytes > UINTPTR_MAX - base ||
             (at < base + b->bytes && base < at + sizeof(*out)))
            return EINVAL;
      }
      if (!b->id && !b->poison)
         continue;
      unsigned n = snapshot.count++;
      snapshot.entries[n].id = b->id;
      snapshot.entries[n].gpu_va = b->gpu_va;
      snapshot.entries[n].bytes = b->bytes;
      snapshot.entries[n].flags =
         (b->id ? REMESA_MEMORY_INVENTORY_LIVE : 0) |
         ((b->cpu || b->external_cpu) ? REMESA_MEMORY_INVENTORY_LEASE : 0) |
         ((b->cpu || b->external_cpu) && b->write
             ? REMESA_MEMORY_INVENTORY_WRITE
             : 0) |
         (b->poison ? REMESA_MEMORY_INVENTORY_POISON : 0);
   }
   *out = snapshot;
   return 0;
}

int
remesa_linux_memory_submit_retained(struct remesa_linux_memory *d,
                                    struct remesa_retained_request *r,
                                    bool *attempted,
                                    remesa_retained_recorder record, void *priv)
{
   if (!d || !r || !attempted || !record || r->context != d->context)
      return EINVAL;
   if (d->private_poison)
      return EOWNERDEAD;
   if (d->private_active)
      return EBUSY;
   if (*attempted)
      return EALREADY;
   int validation = remesa_retained_request_validate(r);
   if (validation)
      return validation;
   for (unsigned i = 0; i < REMESA_RETAINED_ROLES; i++) {
      int error = remesa_linux_memory_validate_backing(
         d, r->bindings[i].id, r->bindings[i].va, (size_t)r->bindings[i].bytes);
      if (error)
         return error;
   }
   if (d->staged)
      return EOPNOTSUPP;
   return remesa_retained_submit_once(d->fd, r, attempted, record, priv);
}

int
remesa_linux_memory_info(struct remesa_linux_memory *d, uint32_t id,
                         struct remesa_memory_info *out)
{
   struct remesa_memory_request r = {0};
   int e;
   if (!d || !out)
      return EINVAL;
   r.action = REMESA_MEM_INFO;
   r.id = id;
   e = call(d, &r);
   if (e)
      return e;
   memcpy(out, r.data, sizeof(*out));
   for (size_t i = sizeof(*out); i < sizeof(r.data); i++)
      if (r.data[i])
         return EPROTO;
   if (out->objects > REMESA_MEMORY_OBJECTS ||
       out->pinned_objects > out->objects || out->leases > out->objects ||
       out->mapped_pages > 32768 ||
       out->verified_pages > out->object_mapped_pages ||
       out->object_mapped_pages > 32768 || out->object_pinned > 1 ||
       out->object_lease > 1 || out->allocated_bytes > 128u * 1024u * 1024u ||
       out->object_bytes > out->allocated_bytes)
      return EPROTO;
   return 0;
}

int
remesa_linux_memory_validate_backing(struct remesa_linux_memory *d, uint32_t id,
                                     uint64_t va, size_t bytes)
{
   struct held *b;
   struct remesa_memory_info info;
   int e;
   if (!d || !id || !va || va % 4096 || !bytes || bytes % 4096 ||
       bytes > 128u * 1024u * 1024u || va >= UINT64_C(0x100000000) ||
       bytes > UINT64_C(0x100000000) - va)
      return EINVAL;
   b = find(d, id);
   if (!b || bytes != b->bytes)
      return EINVAL;
   if (b->poison)
      return EOWNERDEAD;
   if (b->cpu || b->external_cpu)
      return EBUSY;
   e = remesa_linux_memory_info(d, id, &info);
   if (e) {
      if (e == EOWNERDEAD || e == EPROTO)
         b->poison = true;
      return e;
   }
   if (info.quarantined || !info.objects || info.object_bytes != bytes ||
       info.gpu_va != va || info.object_pinned != 1 || info.object_lease ||
       info.object_mapped_pages != bytes / 4096 ||
       info.verified_pages != bytes / 4096 || info.pinned_objects < 1 ||
       info.mapped_pages < info.object_mapped_pages) {
      b->poison = true;
      return EOWNERDEAD;
   }
   return 0;
}

int
remesa_linux_memory_begin(int fd, struct remesa_linux_memory **out)
{
   return remesa_linux_memory_begin_recorded(fd, out, NULL);
}

int
remesa_linux_memory_import_gem_handle(struct remesa_linux_memory *d,
                                      uint32_t handle, uint32_t *id)
{
   struct held *b = NULL;
   struct remesa_memory_request r = {0};
   struct remesa_memory_info info;
   int e;
   if (!d || !handle || !id)
      return EINVAL;
   *id = 0;
   if (!d->owned_session)
      return EACCES;
   if (d->private_poison)
      return EOWNERDEAD;
   if (d->private_active || texture_graph_topology_frozen(d))
      return EBUSY;
   if (d->recorder.record)
      return EOPNOTSUPP;
   for (unsigned i = 0; i < REMESA_MEMORY_OBJECTS; i++)
      if (!d->objects[i].id && !d->objects[i].poison) {
         b = &d->objects[i];
         break;
      }
   if (!b)
      return ENOSPC;
   r.action = REMESA_MEM_IMPORT_HANDLE;
   r.bytes = handle;
   e = call(d, &r);
   if (e) {
      if (e == EOWNERDEAD)
         b->poison = true;
      return e;
   }
   if (find(d, r.id)) {
      b->poison = true;
      return EOWNERDEAD;
   }
   b->id = r.id;
   e = remesa_linux_memory_info(d, b->id, &info);
   if (e || !info.object_bytes || info.object_bytes % 4096 ||
       info.object_bytes > 128u * 1024u * 1024u || info.object_pinned ||
       info.object_mapped_pages || info.object_lease || info.gpu_va ||
       info.quarantined) {
      b->poison = true;
      return e == EOWNERDEAD ? e : EOWNERDEAD;
   }
   b->bytes = (size_t)info.object_bytes;
   *id = b->id;
   return 0;
}

int
remesa_linux_memory_import_scanout(struct remesa_linux_memory *d,
                                   const struct remesa_memory_scanout *scanout,
                                   uint32_t *id, size_t *bytes)
{
   struct held *b = NULL;
   struct remesa_memory_request r = {0};
   struct remesa_memory_info info;
   int e;
   if (!d || !scanout || !id || !bytes)
      return EINVAL;
   *id = 0;
   *bytes = 0;
   if (!d->owned_session)
      return EACCES;
   if (d->private_poison)
      return EOWNERDEAD;
   if (d->private_active || texture_graph_topology_frozen(d))
      return EBUSY;
   if (d->recorder.record)
      return EOPNOTSUPP;
   for (unsigned i = 0; i < REMESA_MEMORY_OBJECTS; i++)
      if (!d->objects[i].id && !d->objects[i].poison) {
         b = &d->objects[i];
         break;
      }
   if (!b)
      return ENOSPC;
   r.action = REMESA_MEM_IMPORT_SCANOUT;
   r.length = sizeof(*scanout);
   memcpy(r.data, scanout, sizeof(*scanout));
   e = call(d, &r);
   if (e) {
      if (e == EOWNERDEAD)
         b->poison = true;
      return e;
   }
   if (find(d, r.id)) {
      b->poison = true;
      return EOWNERDEAD;
   }
   b->id = r.id;
   e = remesa_linux_memory_info(d, b->id, &info);
   if (e || info.object_bytes < (size_t)scanout->pitch * scanout->height ||
       info.object_bytes % 4096 || info.object_bytes > 128u * 1024u * 1024u ||
       info.object_pinned || info.object_mapped_pages || info.object_lease ||
       info.gpu_va || info.quarantined) {
      b->poison = true;
      return e == EOWNERDEAD ? e : EOWNERDEAD;
   }
   b->bytes = (size_t)info.object_bytes;
   *id = b->id;
   *bytes = b->bytes;
   return 0;
}

int
remesa_linux_memory_external_cpu_begin(struct remesa_linux_memory *d,
                                       uint32_t id, bool write)
{
   struct held *b;
   struct remesa_memory_request r = {0};
   int e;
   if (!d || !id)
      return EINVAL;
   if (d->private_poison)
      return EOWNERDEAD;
   b = find(d, id);
   if (!b || !b->gpu_va)
      return EINVAL;
   if (b->poison)
      return EOWNERDEAD;
   if (b->cpu || b->external_cpu)
      return EBUSY;
   r.action = REMESA_MEM_LEASE;
   r.id = id;
   r.flags = write;
   e = call(d, &r);
   if (e) {
      if (e == EOWNERDEAD)
         b->poison = true;
      return e;
   }
   b->external_cpu = true;
   b->write = write;
   return 0;
}

int
remesa_linux_memory_external_cpu_end(struct remesa_linux_memory *d, uint32_t id,
                                     bool write)
{
   struct held *b;
   struct remesa_memory_request r = {0};
   int e;
   if (!d || !id)
      return EINVAL;
   b = find(d, id);
   if (!b || !b->external_cpu || b->write != write)
      return EINVAL;
   if (b->poison)
      return EOWNERDEAD;
   r.action = REMESA_MEM_UNLEASE;
   r.id = id;
   e = call(d, &r);
   if (e) {
      b->poison = true;
      return EOWNERDEAD;
   }
   b->external_cpu = false;
   if (write) {
      memset(&r, 0, sizeof(r));
      r.action = REMESA_MEM_SYNC;
      r.id = id;
      e = call(d, &r);
      if (e) {
         b->poison = true;
         return EOWNERDEAD;
      }
   }
   b->write = false;
   return 0;
}

void
remesa_linux_memory_forget(struct remesa_linux_memory *d)
{
   if (d) {
      for (unsigned i = 0; i < REMESA_MEMORY_OBJECTS; i++)
         free(d->objects[i].cpu);
      free(d);
   }
}

_Static_assert(sizeof(struct remesa_private_session_lab_request) == 136,
               "fixed private session ABI");
_Static_assert(offsetof(struct remesa_private_session_lab_request, operation) ==
                  88,
               "private request prefix");
static int
private_lab_uncertain(struct remesa_linux_memory *d)
{
   d->private_poison = true;
   /* Even unused slots are poisoned: no new allocation after uncertain OPEN,
  * SUBMIT or CLOSE. Only explicit INFO and host-only forget remain useful. */
   for (unsigned i = 0; i < REMESA_MEMORY_OBJECTS; i++)
      d->objects[i].poison = true;
   return EOWNERDEAD;
}
_Static_assert(sizeof(struct remesa_scene_probe_request) == 144,
               "fixed scene LAB ABI");
_Static_assert(offsetof(struct remesa_scene_probe_request, operation) == 88,
               "scene request prefix");
static bool
scene_host_overlap(const void *a, size_t an, const void *b, size_t bn)
{
   uintptr_t x = (uintptr_t)a, y = (uintptr_t)b;
   if (an > UINTPTR_MAX - x || bn > UINTPTR_MAX - y)
      return true;
   return x <= y ? y - x < an : x - y < bn;
}
#include "vitrail_linux_general_session.inc"
#include "vitrail_linux_matrix_submit.inc"
#include "vitrail_linux_texture_session.inc"
_Static_assert(sizeof(struct remesa_texture_qualify_request) == 2344,
               "separate sampled qualification ABI");
_Static_assert(offsetof(struct remesa_texture_qualify_request, operation) ==
                  2288,
               "sampled request prefix");
static int
texture_qualify_submit(struct remesa_linux_memory *d,
                       const struct remesa_scene_packet *packet,
                       uint32_t budget,
                       struct remesa_texture_qualify_request *out, bool repeat,
                       uint32_t source, uint32_t destination)
{
   struct remesa_texture_qualify_request r = {0}, before;
   bool copy = source || destination;
   if (!d || !packet || !out ||
       (uintptr_t)packet % _Alignof(struct remesa_scene_packet) ||
       (uintptr_t)out % _Alignof(struct remesa_texture_qualify_request) ||
       scene_host_overlap(packet, sizeof(*packet), out, sizeof(*out)) ||
       scene_host_overlap(d, sizeof(*d), packet, sizeof(*packet)) ||
       scene_host_overlap(d, sizeof(*d), out, sizeof(*out)))
      return EINVAL;
   if (d->private_poison)
      return EOWNERDEAD;
   if (d->private_active || d->matrix_session_open)
      return EBUSY;
   if (d->private_attempted || d->scene_attempted)
      return EALREADY;
   if (d->recorder.record)
      return EOPNOTSUPP;
   r.version = copy     ? REMESA_TEXTURE_QUALIFY_COPY_VERSION
               : repeat ? REMESA_TEXTURE_QUALIFY_REPEAT_VERSION
                        : REMESA_TEXTURE_QUALIFY_VERSION;
   r.flags = source;
   r.reserved = destination;
   r.budget_ms = budget;
   r.context = d->context;
   r.packet = *packet;
   if (!remesa_texture_qualify_request_valid(&r))
      return EINVAL;
   /* Include unused objects: a foreign CPU lease still shares this root. */
   for (unsigned i = 0; i < REMESA_MEMORY_OBJECTS; i++) {
      if (d->objects[i].poison)
         return EOWNERDEAD;
      if (d->objects[i].cpu || d->objects[i].external_cpu)
         return EBUSY;
   }
   for (unsigned i = 0; i < packet->binding_count; i++) {
      struct held *b = find(d, packet->bindings[i].id);
      if (!b || !b->gpu_va)
         return EINVAL;
   }
   if (copy) {
      struct held *a = find(d, source), *b = find(d, destination);
      if (!a || !b || !a->gpu_va || !b->gpu_va ||
          a->bytes != 640u * 640u * 4u || b->bytes != a->bytes ||
          (a->gpu_va & UINT64_C(0xf0000000)) !=
             (b->gpu_va & UINT64_C(0xf0000000)) ||
          a->gpu_va + a->bytes >
             ((a->gpu_va & UINT64_C(0xf0000000)) + UINT64_C(0x10000000)) ||
          b->gpu_va + b->bytes >
             ((b->gpu_va & UINT64_C(0xf0000000)) + UINT64_C(0x10000000)) ||
          (a->gpu_va < b->gpu_va + b->bytes &&
           b->gpu_va < a->gpu_va + a->bytes))
         return EINVAL;
   }
   before = r;
   d->scene_attempted = true;
   d->scene_protocol = 4;
   int e = memory_ioctl(d, DRM_IOCTL_REMESA_TEXTURE_QUALIFY, &r);
   d->texture_response = r;
   *out = r; /* preserve every entered response, including malformed */
   if (e ||
       memcmp(&r, &before,
              offsetof(struct remesa_texture_qualify_request, operation)) ||
       r.response_reserved[0] !=
          ((repeat || copy) ? REMESA_TEXTURE_QUALIFY_REPEAT_COUNT : 0) ||
       r.response_reserved[1] != (copy ? 1u : 0u) || !r.operation ||
       r.cookie != r.operation || r.core != 0x01130000u ||
       r.revision != 0x00010201u || r.pds_base != 0x20000000u || r.phase != 9 ||
       r.ledger != 7 || r.error || r.retained || r.stages != 15)
      return private_lab_uncertain(d);
   return 0;
}
int
remesa_linux_memory_texture_qualify_submit(
   struct remesa_linux_memory *d, const struct remesa_scene_packet *packet,
   uint32_t budget, struct remesa_texture_qualify_request *out)
{
   return texture_qualify_submit(d, packet, budget, out, false, 0, 0);
}
int
remesa_linux_memory_texture_copy_submit(
   struct remesa_linux_memory *d, const struct remesa_scene_packet *packet,
   uint32_t budget, uint32_t source, uint32_t destination,
   struct remesa_texture_qualify_request *out)
{
   if (!source || !destination)
      return EINVAL;
   return texture_qualify_submit(d, packet, budget, out, true, source,
                                 destination);
}
int
remesa_linux_memory_texture_qualify_response(
   const struct remesa_linux_memory *d,
   struct remesa_texture_qualify_request *out)
{
   if (!d || !out ||
       (uintptr_t)out % _Alignof(struct remesa_texture_qualify_request) ||
       scene_host_overlap(out, sizeof(*out), d, sizeof(*d)))
      return EINVAL;
   if (!d->scene_attempted || d->scene_protocol != 4)
      return ENODATA;
   *out = d->texture_response;
   return 0;
}
static enum remesa_dispatch
texture_qualify_dispatch(void *opaque,
                         const struct remesa_gpu_scene_submit *submit,
                         struct remesa_gpu_scene_receipt *out, bool repeat,
                         uint32_t source, uint32_t destination)
{
   struct remesa_linux_memory *d = opaque;
   if (!d || !submit || !out ||
       (uintptr_t)submit % _Alignof(struct remesa_gpu_scene_submit) ||
       (uintptr_t)out % _Alignof(struct remesa_gpu_scene_receipt) ||
       !submit->packet || !submit->operation || submit->context != d->context ||
       scene_host_overlap(submit, sizeof(*submit), d, sizeof(*d)) ||
       scene_host_overlap(out, sizeof(*out), d, sizeof(*d)) ||
       scene_host_overlap(out, sizeof(*out), submit, sizeof(*submit)) ||
       scene_host_overlap(out, sizeof(*out), submit->packet,
                          sizeof(*submit->packet)))
      return REMESA_NOT_ISSUED;
   if (d->private_poison)
      return REMESA_ISSUANCE_AMBIGUOUS;
   struct remesa_texture_qualify_request response;
   int error = texture_qualify_submit(d, submit->packet, 1000, &response,
                                      repeat, source, destination);
   if (error)
      return d->private_poison ? REMESA_ISSUANCE_AMBIGUOUS : REMESA_NOT_ISSUED;
   *out = (struct remesa_gpu_scene_receipt){.context = submit->context,
                                            .operation = submit->operation,
                                            .retired = true,
                                            .published = true,
                                            .acknowledged = true};
   return REMESA_ISSUED;
}
enum remesa_dispatch
remesa_linux_memory_texture_qualify_dispatch(
   void *opaque, const struct remesa_gpu_scene_submit *submit,
   struct remesa_gpu_scene_receipt *out)
{
   return texture_qualify_dispatch(opaque, submit, out, false, 0, 0);
}
enum remesa_dispatch
remesa_linux_memory_texture_repeat_dispatch(
   void *opaque, const struct remesa_gpu_scene_submit *submit,
   struct remesa_gpu_scene_receipt *out)
{
   return texture_qualify_dispatch(opaque, submit, out, true, 0, 0);
}
enum remesa_dispatch
remesa_linux_memory_texture_copy_dispatch(
   void *opaque, const struct remesa_gpu_scene_submit *submit,
   struct remesa_gpu_scene_receipt *out)
{
   const struct remesa_linux_texture_copy *copy = opaque;
   if (!copy || (uintptr_t)copy % _Alignof(struct remesa_linux_texture_copy) ||
       !submit || !out || !copy->source_id || !copy->destination_id ||
       (uintptr_t)submit % _Alignof(struct remesa_gpu_scene_submit) ||
       (uintptr_t)out % _Alignof(struct remesa_gpu_scene_receipt) ||
       scene_host_overlap(copy, sizeof(*copy), out, sizeof(*out)) ||
       scene_host_overlap(copy, sizeof(*copy), submit, sizeof(*submit)) ||
       (submit->packet &&
        scene_host_overlap(copy, sizeof(*copy), submit->packet,
                           sizeof(*submit->packet))))
      return REMESA_NOT_ISSUED;
   return texture_qualify_dispatch(copy->memory, submit, out, true,
                                   copy->source_id, copy->destination_id);
}
int
remesa_linux_memory_scene_lab_submit(struct remesa_linux_memory *d,
                                     const struct remesa_scene_packet *packet,
                                     uint32_t profile, uint32_t budget,
                                     struct remesa_scene_probe_request *out)
{
   struct remesa_scene_probe_request r = {0}, before;
   if (!d || !packet || !out ||
       (uintptr_t)packet % _Alignof(struct remesa_scene_packet) ||
       (uintptr_t)out % _Alignof(struct remesa_scene_probe_request) ||
       scene_host_overlap(packet, sizeof(*packet), out, sizeof(*out)) ||
       scene_host_overlap(d, sizeof(*d), out, sizeof(*out)) ||
       scene_host_overlap(d, sizeof(*d), packet, sizeof(*packet)))
      return EINVAL;
   if (d->private_poison)
      return EOWNERDEAD;
   if (d->private_active)
      return EBUSY;
   if (d->scene_attempted)
      return EALREADY;
   if (d->recorder.record)
      return EOPNOTSUPP;
   if (!profile || profile > REMESA_SCENE_PROBE_PROFILE_COUNT || !budget ||
       budget > 10000 || !remesa_scene_packet_valid(packet) ||
       packet->owner != d->context || packet->binding_count != 17 ||
       packet->use_count != 10 || packet->window_count != 2)
      return EINVAL;
   const unsigned width = (profile & 1) ? 1280 : 640,
                  height = (profile & 1) ? 800 : 640;
   if (packet->controls.width != width || packet->controls.height != height ||
       packet->controls.schema != (profile >= 5 ? 2u : 1u) ||
       packet->controls.depth_finalize != (profile >= 5 ? 1u : 0u) ||
       packet->controls.ta_bytes != (profile >= 3 ? 96u : 68u))
      return EINVAL;
   for (unsigned i = 0; i < 17; i++) {
      struct held *b = find(d, packet->bindings[i].id);
      if (!b || !b->gpu_va)
         return EINVAL;
      if (b->poison)
         return EOWNERDEAD;
      if (b->cpu || b->external_cpu)
         return EBUSY;
      r.ids[i] = b->id;
   }
   r.version = 1;
   r.profile = profile;
   r.context = d->context;
   r.budget_ms = budget;
   before = r;
   d->scene_attempted = true;
   d->scene_protocol = 1;
   int e = memory_ioctl(d, DRM_IOCTL_REMESA_SCENE_PROBE, &r);
   d->scene_response = r;
   *out =
      r; /* Preserve raw evidence, including unsuccessful/malformed responses. */
   if (e ||
       memcmp(&r, &before,
              offsetof(struct remesa_scene_probe_request, operation)) ||
       r.reserved[0] || r.reserved[1] || !r.operation ||
       r.cookie != r.operation || r.core != 0x01130000u ||
       r.revision != 0x00010201u || r.pds_base != 0x20000000u || r.phase != 9 ||
       r.ledger != 7 || r.error || r.retained || r.stages != 15)
      return private_lab_uncertain(d);
   return 0;
}
static enum remesa_dispatch
scene_lab_dispatch(void *opaque, const struct remesa_gpu_scene_submit *submit,
                   struct remesa_gpu_scene_receipt *out,
                   unsigned profile_offset)
{
   struct remesa_linux_memory *d = opaque;
   if (!d || !submit || !out ||
       (uintptr_t)submit % _Alignof(struct remesa_gpu_scene_submit) ||
       (uintptr_t)out % _Alignof(struct remesa_gpu_scene_receipt) ||
       !submit->packet || !submit->operation || submit->context != d->context ||
       scene_host_overlap(out, sizeof(*out), d, sizeof(*d)) ||
       scene_host_overlap(out, sizeof(*out), submit, sizeof(*submit)) ||
       scene_host_overlap(out, sizeof(*out), submit->packet,
                          sizeof(*submit->packet)))
      return REMESA_NOT_ISSUED;
   if (d->private_poison)
      return REMESA_ISSUANCE_AMBIGUOUS;
   if (d->scene_attempted)
      return REMESA_NOT_ISSUED;
   unsigned profile =
      (submit->packet->controls.width == 1280 ? 5 : 6) + profile_offset;
   struct remesa_scene_probe_request response;
   int error = remesa_linux_memory_scene_lab_submit(d, submit->packet, profile,
                                                    1000, &response);
   if (error)
      return d->private_poison ? REMESA_ISSUANCE_AMBIGUOUS : REMESA_NOT_ISSUED;
   const struct remesa_gpu_scene_receipt r = {.context = submit->context,
                                              .operation = submit->operation,
                                              .retired = true,
                                              .published = true,
                                              .acknowledged = true};
   *out = r;
   return REMESA_ISSUED;
}
enum remesa_dispatch
remesa_linux_memory_scene_lab_dispatch(
   void *opaque, const struct remesa_gpu_scene_submit *submit,
   struct remesa_gpu_scene_receipt *out)
{
   return scene_lab_dispatch(opaque, submit, out, 0);
}
enum remesa_dispatch
remesa_linux_memory_gallium_scene_lab_dispatch(
   void *opaque, const struct remesa_gpu_scene_submit *submit,
   struct remesa_gpu_scene_receipt *out)
{
   return scene_lab_dispatch(opaque, submit, out, 2);
}
enum remesa_dispatch
remesa_linux_memory_gallium_matrix_scene_lab_dispatch(
   void *opaque, const struct remesa_gpu_scene_submit *submit,
   struct remesa_gpu_scene_receipt *out)
{
   return scene_lab_dispatch(opaque, submit, out, 4);
}
int
remesa_linux_memory_scene_lab_response(const struct remesa_linux_memory *d,
                                       struct remesa_scene_probe_request *out)
{
   if (!d || !out ||
       (uintptr_t)out % _Alignof(struct remesa_scene_probe_request) ||
       scene_host_overlap(out, sizeof(*out), d, sizeof(*d)))
      return EINVAL;
   if (!d->scene_attempted || d->scene_protocol != 1)
      return ENODATA;
   *out = d->scene_response;
   return 0;
}
_Static_assert(sizeof(struct remesa_gears_scene_probe_request) == 152,
               "separate18-binding LAB ABI");
_Static_assert(offsetof(struct remesa_gears_scene_probe_request, operation) ==
                  96,
               "explicit request padding");
_Static_assert(sizeof(struct remesa_gears_scene_trace) == 4280,
               "complete18-binding trace");
_Static_assert(sizeof(struct remesa_gears_scene_trace_request) == 4296,
               "complete trace query ABI");
int
remesa_linux_memory_gears_scene_lab_submit(
   struct remesa_linux_memory *d, const struct remesa_scene_packet *packet,
   uint32_t profile, uint32_t budget,
   struct remesa_gears_scene_probe_request *out)
{
   struct remesa_gears_scene_probe_request r = {0}, before;
   if (!d || !packet || !out ||
       (uintptr_t)packet % _Alignof(struct remesa_scene_packet) ||
       (uintptr_t)out % _Alignof(struct remesa_gears_scene_probe_request) ||
       scene_host_overlap(packet, sizeof(*packet), out, sizeof(*out)) ||
       scene_host_overlap(d, sizeof(*d), out, sizeof(*out)) ||
       scene_host_overlap(d, sizeof(*d), packet, sizeof(*packet)))
      return EINVAL;
   if (d->private_poison)
      return EOWNERDEAD;
   if (d->private_active)
      return EBUSY;
   if (d->scene_attempted)
      return EALREADY;
   if (d->recorder.record)
      return EOPNOTSUPP;
   if (!profile || profile > REMESA_GEARS_SCENE_PROFILE_COUNT || !budget ||
       budget > 10000 || !remesa_scene_packet_valid(packet) ||
       packet->owner != d->context || packet->binding_count != 18 ||
       packet->use_count != 11 || packet->window_count != 2)
      return EINVAL;
   const unsigned width = (profile & 1) ? 1280 : 640,
                  height = (profile & 1) ? 800 : 640;
   if (packet->controls.width != width || packet->controls.height != height ||
       packet->controls.schema != 2 || packet->controls.depth_finalize != 1 ||
       packet->controls.ta_bytes != 104)
      return EINVAL;
   for (unsigned i = 0; i < 18; i++) {
      struct held *b = find(d, packet->bindings[i].id);
      if (!b || !b->gpu_va)
         return EINVAL;
      if (b->poison)
         return EOWNERDEAD;
      if (b->cpu || b->external_cpu)
         return EBUSY;
      r.ids[i] = b->id;
   }
   r.version = 2;
   r.profile = profile;
   r.context = d->context;
   r.budget_ms = budget;
   before = r;
   for (unsigned i = 0; i < 18; i++)
      d->gears_access[i] = packet->bindings[i].access;
   d->scene_attempted = true;
   d->scene_protocol = 2;
   int e = memory_ioctl(d, DRM_IOCTL_REMESA_GEARS_SCENE_PROBE, &r);
   d->gears_response = r;
   *out = r; /* Preserve raw evidence after every entered ioctl. */
   if (e ||
       memcmp(&r, &before,
              offsetof(struct remesa_gears_scene_probe_request, operation)) ||
       r.reserved[0] || r.reserved[1] || !r.operation ||
       r.cookie != r.operation || r.core != 0x01130000u ||
       r.revision != 0x00010201u || r.pds_base != 0x20000000u || r.phase != 9 ||
       r.ledger != 7 || r.error || r.retained || r.stages != 15)
      return private_lab_uncertain(d);
   return 0;
}
static enum remesa_dispatch
gears_scene_lab_dispatch(void *opaque,
                         const struct remesa_gpu_scene_submit *submit,
                         struct remesa_gpu_scene_receipt *out,
                         unsigned profile_offset)
{
   struct remesa_linux_memory *d = opaque;
   if (!d || !submit || !out ||
       (uintptr_t)submit % _Alignof(struct remesa_gpu_scene_submit) ||
       (uintptr_t)out % _Alignof(struct remesa_gpu_scene_receipt) ||
       !submit->packet || !submit->operation || submit->context != d->context ||
       scene_host_overlap(out, sizeof(*out), d, sizeof(*d)) ||
       scene_host_overlap(out, sizeof(*out), submit, sizeof(*submit)) ||
       scene_host_overlap(out, sizeof(*out), submit->packet,
                          sizeof(*submit->packet)))
      return REMESA_NOT_ISSUED;
   if (d->private_poison)
      return REMESA_ISSUANCE_AMBIGUOUS;
   if (d->scene_attempted)
      return REMESA_NOT_ISSUED;
   struct remesa_gears_scene_probe_request response;
   unsigned profile =
      (submit->packet->controls.width == 1280 ? 1 : 2) + profile_offset;
   int error = remesa_linux_memory_gears_scene_lab_submit(
      d, submit->packet, profile, 1000, &response);
   if (error)
      return d->private_poison ? REMESA_ISSUANCE_AMBIGUOUS : REMESA_NOT_ISSUED;
   *out = (struct remesa_gpu_scene_receipt){.context = submit->context,
                                            .operation = submit->operation,
                                            .retired = true,
                                            .published = true,
                                            .acknowledged = true};
   return REMESA_ISSUED;
}
enum remesa_dispatch
remesa_linux_memory_gears_scene_lab_dispatch(
   void *opaque, const struct remesa_gpu_scene_submit *submit,
   struct remesa_gpu_scene_receipt *out)
{
   return gears_scene_lab_dispatch(opaque, submit, out, 0);
}
enum remesa_dispatch
remesa_linux_memory_gears_homogeneous_lab_dispatch(
   void *opaque, const struct remesa_gpu_scene_submit *submit,
   struct remesa_gpu_scene_receipt *out)
{
   return gears_scene_lab_dispatch(opaque, submit, out, 2);
}
enum remesa_dispatch
remesa_linux_memory_gears_clamped_api_lab_dispatch(
   void *opaque, const struct remesa_gpu_scene_submit *submit,
   struct remesa_gpu_scene_receipt *out)
{
   return gears_scene_lab_dispatch(opaque, submit, out, 4);
}
int
remesa_linux_memory_gears_scene_lab_response(
   const struct remesa_linux_memory *d,
   struct remesa_gears_scene_probe_request *out)
{
   if (!d || !out ||
       (uintptr_t)out % _Alignof(struct remesa_gears_scene_probe_request) ||
       scene_host_overlap(out, sizeof(*out), d, sizeof(*d)))
      return EINVAL;
   if (!d->scene_attempted || d->scene_protocol != 2)
      return ENODATA;
   *out = d->gears_response;
   return 0;
}
int
remesa_linux_memory_gears_scene_lab_trace(struct remesa_linux_memory *d,
                                          struct remesa_gears_scene_trace *out)
{
   if (!d || !out ||
       (uintptr_t)out % _Alignof(struct remesa_gears_scene_trace) ||
       scene_host_overlap(out, sizeof(*out), d, sizeof(*d)))
      return EINVAL;
   if (d->private_poison)
      return EOWNERDEAD;
   if (!d->scene_attempted || d->scene_protocol != 2)
      return ENODATA;
   struct remesa_gears_scene_trace_request q = {.version = 2,
                                                .context = d->context};
   int error = memory_ioctl(d, DRM_IOCTL_REMESA_GEARS_SCENE_TRACE, &q),
       saved = errno;
   *out =
      q.trace; /* A diagnostic query cannot undo proven execution retirement. */
   if (error)
      return error < 0 ? saved : EIO;
   const struct remesa_scene_probe_trace *t = &q.trace.prefix;
   const struct remesa_gears_scene_probe_request *r = &d->gears_response;
   if (q.version != 2 || q.reserved || q.context != d->context ||
       t->version != 2 || t->bytes != sizeof(q.trace) ||
       t->context != d->context || t->operation != r->operation ||
       t->cookie != r->cookie || t->profile != r->profile || t->stages != 15 ||
       t->phase != 9 || t->ledger != 7 || t->error || t->retained ||
       t->reserved || t->binding_count != 18 || t->event_count > 64 ||
       t->load_count != 29 || t->ta_count != 31 || t->raster_count != 20)
      return EPROTO;
   for (unsigned i = 0; i < 18; i++) {
      const struct remesa_scene_trace_binding *b =
         i < 17 ? &t->bindings[i] : &q.trace.last_binding;
      struct held *h = find(d, r->ids[i]);
      if (!h || b->id != h->id || b->address != h->gpu_va ||
          b->bytes != h->bytes || b->access != d->gears_access[i])
         return EPROTO;
   }
   return 0;
}
static int
private_lab_output_valid(const struct remesa_private_session_lab_request *out)
{
   return out &&
          !((uintptr_t)out %
            _Alignof(struct remesa_private_session_lab_request)) &&
          sizeof(*out) <= UINTPTR_MAX - (uintptr_t)out;
}
static int
private_lab_exchange(struct remesa_linux_memory *d,
                     struct remesa_private_session_lab_request *r,
                     struct remesa_private_session_lab_request *out)
{
   struct remesa_private_session_lab_request before = *r, check;
   /* An errno cannot establish whether ownership was acquired or work issued.
  * Never retry, including EINTR and supposedly pre-admission errors. */
   int rc = memory_ioctl(d, DRM_IOCTL_REMESA_PRIVATE_SESSION_LAB, r);
   *out = *r;
   check = *r;
   if (before.action == REMESA_PRIVATE_SESSION_LAB_OPEN)
      check.session = before.session;
   if (rc ||
       memcmp(&check, &before,
              offsetof(struct remesa_private_session_lab_request, operation)) ||
       r->reserved || r->error)
      return private_lab_uncertain(d);
   if (r->action == REMESA_PRIVATE_SESSION_LAB_CLOSE) {
      if (r->state != REMESA_PRIVATE_SESSION_LAB_CLOSED ||
          r->stages != REMESA_PRIVATE_SESSION_LAB_CLOSED_STAGE ||
          r->operation || r->cookie || r->core || r->revision || r->phase ||
          r->ledger)
         return private_lab_uncertain(d);
      d->private_active = false;
      return 0;
   }
   if (r->state != REMESA_PRIVATE_SESSION_LAB_ACTIVE ||
       r->core != 0x01130000u || r->revision != 0x00010201u)
      return private_lab_uncertain(d);
   if (r->action == REMESA_PRIVATE_SESSION_LAB_OPEN) {
      if (!r->session || r->stages != REMESA_PRIVATE_SESSION_LAB_OPENED ||
          r->operation || r->cookie || r->phase || r->ledger)
         return private_lab_uncertain(d);
      d->private_session = r->session;
      d->private_maximum = r->max_jobs;
      d->private_pds_id = r->ids[0];
      d->private_active = true;
      d->private_protocol = 1;
   } else {
      if (r->stages != 15 || r->phase != 9 || r->ledger != 7 || !r->operation ||
          r->operation != r->cookie || r->operation <= d->private_operation)
         return private_lab_uncertain(d);
      d->private_sequence = r->sequence;
      d->private_operation = r->operation;
   }
   return 0;
}
int
remesa_linux_memory_private_lab_open(
   struct remesa_linux_memory *d, const uint32_t ids[11], uint32_t maximum,
   struct remesa_private_session_lab_request *out)
{
   struct remesa_private_session_lab_request r = {0};
   int e;
   if (!d || !ids || !private_lab_output_valid(out) || !maximum || maximum > 64)
      return EINVAL;
   if (d->private_poison)
      return EOWNERDEAD;
   if (d->private_attempted)
      return EALREADY;
   if (d->recorder.record)
      return EOPNOTSUPP;
   for (unsigned i = 0; i < REMESA_MEMORY_OBJECTS; i++)
      if (d->objects[i].cpu || d->objects[i].external_cpu)
         return EBUSY;
   r.version = REMESA_PRIVATE_SESSION_LAB_VERSION;
   r.action = REMESA_PRIVATE_SESSION_LAB_OPEN;
   r.context = d->context;
   r.max_jobs = maximum;
   memcpy(r.ids, ids, sizeof(r.ids));
   /* Validate the full local set before the first provider query. Canonical
  * contents, exact profile bindings, permissions and sealing belong to kernel
  * admission; local INFO checks cannot authorize execution. */
   for (unsigned i = 0; i < 11; i++) {
      struct held *b = find(d, r.ids[i]);
      if (!b || !b->gpu_va)
         return EINVAL;
      if (b->poison)
         return EOWNERDEAD;
      if (b->cpu || b->external_cpu)
         return EBUSY;
      for (unsigned j = 0; j < i; j++)
         if (r.ids[i] == r.ids[j])
            return EINVAL;
   }
   for (unsigned i = 0; i < 11; i++) {
      struct held *b = find(d, r.ids[i]);
      e = remesa_linux_memory_validate_backing(d, b->id, b->gpu_va, b->bytes);
      if (e)
         return e;
   }
   d->private_attempted = true;
   return private_lab_exchange(d, &r, out);
}
int
remesa_linux_memory_private_lab_submit(
   struct remesa_linux_memory *d, uint32_t budget_ms,
   struct remesa_private_session_lab_request *out)
{
   struct remesa_private_session_lab_request r = {0};
   if (!d || !private_lab_output_valid(out) || !budget_ms || budget_ms > 10000)
      return EINVAL;
   if (d->private_poison)
      return EOWNERDEAD;
   if (!d->private_active)
      return ENOENT;
   if (d->private_protocol != 1)
      return EOPNOTSUPP;
   if (d->private_sequence >= d->private_maximum)
      return ENOSPC;
   /* Outstanding host leases must be released before execution. No per-frame
  * provider queries or full input comparisons are needed for sealed backing. */
   for (unsigned i = 0; i < REMESA_MEMORY_OBJECTS; i++)
      if (d->objects[i].cpu || d->objects[i].external_cpu)
         return EBUSY;
   r.version = REMESA_PRIVATE_SESSION_LAB_VERSION;
   r.action = REMESA_PRIVATE_SESSION_LAB_SUBMIT;
   r.context = d->context;
   r.session = d->private_session;
   r.sequence = d->private_sequence + 1;
   r.budget_ms = budget_ms;
   return private_lab_exchange(d, &r, out);
}
int
remesa_linux_memory_private_lab_close(
   struct remesa_linux_memory *d,
   struct remesa_private_session_lab_request *out)
{
   struct remesa_private_session_lab_request r = {0};
   if (!d || !private_lab_output_valid(out))
      return EINVAL;
   if (d->private_poison)
      return EOWNERDEAD;
   if (!d->private_active)
      return ENOENT;
   if (d->private_protocol != 1)
      return EOPNOTSUPP;
   for (unsigned i = 0; i < REMESA_MEMORY_OBJECTS; i++)
      if (d->objects[i].cpu || d->objects[i].external_cpu)
         return EBUSY;
   r.version = REMESA_PRIVATE_SESSION_LAB_VERSION;
   r.action = REMESA_PRIVATE_SESSION_LAB_CLOSE;
   r.context = d->context;
   r.session = d->private_session;
   r.sequence = d->private_sequence;
   return private_lab_exchange(d, &r, out);
}

int
remesa_linux_memory_fill_color(void *opaque, uint32_t id, size_t allocation,
                               size_t stride, uint32_t width, uint32_t height,
                               uint32_t bgra)
{
   struct remesa_linux_memory *d = opaque;
   struct held *b;
   struct remesa_memory_request r = {0};
   size_t row = (size_t)width * 4;
   int e;
   if (!d || !width || row / 4 != width || !height || !stride || stride % 4 ||
       stride < row || height > SIZE_MAX / stride ||
       stride * height > allocation)
      return EINVAL;
   if (d->private_poison)
      return EOWNERDEAD;
   b = find(d, id);
   if (!b || b->bytes != allocation)
      return EINVAL;
   if (b->poison)
      return EOWNERDEAD;
   if (b->cpu || b->external_cpu)
      return EBUSY;
   /* Host lease marker only: no writable pointer escapes and no full mirror
  * is needed. On uncertainty cpu_unmap/destroy remain barred by poison. */
   b->cpu = malloc(1);
   if (!b->cpu)
      return ENOMEM;
   b->write = true;
   r.action = REMESA_MEM_LEASE;
   r.id = id;
   r.flags = 1;
   e = call(d, &r);
   if (e) {
      if (e == EOWNERDEAD)
         return private_lab_uncertain(d);
      free(b->cpu);
      b->cpu = NULL;
      b->write = false;
      return e;
   }
   const unsigned char pixel[4] = {
      (unsigned char)bgra, (unsigned char)(bgra >> 8),
      (unsigned char)(bgra >> 16), (unsigned char)(bgra >> 24)};
   /* Merge tightly packed rows into a single run; padded rows stay disjoint. */
   size_t runs = stride == row ? 1 : height,
          run_bytes = stride == row ? row * height : row;
   for (size_t y = 0; y < runs; y++)
      for (size_t at = 0; at < run_bytes;) {
         size_t count = run_bytes - at;
         if (count > REMESA_MEMORY_CHUNK)
            count = REMESA_MEMORY_CHUNK;
         memset(&r, 0, sizeof r);
         r.action = REMESA_MEM_WRITE;
         r.id = id;
         r.offset = y * stride + at;
         r.length = (uint32_t)count;
         for (size_t i = 0; i < count; i += 4)
            memcpy(r.data + i, pixel, 4);
         e = call(d, &r);
         if (e)
            return private_lab_uncertain(d);
         at += count;
      }
   memset(&r, 0, sizeof r);
   r.action = REMESA_MEM_UNLEASE;
   r.id = id;
   e = call(d, &r);
   if (e)
      return private_lab_uncertain(d);
   free(b->cpu);
   b->cpu = NULL;
   b->write = false;
   return 0;
}
int
remesa_linux_memory_upload_pages(struct remesa_linux_memory *d, uint32_t id,
                                 uint64_t offset, const void *data,
                                 size_t bytes)
{
   struct held *b;
   struct remesa_memory_request r = {0};
   int e;
   if (!d || !data || !bytes || offset % 4096 || bytes % 4096)
      return EINVAL;
   if (d->private_poison)
      return EOWNERDEAD;
   b = find(d, id);
   if (!b || offset > b->bytes || bytes > b->bytes - offset)
      return EINVAL;
   if (b->poison)
      return EOWNERDEAD;
   if (b->cpu || b->external_cpu)
      return EBUSY;
   if (d->private_active && id != d->private_pds_id)
      return EPERM;
   if (bytes > UINTPTR_MAX - (uintptr_t)data)
      return EINVAL;
   r.action = REMESA_MEM_LEASE;
   r.id = id;
   r.flags = 1;
   e = call(d, &r);
   if (e)
      return e == EOWNERDEAD ? private_lab_uncertain(d) : e;
   for (size_t at = 0; at < bytes; at += REMESA_MEMORY_CHUNK) {
      memset(&r, 0, sizeof(r));
      r.action = REMESA_MEM_WRITE;
      r.id = id;
      r.offset = offset + at;
      r.length = REMESA_MEMORY_CHUNK;
      memcpy(r.data, (const unsigned char *)data + at, REMESA_MEMORY_CHUNK);
      e = call(d, &r);
      if (e)
         return private_lab_uncertain(d);
   }
   memset(&r, 0, sizeof(r));
   r.action = REMESA_MEM_UNLEASE;
   r.id = id;
   e = call(d, &r);
   return e ? private_lab_uncertain(d) : 0;
}

int
remesa_linux_memory_initialize_image(void *opaque, uint32_t id,
                                     const void *image, size_t bytes,
                                     size_t allocation)
{
   struct remesa_linux_memory *d = opaque;
   struct remesa_memory_request r = {0};
   if (!d || !image || !bytes || bytes > allocation || !allocation ||
       allocation % 4096 || bytes > UINTPTR_MAX - (uintptr_t)image)
      return EINVAL;
   if (d->private_poison)
      return EOWNERDEAD;
   struct held *b = find(d, id);
   if (!b || allocation != b->bytes)
      return EINVAL;
   if (b->poison)
      return EOWNERDEAD;
   if (b->cpu || b->external_cpu)
      return EBUSY;
   if (d->private_active && id != d->private_pds_id)
      return EPERM;
   r.action = REMESA_MEM_LEASE;
   r.id = id;
   r.flags = 1;
   int e = call(d, &r);
   if (e)
      return e == EOWNERDEAD ? private_lab_uncertain(d) : e;
   for (size_t at = 0; at < allocation; at += REMESA_MEMORY_CHUNK) {
      memset(&r, 0, sizeof(r));
      r.action = REMESA_MEM_WRITE;
      r.id = id;
      r.offset = at;
      r.length = REMESA_MEMORY_CHUNK;
      if (at < bytes) {
         size_t count = bytes - at;
         if (count > REMESA_MEMORY_CHUNK)
            count = REMESA_MEMORY_CHUNK;
         memcpy(r.data, (const unsigned char *)image + at, count);
      }
      e = call(d, &r);
      if (e)
         return private_lab_uncertain(d);
   }
   memset(&r, 0, sizeof(r));
   r.action = REMESA_MEM_UNLEASE;
   r.id = id;
   e = call(d, &r);
   return e ? private_lab_uncertain(d) : 0;
}

_Static_assert(sizeof(struct remesa_twod_copy_request) == 120,
               "fixed native copy ABI");
int
remesa_linux_memory_copy_2d(struct remesa_linux_memory *d,
                            struct remesa_twod_copy_request *out)
{
   struct remesa_twod_copy_request r, before;
   struct held *a, *b;
   int e;
   if (!d || !out ||
       (uintptr_t)out % _Alignof(struct remesa_twod_copy_request) ||
       sizeof(*out) > UINTPTR_MAX - (uintptr_t)out)
      return EINVAL;
   if (d->private_poison)
      return EOWNERDEAD;
   r = *out;
   bool detached = r.flags == REMESA_TWOD_COPY_DETACHED_GRAPH;
   if (r.flags && !detached)
      return EINVAL;
   if (detached) {
      if (!d->private_active || d->private_protocol != 3 || !d->texture_graph ||
          !d->texture_graph_detached || !d->private_session ||
          !d->private_sequence || !d->private_operation ||
          d->texture_session_packet.owner)
         return EBUSY;
      if (r.source.id == r.destination.id || r.source.width != 128 ||
          r.source.height != 128 || r.source.stride != 512 ||
          r.destination.width != 128 || r.destination.height != 128 ||
          r.destination.stride != 512 || r.source_x != 3 || r.source_y != 4 ||
          r.destination_x != 56 || r.destination_y != 56 || r.width != 16 ||
          r.height != 16)
         return EOPNOTSUPP;
   } else if (d->private_active)
      return EBUSY;
   if (r.version || r.context || r.reserved || r.response_reserved ||
       r.operation || r.cookie || r.stages || r.retained || r.core ||
       r.revision || r.error || !r.width || !r.height || !r.budget_ms ||
       r.budget_ms > 10000)
      return EINVAL;
   a = find(d, r.source.id);
   b = find(d, r.destination.id);
   if (!a || !b || !a->gpu_va || !b->gpu_va)
      return EINVAL;
   if (a->poison || b->poison)
      return EOWNERDEAD;
   if (detached && (a->bytes != 65536 || b->bytes != 65536))
      return EOPNOTSUPP;
   if (a->cpu || b->cpu || a->external_cpu || b->external_cpu)
      return EBUSY;
   if (d->recorder.record)
      return EOPNOTSUPP;
   r.version = REMESA_TWOD_COPY_VERSION;
   r.context = d->context;
   before = r;
   e = memory_ioctl(d, DRM_IOCTL_REMESA_TWOD_COPY, &r);
   if (e < 0) {
      int error = errno;
      if (!memcmp(&r, &before, sizeof r) &&
          (error == EINVAL || error == ENOTTY || error == EOPNOTSUPP ||
           error == EPERM || error == EACCES || error == EBUSY ||
           error == ENOMEM))
         return error;
      goto uncertain;
   }
   if (e ||
       memcmp(&r, &before,
              offsetof(struct remesa_twod_copy_request, operation)) ||
       r.response_reserved || !r.operation || r.operation <= d->copy_operation)
      goto uncertain;
   if (r.error < 0 && r.error >= -4095 &&
       r.stages == REMESA_TWOD_COPY_PREPARED && !r.cookie && !r.retained &&
       !r.core && !r.revision) {
      d->copy_operation = r.operation;
      *out = r;
      return -r.error;
   }
   if (r.error || r.retained || r.stages != REMESA_TWOD_COPY_ALL ||
       !r.operation || !r.cookie || r.core != 0x01130000u ||
       r.revision != 0x00010201u)
      goto uncertain;
   d->copy_operation = r.operation;
   if (!detached) {
      const char *audit = getenv("REMESA_SCOPED_2D_RECEIPTS");
      struct timespec ts;
      if (audit && !strcmp(audit, "1") && !clock_gettime(CLOCK_MONOTONIC, &ts))
         fprintf(stderr,
                 "HRE_SCOPED_2D_RECEIPT monotonic_ns=%llu fd=%d version=%u "
                 "flags=%u context=%llu operation=%llu cookie=%llu stages=%u "
                 "retained=%u error=%d core=%u revision=%u src=%u dst=%u "
                 "width=%u height=%u stride=%u sx=%u sy=%u dx=%u dy=%u w=%u h=%u\n",
                 (unsigned long long)ts.tv_sec * 1000000000ULL + (unsigned)ts.tv_nsec,
                 d->fd, r.version, r.flags, (unsigned long long)r.context,
                 (unsigned long long)r.operation, (unsigned long long)r.cookie,
                 r.stages, r.retained, r.error, r.core, r.revision,
                 r.source.id, r.destination.id, r.destination.width,
                 r.destination.height, r.destination.stride, r.source_x,
                 r.source_y, r.destination_x, r.destination_y, r.width, r.height);
   }
   *out = r;
   return 0;
uncertain:
   /* A detached graph retains the SGX source owner. Any ambiguous 2D
  * completion must poison that entire endpoint, not just two buffers. */
   if (detached)
      return private_lab_uncertain(d);
   a->poison = b->poison = true;
   return EOWNERDEAD;
}

int
remesa_linux_memory_native_copy(void *opaque, const struct remesa_gpu_copy *c)
{
   if (!c || c->mask != REMESA_COPY_ALL)
      return EINVAL;
   struct remesa_twod_copy_request r = {
      .source = {c->source.id, c->source.width, c->source.height,
                 c->source.stride},
      .destination = {c->destination.id, c->destination.width,
                      c->destination.height, c->destination.stride},
      .source_x = c->source_x,
      .source_y = c->source_y,
      .destination_x = c->destination_x,
      .destination_y = c->destination_y,
      .width = c->width,
      .height = c->height,
      .budget_ms = 1000};
   return remesa_linux_memory_copy_2d(opaque, &r);
}

/* HRE selects the existing typed detached-copy ABI only after DROP. Its
 * kernel/transport rectangle and BO restrictions remain unchanged. */
static int
staged_hre_copy(struct remesa_linux_memory *d, const struct remesa_gpu_copy *c)
{
   unsigned flags = 0;
   if (c->mask == REMESA_COPY_LOW24) flags = REMESA_RENDER_COPY_MASK_LOW24;
   else if (c->mask == REMESA_COPY_HIGH8) flags = REMESA_RENDER_COPY_MASK_HIGH8;
   else if (c->mask != REMESA_COPY_ALL) return EINVAL;
   if (flags && (!d->stage_masked_available || !d->stage_owned_context || d->stage_graph_active))
      return EOPNOTSUPP;
   struct remesa_render_copy_request r = {
      .version = REMESA_RENDER_COPY_VERSION,
      .action = flags ? REMESA_RENDER_COPY_STAGE_MASKED : REMESA_RENDER_COPY_STAGE,
      .flags = flags,
      .context = d->context,
      .source = {0, c->source.id, c->source.width, c->source.height,
                 c->source.stride},
      .destination = {0, c->destination.id, c->destination.width,
                      c->destination.height, c->destination.stride},
      .sx = c->source_x,
      .sy = c->source_y,
      .dx = c->destination_x,
      .dy = c->destination_y,
      .width = c->width,
      .height = c->height};
   struct held *a = find(d, c->source.id), *b = find(d, c->destination.id);
   struct remesa_render_copy_request before = r;
   if (d->private_poison)
      return EOWNERDEAD;
   if (!a || !b || a == b || !a->gpu_va || !b->gpu_va)
      return EINVAL;
   if (a->poison || b->poison)
      return EOWNERDEAD;
   if (a->cpu || b->cpu || a->external_cpu || b->external_cpu ||
       (d->stage_graph_active && !d->stage_graph_detached))
      return EBUSY;
   int e = memory_ioctl(d, DRM_IOCTL_REMESA_RENDER_COPY, &r), why = errno;
   /* R139 diagnostic: the prior successful scissor resolve reused the same
    * two surfaces. Report the actual ioctl result and endpoint generation
    * without changing failure semantics or the kernel's ownership checks. */
   if (getenv("REMESA_DRI_TRACE"))
      fprintf(stderr, "HRE_STAGE_COPY_RESULT context=%llu src=%u dst=%u "
              "ssize=%ux%u dsize=%ux%u sstride=%u dstride=%u "
              "src_xy=%u,%u dst_xy=%u,%u size=%ux%u refs=checked "
              "source_cpu=%u dest_cpu=%u source_external_cpu=%u dest_external_cpu=%u "
              "graph_active=%u detached=%u result=%d errno=%d unchanged=%u\n",
              (unsigned long long)d->context,c->source.id,c->destination.id,
              c->source.width,c->source.height,c->destination.width,c->destination.height,
              c->source.stride,c->destination.stride,c->source_x,c->source_y,
              c->destination_x,c->destination_y,c->width,c->height,
              a->cpu!=NULL,b->cpu!=NULL,a->external_cpu,b->external_cpu,
              d->stage_graph_active,d->stage_graph_detached,e,e?why:0,
              !memcmp(&r,&before,sizeof r));
   if (e < 0 && !memcmp(&r, &before, sizeof r) &&
       (why == EINVAL || why == EACCES || why == ENOENT || why == ERANGE ||
        why == EBUSY || why == EOPNOTSUPP || why == ENOMEM))
      return why;
   if (e || memcmp(&r, &before, sizeof r))
      return private_lab_uncertain(d);
   const char *trace = getenv("REMESA_HRE_RECEIPTS");
   if (trace && !strcmp(trace, "1"))
      fprintf(stderr, "HRE_RENDERDRI_COPY_RETIRED src=%u dst=%u\n",
              c->source.id, c->destination.id);
   return 0;
}
bool
remesa_linux_memory_stage_masked_available(const struct remesa_linux_memory *d)
{return d&&d->staged&&d->stage_owned_context&&d->stage_masked_available;}
int
remesa_linux_memory_stage_masked_copy(void *opaque,const struct remesa_gpu_copy *c)
{
   struct remesa_linux_memory *d=opaque;
   if(!d||!c||c->mask==REMESA_COPY_ALL)return EINVAL;
   if(!remesa_linux_memory_stage_masked_available(d))return EOPNOTSUPP;
   return staged_hre_copy(d,c);
}
bool
remesa_linux_memory_stage_fill_available(const struct remesa_linux_memory *d)
{return d&&d->staged&&d->stage_owned_context&&d->stage_fill_available;}
int
remesa_linux_memory_stage_fill(void *opaque,const struct remesa_gpu_fill *f)
{
   struct remesa_linux_memory *d=opaque;
   if(!d||!f)return EINVAL;
   if(!remesa_linux_memory_stage_fill_available(d))return ENOTSUP;
   if(d->private_poison)return EOWNERDEAD;
   struct held *b=find(d,f->destination.id);
   if(!b||!b->gpu_va)return EINVAL;
   if(b->poison)return EOWNERDEAD;
   if(b->cpu||b->external_cpu||d->stage_graph_active)return EBUSY;
   struct remesa_render_copy_request r={
      .version=REMESA_RENDER_COPY_VERSION,.action=REMESA_RENDER_COPY_STAGE_FILL,
      .context=d->context,.destination={0,f->destination.id,f->destination.width,
                                       f->destination.height,f->destination.stride},
      .sx=f->color,.dx=f->destination_x,.dy=f->destination_y,
      .width=f->width,.height=f->height},before=r;
   int e=memory_ioctl(d,DRM_IOCTL_REMESA_RENDER_COPY,&r),why=errno;
   if(e<0&&!memcmp(&r,&before,sizeof(r))&&
      (why==EINVAL||why==EACCES||why==ENOENT||why==ERANGE||why==EBUSY||
       why==EOPNOTSUPP||why==ENOMEM))return why;
   if(e||memcmp(&r,&before,sizeof(r)))return private_lab_uncertain(d);
   if(getenv("REMESA_HRE_RECEIPTS"))
      fprintf(stderr,"HRE_RENDERDRI_STAGE_FILL_RETIRED dst=%u\n",f->destination.id);
   return 0;
}
int
remesa_linux_memory_hre_copy(void *opaque, const struct remesa_gpu_copy *c)
{
   struct remesa_linux_memory *d = opaque;
   if (!d || !c || c->mask != REMESA_COPY_ALL)
      return EINVAL;
   if (d->staged)
      return staged_hre_copy(d, c);
   if (!d->private_active)
      return remesa_linux_memory_native_copy(opaque, c);
   struct remesa_twod_copy_request r = {
      .flags = REMESA_TWOD_COPY_DETACHED_GRAPH,
      .source = {c->source.id, c->source.width, c->source.height,
                 c->source.stride},
      .destination = {c->destination.id, c->destination.width,
                      c->destination.height, c->destination.stride},
      .source_x = c->source_x,
      .source_y = c->source_y,
      .destination_x = c->destination_x,
      .destination_y = c->destination_y,
      .width = c->width,
      .height = c->height,
      .budget_ms = 1000};
   return remesa_linux_memory_copy_2d(d, &r);
}

_Static_assert(sizeof(struct remesa_twod_fill_request) == 104,
               "fixed native fill ABI");
static int
fill_2d_mode(struct remesa_linux_memory *d,
             struct remesa_twod_fill_request *out, bool scanout)
{
   struct remesa_twod_fill_request r, before;
   struct held *b;
   int e;
   if (!d || !out ||
       (uintptr_t)out % _Alignof(struct remesa_twod_fill_request) ||
       sizeof(*out) > UINTPTR_MAX - (uintptr_t)out)
      return EINVAL;
   if (d->private_poison)
      return EOWNERDEAD;
   if (d->private_active)
      return EBUSY;
   r = *out;
   if (r.version || r.context || r.flags || r.reserved[0] || r.reserved[1] ||
       r.response_reserved || r.operation || r.cookie || r.stages ||
       r.retained || r.core || r.revision || r.error || !r.width || !r.height ||
       !r.budget_ms || r.budget_ms > 10000)
      return EINVAL;
   b = find(d, r.destination.id);
   if (!b || !b->gpu_va)
      return EINVAL;
   if (b->poison)
      return EOWNERDEAD;
   if (b->cpu || b->external_cpu)
      return EBUSY;
   if (d->recorder.record)
      return EOPNOTSUPP;
   if (scanout && (r.budget_ms > 1000 || (r.color & 0xff000000u)))
      return EINVAL;
   r.version = REMESA_TWOD_FILL_VERSION;
   if (scanout)
      r.flags = REMESA_TWOD_FILL_PRIVATE_SCANOUT;
   r.context = d->context;
   before = r;
   e = memory_ioctl(d, DRM_IOCTL_REMESA_TWOD_FILL, &r);
   if (e < 0) {
      int error = errno;
      if (!memcmp(&r, &before, sizeof r) &&
          (error == EINVAL || error == ENOTTY || error == EOPNOTSUPP ||
           error == EPERM || error == EACCES || error == EBUSY ||
           error == ENOMEM))
         return error;
      goto uncertain;
   }
   if (e ||
       memcmp(&r, &before,
              offsetof(struct remesa_twod_fill_request, operation)) ||
       r.response_reserved || !r.operation || r.operation <= d->copy_operation)
      goto uncertain;
   if (!scanout && r.error < 0 && r.error >= -4095 &&
       r.stages == REMESA_TWOD_FILL_PREPARED && !r.cookie && !r.retained &&
       !r.core && !r.revision) {
      d->copy_operation = r.operation;
      *out = r;
      return -r.error;
   }
   if (r.error || r.retained || r.stages != REMESA_TWOD_FILL_ALL ||
       !r.operation || !r.cookie || r.core != 0x01130000u ||
       r.revision != 0x00010201u)
      goto uncertain;
   d->copy_operation = r.operation;
   *out = r;
   return 0;
uncertain:
   if (scanout)
      d->private_poison = true;
   b->poison = true;
   return EOWNERDEAD;
}


int
remesa_linux_memory_fill_2d(struct remesa_linux_memory *d,
                            struct remesa_twod_fill_request *out)
{
   return fill_2d_mode(d, out, false);
}

int
remesa_linux_memory_native_scanout_fill(void *opaque, const struct remesa_gpu_fill *f)
{
   if (!f)
      return EINVAL;
   struct remesa_twod_fill_request r = {
      .destination = {f->destination.id, f->destination.width,
                      f->destination.height, f->destination.stride},
      .destination_x = f->destination_x,
      .destination_y = f->destination_y,
      .width = f->width,
      .height = f->height,
      .color = f->color,
      .budget_ms = 1000};
   /* The distinct flag prevents even a compatible old module from entering
    * its ambient fill executor. A refusal is never retried without the flag. */
   return fill_2d_mode(opaque, &r, true);
}

int
remesa_linux_memory_native_fill(void *opaque, const struct remesa_gpu_fill *f)
{
   if (!f)
      return EINVAL;
   struct remesa_twod_fill_request r = {
      .destination = {f->destination.id, f->destination.width,
                      f->destination.height, f->destination.stride},
      .destination_x = f->destination_x,
      .destination_y = f->destination_y,
      .width = f->width,
      .height = f->height,
      .color = f->color,
      .budget_ms = 1000};
   return remesa_linux_memory_fill_2d(opaque, &r);
}
