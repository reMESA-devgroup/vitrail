/* SPDX-License-Identifier: MIT */
#ifndef VITRAIL_BLIT_RECT_H
#define VITRAIL_BLIT_RECT_H
#include <stdint.h>
#include <stdbool.h>
#include <errno.h>
#include <limits.h>
struct remesa_blit_axis {
    uint32_t source, destination, length;
};
static inline int64_t remesa_blit_min64(int64_t a,int64_t b){return a<b?a:b;}
static inline int64_t remesa_blit_max64(int64_t a,int64_t b){return a>b?a:b;}
/* Compute a common interval in the original rectangle's coordinates.
 * Source/destination shift together, including clipping against a
 * destination scissor. Use wide arithmetic even for adversarial endpoints. */
static inline int
remesa_blit_axis_clip(int src,int dst,int src_span,int dst_span,
                     uint32_t src_limit,uint32_t dst_limit,
                     bool scissor,uint32_t min,uint32_t max,
                     struct remesa_blit_axis *out)
{
    if(!out||src_span!=dst_span||src_limit>INT_MAX||dst_limit>INT_MAX||
       (scissor&&max<min))return EINVAL;
    int64_t s=src,d=dst,n=src_span;
    if(n<0){s+=n;d+=n;n=-n;}
    int64_t lo=remesa_blit_max64(0,remesa_blit_max64(-s,-d));
    int64_t hi=remesa_blit_min64(n,remesa_blit_min64((int64_t)src_limit-s,(int64_t)dst_limit-d));
    if(scissor){
        lo=remesa_blit_max64(lo,(int64_t)min-d);
        hi=remesa_blit_min64(hi,(int64_t)max-d);
    }
    struct remesa_blit_axis r={0};
    if(hi>lo){
        r.source=(uint32_t)(s+lo);
        r.destination=(uint32_t)(d+lo);
        r.length=(uint32_t)(hi-lo);
    }
    *out=r;
    return 0;
}
#endif
