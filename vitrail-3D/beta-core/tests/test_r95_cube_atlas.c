/* SPDX-License-Identifier: MIT; independently check each replicated edge,
 * six faces, row padding, and refusal of invalid storage. No GPU. */
#include "../vitrail_cube_atlas.h"
#include <assert.h>
#include <stdlib.h>
#include <stdio.h>
int main(void)
{
 unsigned tested=0;
 for(unsigned n=1;n<=256;n*=2)for(unsigned rgba=0;rgba<2;rgba++){
   size_t stride=4*n+16,face=stride*n+32,bytes=6*face,pitch=32*n+16,extent=4*n*pitch;
   uint8_t *s=malloc(bytes),*a=malloc(extent);assert(s&&a);memset(s,0xa5,bytes);
   for(unsigned f=0;f<6;f++)for(unsigned y=0;y<n;y++)for(unsigned x=0;x<n;x++){
      uint8_t *p=s+f*face+y*stride+4*x;p[0]=f*17+x;p[1]=y;p[2]=x^y;p[3]=255;
   }
   memset(a,0xa5,extent);
   assert(remesa_cube_pack(n,s,bytes,stride,face,a,extent-1,pitch,rgba)==EINVAL);
   for(size_t i=0;i<extent;i++)assert(a[i]==0xa5);
   assert(!remesa_cube_pack(n,s,bytes,stride,face,a,extent,pitch,rgba));
   for(unsigned y=0;y<4*n;y++)for(unsigned x=0;x<8*n;x++){
      unsigned f=(y/(2*n))*4+x/(2*n);
      uint8_t *q=a+y*pitch+4*x;
      if(f>=6){assert(!(q[0]|q[1]|q[2]|q[3]));continue;}
      int j=(int)(x%(2*n))-(int)n/2,k=(int)(y%(2*n))-(int)n/2;
      unsigned sx=j<0?0:j>=(int)n?n-1:(unsigned)j,sy=k<0?0:k>=(int)n?n-1:(unsigned)k;
      const uint8_t *p=s+f*face+sy*stride+4*sx;
      assert(q[0]==p[rgba?2:0]&&q[1]==p[1]&&q[2]==p[rgba?0:2]&&q[3]==p[3]);
      tested++;
   }
   for(unsigned y=0;y<4*n;y++)for(unsigned x=32*n;x<pitch;x++)assert(!a[y*pitch+x]);
   free(s);free(a);
 }
 assert(!remesa_cube_size(0)&&!remesa_cube_size(257)&&!remesa_cube_size(3));
 printf("PASS cube atlas %u face/gutter texels and invalid extent; CPU upload only GPU0\n",tested);
}
