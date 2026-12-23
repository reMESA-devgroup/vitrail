/* SPDX-License-Identifier: MIT
 * Native GPU cube sampling via a padded 2D backing. Face selection and
 * projection are shader ALU, never evaluated on the CPU. This module only
 * lays out uploaded texels. Faces follow GL +X,-X,+Y,-Y,+Z,-Z order.
 * A 2N square cell contains a centered N-square face plus repeated edges.
 * Four columns/two rows form a power-of-two 8N by 4N atlas. */
#ifndef VITRAIL_CUBE_ATLAS_H
#define VITRAIL_CUBE_ATLAS_H
#include <stdbool.h>
#include <stdint.h>
#include <stddef.h>
#include <errno.h>
#include <string.h>
#define REMESA_CUBE_MAX_FACE 256u
static inline bool remesa_cube_size(unsigned n)
{return n && n<=REMESA_CUBE_MAX_FACE && !(n&(n-1u));}
static inline int remesa_cube_pack(unsigned n,const void *source,size_t bytes,
 size_t stride,size_t face_stride,void *atlas,size_t atlas_bytes,size_t pitch,bool rgba)
{
 if(!remesa_cube_size(n)||!source||!atlas||stride<(size_t)n*4||
    stride>SIZE_MAX/n||face_stride<stride*n||face_stride>SIZE_MAX/6||
    bytes<face_stride*6||pitch<(size_t)n*32||pitch>SIZE_MAX/(4*n)||
    atlas_bytes<pitch*4*n)return EINVAL;
 /* All unused cells and row padding are deterministic. */
 memset(atlas,0,pitch*4*n);
 const uint8_t *src=source;uint8_t *out=atlas;
 for(unsigned f=0;f<6;f++)for(unsigned y=0;y<2*n;y++)for(unsigned x=0;x<2*n;x++){
   int sx=(int)x-(int)n/2,sy=(int)y-(int)n/2;
   if(sx<0)sx=0;
   if(sy<0)sy=0;
   if(sx>=(int)n)sx=n-1;
   if(sy>=(int)n)sy=n-1;
   const uint8_t *p=src+f*face_stride+(size_t)sy*stride+4*sx;
   uint8_t *q=out+((f/4)*2*n+y)*pitch+4*((f%4)*2*n+x);
   if(rgba){q[0]=p[2];q[1]=p[1];q[2]=p[0];q[3]=p[3];}
   else memcpy(q,p,4);
 }
 return 0;
}
#endif
