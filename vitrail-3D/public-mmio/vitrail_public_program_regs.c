/* SPDX-License-Identifier: MIT
 * Arithmetic based solely on public register declarations and historical
 * documented CPU programming contracts, not the proprietary shader encoders.
 * Primary evidence (numerical facts; no GPL driver implementation copied):
 * https://github.com/torvalds/linux/blob/2c85ebc57b3e1817b6ce1a6b703928e113a90442/drivers/gpu/drm/gma500/psb_reg.h
 * PSB_CR_USE_CODE_BASE0..15, _PSB_CUC_BASE_* and PSB_CR_PDS_EXEC_BASE.
 * https://github.com/gregkh/psb-kmp/blob/98b5307e5158a9ac401b29128ddd1184ae06b4d7/psb_regman.c
 * psb_use_reg_set() corroborates address-field programming.
 * PSB_ALPL is defined in psb_drv.h at the same revision.
 * This is a field codec, not a complete hardware launch contract.
 */
#include "vitrail_public_program_regs.h"
#include <errno.h>

static int valid_master(enum vitrail_public_use_master master)
{
   return master == VITRAIL_PUBLIC_USE_VERTEX ||
          master == VITRAIL_PUBLIC_USE_PIXEL ||
          master == VITRAIL_PUBLIC_USE_EDM;
}

int vitrail_public_use_offset(unsigned bank, uint32_t *offset)
{
   if (!offset) return EINVAL;
   if (bank >= 16) return ERANGE;
   *offset = UINT32_C(0x0a0c) + 4u * bank;
   return 0;
}

int vitrail_public_use_pack(struct vitrail_public_use_base input, uint32_t *word)
{
   if (!word || !valid_master(input.master)) return EINVAL;
   if (input.address_field > UINT32_C(0x01ffffff)) return ERANGE;
   *word = input.address_field | ((uint32_t)input.master << 25);
   return 0;
}

int vitrail_public_use_unpack(uint32_t word, struct vitrail_public_use_base *out)
{
   if (!out || (word & ~UINT32_C(0x07ffffff))) return EINVAL;
   struct vitrail_public_use_base result = {
      .address_field = word & UINT32_C(0x01ffffff),
      .master = (enum vitrail_public_use_master)(word >> 25)
   };
   if (!valid_master(result.master)) return EINVAL;
   *out = result;
   return 0;
}

int vitrail_public_use_pack_address(uint64_t address,
                                   enum vitrail_public_use_master master,
                                   uint32_t *word)
{
   if (address > UINT32_MAX) return ERANGE;
   if (address & 127u) return EINVAL;
   return vitrail_public_use_pack((struct vitrail_public_use_base) {
      .address_field = (uint32_t)(address >> 7),
      .master = master
   }, word);
}

/* The public PDS register has a 1 MiB aligned address field. No proof of an
 * actual allocation, reachable GPU VA, or a usable task is implied. */
int vitrail_public_pds_pack_address(uint64_t address, uint32_t *word)
{
   if (!word) return EINVAL;
   if (address > UINT32_MAX) return ERANGE;
   if (address & UINT64_C(0xfffff)) return EINVAL;
   *word = (uint32_t)address;
   return 0;
}

uint32_t vitrail_public_pds_offset(void)
{
   return UINT32_C(0x0ab8);
}
