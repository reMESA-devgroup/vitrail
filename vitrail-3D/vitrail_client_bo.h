/* SPDX-License-Identifier: MIT */
#ifndef REMESA_CLIENT_BO_H
#define REMESA_CLIENT_BO_H
#include <stdint.h>
#include <stdbool.h>
#include <errno.h>
#include <unistd.h>
#include <fcntl.h>
#include <sys/ioctl.h>
#include <drm.h>
#include <drm_mode.h>
/* Public KMS GEM allocation only, no private SGX BOs or privileged ioctl.
 * The returned PRIME fd owns the buffer after GEM_CLOSE. */
struct remesa_client_bo {
   int fd;
   uint32_t pitch;
   uint64_t size;
};
struct remesa_client_bo_ops {
   int (*call)(int, unsigned long, void *);
   int (*close_fd)(int);
};
static inline int
remesa_client_bo_alloc(const struct remesa_client_bo_ops *ops, int card,
                       uint32_t w, uint32_t h, struct remesa_client_bo *out)
{
   if (!ops || !ops->call || !ops->close_fd || card < 0 || !out ||
       out->fd != -1 || !w || !h || w > 2048 || h > 2048)
      return EINVAL;
   struct drm_mode_create_dumb create = {.width = w, .height = h, .bpp = 32};
   int e = ops->call(card, DRM_IOCTL_MODE_CREATE_DUMB, &create);
   if (e)
      return e;
   if (!create.handle)
      return EOWNERDEAD;
   struct drm_prime_handle prime = {.handle = create.handle,
                                    .flags = DRM_CLOEXEC | DRM_RDWR,
                                    .fd = -1};
   struct drm_gem_close drop = {.handle = create.handle};
   if (create.width != w || create.height != h || create.bpp != 32 ||
       create.flags || create.pitch < (uint64_t)w * 4 || create.pitch % 4 ||
       create.size < (uint64_t)create.pitch * h ||
       create.size > 32u * 1024u * 1024u)
      e = EPROTO;
   else
      e = ops->call(card, DRM_IOCTL_PRIME_HANDLE_TO_FD, &prime);
   int close_error = ops->call(card, DRM_IOCTL_GEM_CLOSE, &drop);
   /* Don't keep allocating if the caller's DRM file may retain the handle */
   if (close_error)
      e = EOWNERDEAD;
   if (!e && prime.fd < 0)
      e = EPROTO;
   if (e) {
      if (prime.fd >= 0 && ops->close_fd(prime.fd))
         return EOWNERDEAD;
      return e;
   }
   *out = (struct remesa_client_bo){prime.fd, create.pitch, create.size};
   return 0;
}
#endif
