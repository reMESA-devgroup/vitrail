/* SPDX-License-Identifier: MIT; CPU-only public register field round trips. */
#include "vitrail_public_program_regs.h"
#include <assert.h>
#include <errno.h>
#include <stdio.h>
int main(void)
{
   uint32_t word, offset;
   for (unsigned bank = 0; bank < 16; ++bank) {
      assert(!vitrail_public_use_offset(bank, &offset));
      assert(offset == 0x0a0c + bank * 4);
   }
   assert(vitrail_public_use_offset(16, &offset) == ERANGE);
   unsigned cases = 0;
   for (unsigned m = 0; m < 4; ++m) {
      for (uint32_t i = 0; i < 0x2000000; i += 4093) {
         struct vitrail_public_use_base v = {i, m}, decoded = {0};
         word = 0xdeadbeef;
         if (m == 2) {
            assert(vitrail_public_use_pack(v, &word) == EINVAL);
            assert(word == 0xdeadbeef);
            continue;
         }
         assert(!vitrail_public_use_pack(v, &word));
         assert(word == i + (m << 25));
         assert(!vitrail_public_use_unpack(word, &decoded));
         assert(decoded.address_field == i && decoded.master == m);
         ++cases;
      }
   }
   assert(vitrail_public_use_pack_address(1, 0, &word) == EINVAL);
   assert(!vitrail_public_use_pack_address(0xffffff80, 1, &word));
   assert(word == 0x03ffffff);
   assert(vitrail_public_use_pack_address(UINT64_C(0x100000000), 0, &word) == ERANGE);
   assert(vitrail_public_pds_pack_address(1, &word) == EINVAL);
   assert(!vitrail_public_pds_pack_address(0xfff00000, &word));
   assert(word == 0xfff00000 && vitrail_public_pds_offset() == 0xab8);
   printf("PASS %u USE round trips; 16 base offsets, reserved master, PDS alignment, bounds\n", cases);
   return 0;
}
