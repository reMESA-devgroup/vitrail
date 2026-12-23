/* SPDX-License-Identifier: MIT */
#ifndef REMESA_MEMORY_UAPI_H
#define REMESA_MEMORY_UAPI_H
#include <linux/types.h>
#include <drm/drm.h>
/* Laboratory per-file GEM-backed IDs; these IDs are NOT GEM handles for PRIME/KMS.
 * No submission opcode exists. This ioctl is not installed in the live driver.
 * IMPORT_HANDLE only resolves a handle already owned by the same drm_file;
 * it does not import a name, dma-buf fd or userspace pointer. All unused
 * request fields and padding must be zero. */
/* Version 2 changes backing IDs from five to six slot bits. Reject v1 clients
 * instead of letting old/new kernels interpret the same ID differently. */
#define REMESA_MEMORY_VERSION 2u
#define REMESA_MEMORY_CHUNK 4096u
/* Per-file backing slots are not job bindings. A job still admits at most 32
 * resources, while detached graph replacement may keep two complete graphs
 * alive in one memory session. IDs carry a six-bit slot and a generation. */
#define REMESA_MEMORY_OBJECTS 64u
#define REMESA_MEMORY_SLOT_BITS 6u
#define REMESA_MEMORY_SLOT_MASK (REMESA_MEMORY_OBJECTS-1u)
#define REMESA_MEMORY_ID_SLOT(id) ((id)&REMESA_MEMORY_SLOT_MASK)
#define REMESA_MEMORY_ID_GENERATION(id) ((id)>>REMESA_MEMORY_SLOT_BITS)
#ifndef REMESA_MEMORY_ID_MAKE
#define REMESA_MEMORY_ID_MAKE(generation,slot) \
 ((__u32)(((generation)<<REMESA_MEMORY_SLOT_BITS)|(slot)))
#endif
#ifndef REMESA_MEMORY_MAX_GENERATION
#define REMESA_MEMORY_MAX_GENERATION ((~(__u32)0)>>REMESA_MEMORY_SLOT_BITS)
#endif
enum remesa_memory_action {
 REMESA_MEM_CREATE=1, REMESA_MEM_PIN, REMESA_MEM_MAP, REMESA_MEM_UNMAP,
 REMESA_MEM_UNPIN, REMESA_MEM_DESTROY, REMESA_MEM_LEASE,
 REMESA_MEM_READ, REMESA_MEM_WRITE, REMESA_MEM_UNLEASE, REMESA_MEM_SYNC,
 REMESA_MEM_OPEN, REMESA_MEM_CLOSE, REMESA_MEM_INFO,
 REMESA_MEM_IMPORT_HANDLE, REMESA_MEM_IMPORT_SCANOUT
};
/* Exact Xorg-owned active primary scanout description. Kernel cross-checks it. */
struct remesa_memory_scanout {
 __u32 handle,framebuffer_id,width,height,pitch,format;
 __u32 reserved[2];
};
/* Snapshot of software ownership plus CPU page-table lookup verification.
 * These counts do not prove GPU TLB visibility or execution. */
struct remesa_memory_info {
 __u64 allocated_bytes,object_bytes,gpu_va;
 __u32 objects,pinned_objects,mapped_pages,leases,held_jobs,quarantined;
 __u32 object_pinned,object_mapped_pages,object_lease,verified_pages;
};
struct remesa_memory_request {
 __u32 version,action,id,flags;
 __u64 context,bytes,va,offset;
 __u32 length,reserved;
 __u8 data[REMESA_MEMORY_CHUNK];
};
#define DRM_REMESA_MEMORY 2
#define DRM_IOCTL_REMESA_MEMORY DRM_IOWR(DRM_COMMAND_BASE+DRM_REMESA_MEMORY,struct remesa_memory_request)
#endif
