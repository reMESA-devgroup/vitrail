/* SPDX-License-Identifier: MIT */
#ifndef REMESA_SAP_RELOC_H
#define REMESA_SAP_RELOC_H
#include <stdint.h>
#include <errno.h>
typedef uint64_t remesa_ta_ref_u64;
static inline int remesa_sap_reloc(remesa_ta_ref_u64 base,
 remesa_ta_ref_u64 extent,unsigned access,unsigned required,
 remesa_ta_ref_u64 addr,remesa_ta_ref_u64 bytes,unsigned align)
{
 const remesa_ta_ref_u64 end=0x100000000ULL;
 if(!align||(align&(align-1))||addr<4096||addr>=end||
    (addr&(align-1))||!bytes||bytes>end-addr)return ERANGE;
 if(base<4096||base>=end||!extent||extent>end-base)return ERANGE;
 if(addr<base||addr-base>=extent)return ENOENT;
 if(bytes>extent-(addr-base))return ERANGE;
 return access==required?0:EACCES;
}
#endif
