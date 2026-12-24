/* SPDX-License-Identifier: MIT */
#ifndef REMESA_DMABUF_SNAPSHOT_H
#define REMESA_DMABUF_SNAPSHOT_H
/* Single-plane linear 32-bit DMA-BUF CPU staging. No GPU alias or EGL claim.
 * The caller owns a producer-complete interval and retains the input fd. */
#include <errno.h>
#include <stdint.h>
#include <stdbool.h>
#include <stddef.h>
#include <string.h>
#include <sys/types.h>
#include <sys/mman.h>
#include <sys/ioctl.h>
#include <unistd.h>
#include <linux/dma-buf.h>
#define REMESA_PRIME_STAGING_MAX (64u * 1024u * 1024u)
static inline int
remesa_dmabuf_layout(uint32_t width, uint32_t height, uint32_t pitch,
                     uint32_t offset, uint64_t capacity, size_t *end,
                     size_t *packed)
{
   if (!width || !height || width > 2048 || height > 2048 || !end || !packed ||
       (pitch & 3u) || (offset & 3u) || pitch < (uint64_t)width * 4)
      return EINVAL;
   uint64_t n =
      (uint64_t)offset + (uint64_t)(height - 1) * pitch + (uint64_t)width * 4;
   if (n > capacity || n > SIZE_MAX || n > REMESA_PRIME_STAGING_MAX)
      return EOVERFLOW;
   *end = (size_t)n;
   *packed = (size_t)width * height * 4;
   return 0;
}
static inline void
remesa_dmabuf_copy_pixels(unsigned char *dst, const unsigned char *src,
                          uint32_t width, uint32_t height, uint32_t pitch,
                          bool rgba, bool opaque)
{
   for (uint32_t y = 0; y < height; y++) {
      const unsigned char *row = src + (size_t)y * pitch;
      for (uint32_t x = 0; x < width; x++, row += 4, dst += 4) {
         dst[0] = row[rgba ? 2 : 0];
         dst[1] = row[1];
         dst[2] = row[rgba ? 0 : 2];
         dst[3] = opaque ? 255 : row[3];
      }
   }
}
static inline int
remesa_dmabuf_sync(int fd, uint64_t flags)
{
   struct dma_buf_sync sync = {.flags = flags};
   int rc;
   do {
      rc = ioctl(fd, DMA_BUF_IOCTL_SYNC, &sync);
   } while (rc < 0 && errno == EINTR);
   return rc < 0 ? errno : 0;
}
/* Size obtained from the DMA-BUF llseek ABI; no assumptions from pitch.
 * Map from zero, apply offset exactly once. Never upload before SYNC END.
 * A normal file cannot pass DMA_BUF_IOCTL_SYNC. */
static inline int
remesa_dmabuf_read(int fd, uint32_t width, uint32_t height, uint32_t pitch,
                   uint32_t offset, bool rgba, bool opaque, unsigned char *dst,
                   size_t dst_size)
{
   if (fd < 0 || !dst)
      return EINVAL;
   off_t length = lseek(fd, 0, SEEK_END);
   if (length < 0)
      return errno;
   if (lseek(fd, 0, SEEK_SET) < 0)
      return errno;
   size_t end, packed;
   int err = remesa_dmabuf_layout(width, height, pitch, offset,
                                  (uint64_t)length, &end, &packed);
   if (err)
      return err;
   if (dst_size < packed)
      return ENOSPC;
   void *ptr = mmap(NULL, end, PROT_READ, MAP_SHARED, fd, 0);
   if (ptr == MAP_FAILED)
      return errno;
   err = remesa_dmabuf_sync(fd, DMA_BUF_SYNC_START | DMA_BUF_SYNC_READ);
   if (!err) {
      remesa_dmabuf_copy_pixels(dst, (const unsigned char *)ptr + offset, width,
                                height, pitch, rgba, opaque);
      if (remesa_dmabuf_sync(fd, DMA_BUF_SYNC_END | DMA_BUF_SYNC_READ))
         err = EOWNERDEAD;
   }
   if (munmap(ptr, end))
      err = EOWNERDEAD;
   return err;
}
#endif
