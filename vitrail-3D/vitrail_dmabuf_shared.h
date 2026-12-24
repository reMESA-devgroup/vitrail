/* SPDX-License-Identifier: MIT */
#ifndef REMESA_DMABUF_SHARED_H
#define REMESA_DMABUF_SHARED_H
#include "vitrail_dmabuf_snapshot.h"
#include <fcntl.h>
/* Owned linear BGRA storage. Caller serializes producer/consumer ownership;
 * DMA_BUF_IOCTL_SYNC alone does not establish GPU execution ordering. */
struct remesa_shared_image {
   int fd;
   uint32_t width, height, pitch, offset;
   size_t end, packed;
   uint64_t length;
   bool poisoned;
};
static inline int
remesa_shared_open(struct remesa_shared_image *s, int fd, uint32_t w,
                   uint32_t h, uint32_t pitch, uint32_t offset)
{
   if (!s || s->fd != -1 || fd < 0)
      return EINVAL;
   int owned = fcntl(fd, F_DUPFD_CLOEXEC, 0);
   if (owned < 0)
      return errno;
   off_t length = lseek(owned, 0, SEEK_END);
   int e = length < 0 ? errno : 0;
   size_t end = 0, packed = 0;
   if (!e && lseek(owned, 0, SEEK_SET) < 0)
      e = errno;
   if (!e)
      e = remesa_dmabuf_layout(w, h, pitch, offset, (uint64_t)length, &end,
                               &packed);
   if (!e)
      e = remesa_dmabuf_sync(owned, DMA_BUF_SYNC_START | DMA_BUF_SYNC_READ);
   if (!e && remesa_dmabuf_sync(owned, DMA_BUF_SYNC_END | DMA_BUF_SYNC_READ))
      e = EOWNERDEAD;
   if (e) {
      close(owned);
      return e;
   }
   *s = (struct remesa_shared_image){
      owned, w, h, pitch, offset, end, packed, (uint64_t)length, false};
   return 0;
}
static inline int
remesa_shared_transfer(struct remesa_shared_image *s, void *pixels,
                       size_t bytes, bool write)
{
   if (!s || s->fd < 0 || !pixels)
      return EINVAL;
   if (s->poisoned)
      return EOWNERDEAD;
   if (bytes < s->packed)
      return ENOSPC;
   void *p = mmap(NULL, s->end, PROT_READ | (write ? PROT_WRITE : 0),
                  MAP_SHARED, s->fd, 0);
   if (p == MAP_FAILED)
      return errno;
   uint64_t mode = write ? DMA_BUF_SYNC_WRITE : DMA_BUF_SYNC_READ;
   int e = remesa_dmabuf_sync(s->fd, DMA_BUF_SYNC_START | mode);
   if (!e) {
      size_t row = (size_t)s->width * 4;
      for (uint32_t y = 0; y < s->height; y++) {
         unsigned char *a =
            (unsigned char *)p + s->offset + (size_t)y * s->pitch;
         unsigned char *b = (unsigned char *)pixels + (size_t)y * row;
         if (write)
            memcpy(a, b, row);
         else
            memcpy(b, a, row);
      }
      if (remesa_dmabuf_sync(s->fd, DMA_BUF_SYNC_END | mode))
         e = EOWNERDEAD;
   }
   if (munmap(p, s->end))
      e = EOWNERDEAD;
   if (e == EOWNERDEAD)
      s->poisoned = true;
   return e;
}
static inline void
remesa_shared_close(struct remesa_shared_image *s)
{
   if (s && s->fd >= 0) {
      close(s->fd);
      s->fd = -1;
   }
}
#endif
