/* SPDX-License-Identifier: MIT
 * Original Vitrail helper for the public Poulsbo USE/PDS base-register fields.
 * No MMIO, hardware instruction encoding, submission, or privilege changes.
 */
#ifndef VITRAIL_PUBLIC_PROGRAM_REGS_H
#define VITRAIL_PUBLIC_PROGRAM_REGS_H
#include <stdint.h>
enum vitrail_public_use_master {
   VITRAIL_PUBLIC_USE_VERTEX = 0,
   VITRAIL_PUBLIC_USE_PIXEL = 1,
   VITRAIL_PUBLIC_USE_EDM = 3
};
struct vitrail_public_use_base {
   uint32_t address_field;
   enum vitrail_public_use_master master;
};
int vitrail_public_use_offset(unsigned bank, uint32_t *offset);
int vitrail_public_use_pack(struct vitrail_public_use_base input, uint32_t *word);
int vitrail_public_use_unpack(uint32_t word, struct vitrail_public_use_base *out);
int vitrail_public_use_pack_address(uint64_t address,
                                   enum vitrail_public_use_master master,
                                   uint32_t *word);
int vitrail_public_pds_pack_address(uint64_t address, uint32_t *word);
uint32_t vitrail_public_pds_offset(void);
#endif
