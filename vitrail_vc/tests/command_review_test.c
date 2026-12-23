/* SPDX-License-Identifier: MIT */
#include <assert.h>
#include <errno.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>
#include "remesa_vaapi_msvdx_state.h"

static uint32_t le32(const uint8_t *p)
{
   return (uint32_t)p[0] | (uint32_t)p[1] << 8 |
          (uint32_t)p[2] << 16 | (uint32_t)p[3] << 24;
}

int main(void)
{
   uint8_t message[32], slice[16], vlc[180], setup[188], codebook[1040];
   struct remesa_vaapi_msvdx_relocation rel, output_rel[3];
   size_t count=0;
   assert(!remesa_vaapi_msvdx_render_message_encode(message,sizeof(message),
             0x1000,64,1,0,0,1199,0));
   assert(message[0]==32 && message[1]==0x81 && message[2]==16);
   assert(le32(message+4)==0 && le32(message+16)==0);
   assert(remesa_vaapi_msvdx_render_message_encode(message,sizeof(message),
             0x1001,64,1,0,0,1199,0)==-EINVAL);

   assert(!remesa_vaapi_msvdx_h264_slice_commands_encode(slice,sizeof(slice),
             32,100,8,0,&rel));
   assert(rel.source_bytes==100 && rel.source_bo_offset==32);
   assert(remesa_vaapi_msvdx_h264_slice_commands_encode(slice,sizeof(slice),
             32,100,800,0,&rel)==-EINVAL);

   assert(!remesa_vaapi_msvdx_h264_vlc_registers_encode(vlc,sizeof(vlc)));
   assert(le32(vlc)==0x10000016u);
   assert(le32(vlc+8)==0x00026000u && le32(vlc+176)==0x0108282au);
   assert(remesa_vaapi_msvdx_h264_vlc_registers_encode(vlc,sizeof(vlc)-1)==-EINVAL);
   assert(!remesa_vaapi_msvdx_h264_vlc_setup_encode(setup,sizeof(setup),0,&rel));
   assert(rel.source_bytes==1040 && rel.resource_role==REMESA_MSVDX_RESOURCE_H264_VLC_TABLE);
   assert(!remesa_vaapi_msvdx_h264_vlc_table_copy(codebook,sizeof(codebook)));
   assert(codebook[0]==0 && codebook[1]==0x40);

   struct remesa_va_h264_slice_span span={.slice_type=2};
   struct remesa_va_h264_frame frame={.target=1,.slice_count=1,.slices=&span,
      .picture={.width=640,.height=480,.macroblocks=1200,.current_surface=1}};
   struct remesa_va_surface_info surface={.width=640,.height=480,.pitch=1024,
      .allocated_height=480,.handle=3,.chroma_offset=491520,.bytes=737280};
   uint8_t front[60], back[40], output[52];
   assert(!remesa_vaapi_msvdx_h264_baseline_frontend_encode(&frame,
      REMESA_VA_PROFILE_H264_BASELINE,0,front,sizeof(front)));
   assert(!remesa_vaapi_msvdx_h264_baseline_backend_encode(&frame,
      REMESA_VA_PROFILE_H264_BASELINE,0,back,sizeof(back),&rel));
   assert(rel.command_offset==32 && le32(back+32)==0);
   assert(!remesa_vaapi_msvdx_h264_baseline_output_encode(&frame,
      REMESA_VA_PROFILE_H264_BASELINE,0,&surface,output,sizeof(output),
      output_rel,3,&count));
   assert(count==3 && le32(output+16)==0 && le32(output+20)==0 && le32(output+28)==0);
   for (size_t i=0;i<count;i++)
     assert(le32(output+output_rel[i].command_offset)==0);
   surface.pitch++;
   assert(remesa_vaapi_msvdx_h264_baseline_output_encode(&frame,
      REMESA_VA_PROFILE_H264_BASELINE,0,&surface,output,sizeof(output),
      output_rel,3,&count)==-EOPNOTSUPP);
   puts("PASS: host command encoding, VLC table, relocation placeholders, rejection cases");
   return 0;
}
