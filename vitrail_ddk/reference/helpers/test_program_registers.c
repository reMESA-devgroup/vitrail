/* SPDX-License-Identifier: MIT */
/* Host arithmetic fixture: no MMIO, DMA, PDS execution or GPU submission. */
#include "vitrail_program_registers.h"
#include <assert.h>
#include <errno.h>
#include <stdio.h>

int main(void)
{
   uint32_t word = 0, offset = 0;
   uint64_t base = 0;
   enum remesa_use_data_master master = REMESA_USE_EDM;
   assert(!remesa_use_base_offset(0, &offset) && offset == 0x0a0c);
   assert(!remesa_use_base_offset(15, &offset) && offset == 0x0a48);
   assert(remesa_use_base_offset(16, &offset) == ERANGE && offset == 0x0a48);
   assert(!remesa_use_base_pack_address(0x100000, REMESA_USE_PIXEL, &word));
   assert(word == 0x02002000);
   assert(!remesa_use_base_unpack_address(word, &base, &master));
   assert(base == 0x100000 && master == REMESA_USE_PIXEL);
   assert(remesa_use_base_pack_address(0x100001, REMESA_USE_PIXEL, &word) == EINVAL);
   assert(word == 0x02002000);
   assert(!remesa_pds_base_pack(0x200000, &word) && word == 0x200000);
   assert(remesa_pds_base_pack(0x200001, &word) == EINVAL && word == 0x200000);
   assert(!remesa_pds_base_unpack(word, &base) && base == 0x200000);
   struct remesa_use_entry_request req = {
      .allocation_address = 0x100000, .allocation_bytes = 4096,
      .entry_offset = 16, .program_bytes = 8, .bank = 3,
      .data_master = REMESA_USE_VERTEX
   };
   struct remesa_use_entry_plan plan;
   struct remesa_use_entry_fixup_fields fixup;
   assert(!remesa_use_entry_prepare(&req, &plan));
   assert(!remesa_use_entry_preview_fixup(&plan, &word) && word == 0x103);
   assert(!remesa_use_entry_decode_fixup(word, &fixup));
   assert(fixup.bank == 3 && fixup.entry_byte_offset == 16);
   assert(remesa_use_entry_decode_fixup(word | 0x80000, &fixup) == EINVAL);
   struct remesa_program_register_evidence e;
   remesa_program_register_evidence(&e);
   assert(e.use_banks == 16 && !e.rev121_verified && !e.instruction_fields_known);
   puts("PASS: launch-register field arithmetic (host only)");
   return 0;
}
