/* SPDX-License-Identifier: MIT */
#include <assert.h>
#include <errno.h>
#include <stddef.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>
#include <unistd.h>
#include <linux/sync_file.h>
#include "remesa/msvdx_uapi.h"
#include "remesa/video_bo_uapi.h"
#include "vitrail_msvdx.h"
#include "vitrail_msvdx_fence.h"
#include "remesa_vaapi_contract.h"
#include "remesa_vaapi_h264_frame.h"

_Static_assert(sizeof(struct remesa_msvdx_submit_request)==72, "submit layout");
_Static_assert(offsetof(struct remesa_msvdx_submit_request,out_fence_fd)==56, "fence offset");
_Static_assert(sizeof(struct remesa_msvdx_caps_query)==32, "caps layout");
_Static_assert(sizeof(struct remesa_msvdx_uapi_resource)==28, "resource layout");
_Static_assert(sizeof(struct remesa_video_bo_create)==32, "BO layout");

static unsigned advertised;
static int terminal;
static int fake_caps(int fd, unsigned long command, void *data)
{
   (void)fd;
   assert(command == DRM_IOCTL_REMESA_MSVDX_GET_CAPS);
   struct remesa_msvdx_caps_query *q = data;
   assert(remesa_msvdx_caps_query_valid(q));
   remesa_msvdx_caps_query_reply(q, advertised == 1, advertised == 2);
   return 0;
}
static int fake_fence(int fd, unsigned long command, void *data)
{
   (void)fd;
   assert(command == SYNC_IOC_FILE_INFO);
   ((struct sync_file_info *)data)->status=terminal;
   return 0;
}

int main(void)
{
   struct vitrail_msvdx_caps caps;
   advertised=0;
   assert(!vitrail_msvdx_query_caps(0, false, fake_caps, &caps));
   assert(caps.admission==VITRAIL_MSVDX_UNAVAILABLE);
   advertised=2;
   assert(!vitrail_msvdx_query_caps(0,false,fake_caps,&caps));
   assert(caps.admission==VITRAIL_MSVDX_UNAVAILABLE);
   assert(!vitrail_msvdx_query_caps(0,true,fake_caps,&caps));
   assert(caps.admission==VITRAIL_MSVDX_TEST_ONLY);
   advertised=1;
   assert(!vitrail_msvdx_query_caps(0,false,fake_caps,&caps));
   assert(caps.admission==VITRAIL_MSVDX_QUALIFIED);

   unsigned char prefix[]={0,0}, tail[]={1,0x65,0x88,0x80}, out[8];
   const void *chunks[]={prefix,tail};
   unsigned sizes[]={sizeof(prefix),sizeof(tail)};
   size_t written=0;
   assert(!vitrail_msvdx_pack_slice(2,chunks,sizes,out,sizeof(out),&written));
   assert(written==3 && !memcmp(out,tail+1,3));
   assert(vitrail_msvdx_pack_slice(2,chunks,sizes,out,2,&written)==-ENOSPC);

   int fds[2];
   assert(!pipe(fds));
   struct vitrail_msvdx_completion done;
   assert(vitrail_msvdx_check_fence(fds[0],0,fake_fence,&done)==-ETIMEDOUT);
   assert(write(fds[1],"x",1)==1);
   terminal=0;
   assert(vitrail_msvdx_check_fence(fds[0],0,fake_fence,&done)==-EAGAIN);
   terminal=-EIO;
   assert(!vitrail_msvdx_check_fence(fds[0],0,fake_fence,&done));
   assert(done.terminal && done.status==-EIO);
   terminal=1;
   assert(!vitrail_msvdx_check_fence(fds[0],0,fake_fence,&done));
   assert(done.terminal && done.status==1);
   close(fds[0]); close(fds[1]);

   struct remesa_va_surface_lifetime life={0};
   assert(!remesa_va_surface_begin_decode(&life,1));
   assert(!remesa_va_surface_submit_decode(&life));
   assert(remesa_va_surface_decode_retired(&life,2,1)==-EINVAL);
   assert(!remesa_va_surface_decode_retired(&life,1,1));
   assert(!remesa_va_surface_reference_get(&life));
   assert(remesa_va_surface_recycle(&life)==-EBUSY);
   assert(!remesa_va_surface_reference_put(&life));
   assert(!remesa_va_surface_recycle(&life));
   struct remesa_va_nv12_layout layout;
   assert(!remesa_va_nv12_layout(640,480,&layout));
   assert(layout.pitch==1024 && layout.chroma_offset==491520 && layout.total_bytes==737280);
   assert(remesa_va_nv12_layout(641,480,&layout)==-EINVAL);

   VAPictureParameterBufferH264 pic={0};
   pic.CurrPic.picture_id=1;
   pic.picture_width_in_mbs_minus1=39;
   pic.picture_height_in_mbs_minus1=29;
   pic.seq_fields.bits.frame_mbs_only_flag=1;
   pic.seq_fields.bits.chroma_format_idc=1;
   for (unsigned i=0;i<16;i++)
     pic.ReferenceFrames[i].flags=VA_PICTURE_H264_INVALID;
   struct remesa_va_h264_picture_info info;
   assert(!remesa_va_h264_validate_picture(&pic,&info));
   assert(info.width==640 && info.height==480);
   pic.pic_fields.bits.entropy_coding_mode_flag=1;
   assert(remesa_va_h264_validate_picture(&pic,&info)==-EOPNOTSUPP);
   puts("PASS: host ABI, H.264 admission, NAL packing, fence status and surface lifetime");
   return 0;
}
