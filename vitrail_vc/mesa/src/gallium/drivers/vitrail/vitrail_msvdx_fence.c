/* SPDX-License-Identifier: MIT */

#include "vitrail_msvdx_fence.h"

#include <errno.h>
#include <linux/sync_file.h>
#include <poll.h>
#include <sys/ioctl.h>

static int
fence_ioctl(int fd, unsigned long request, void *data)
{
   return ioctl(fd, request, data);
}

int
vitrail_msvdx_check_fence(int fence_fd, int timeout_ms,
                        vitrail_msvdx_ioctl_fn ioctl_fn,
                        struct vitrail_msvdx_completion *completion)
{
   struct pollfd pfd = {
      .fd = fence_fd,
      .events = POLLIN,
   };
   struct sync_file_info info = {0};

   if (!completion)
      return -EINVAL;
   *completion = (struct vitrail_msvdx_completion){0};
   if (fence_fd < 0 || timeout_ms < 0)
      return -EINVAL;

   int ret = poll(&pfd, 1, timeout_ms);
   if (ret < 0)
      return -errno;
   if (!ret)
      return -ETIMEDOUT;
   if (pfd.revents & POLLNVAL)
      return -EBADF;
   if (!(pfd.revents & (POLLIN | POLLERR)))
      return -EIO;

   /* No victory lap just because the fd is readable. Potato500 owes us
    * a terminal status, not just a notification. */
   if (!ioctl_fn)
      ioctl_fn = fence_ioctl;
   errno = 0;
   if (ioctl_fn(fence_fd, SYNC_IOC_FILE_INFO, &info))
      return errno ? -errno : -EIO;
   if (!info.status)
      return -EAGAIN;
   if (info.status > 1 || info.pad)
      return -EPROTO;

   completion->terminal = true;
   completion->status = info.status;
   return 0;
}
