/* SPDX-License-Identifier: MIT
 * Original arithmetic referencing:
 * Linux v5.10 drivers/gpu/drm/gma500/psb_drv.h
 * blob 9569263413164f861724bc378eb6b728a294baec
 * Linux v5.10 drivers/gpu/drm/gma500/mmu.c
 * blob 505044c9a6732483411d4d03a8afe9fab7cb7db4
 * Both upstream files are GPL-2.0-only with original notices.
 * This is a new host codec for the numeric field facts, not imported code.
 */
#include "native-fields.h"
#include <stddef.h>

bool vd_va_split(uint64_t a, struct vd_va_fields *out)
{
    if (!out || a > UINT32_MAX)
        return false;
    struct vd_va_fields f = {
        (uint32_t)(a / UINT64_C(4194304)),
        (uint32_t)((a / UINT64_C(4096)) % 1024),
        (uint32_t)(a % 4096)
    };
    *out = f;
    return true;
}

bool vd_va_join(struct vd_va_fields f, uint64_t *out)
{
    if (!out || f.directory >= 1024 || f.table >= 1024 ||
        f.offset >= 4096)
        return false;
    *out = (uint64_t)f.directory * 4194304 +
           (uint64_t)f.table * 4096 + f.offset;
    return true;
}

bool vd_span_plan(uint64_t a, uint64_t bytes, struct vd_va_span *out)
{
    if (!out || !bytes || a > UINT32_MAX ||
        bytes > (UINT64_C(1) << 32) - a)
        return false;
    const uint64_t last = a + bytes - 1;
    struct vd_va_span s = {0};
    if (!vd_va_split(a, &s.first) || !vd_va_split(last, &s.last))
        return false;
    s.pages = last / 4096 - a / 4096 + 1;
    *out = s;
    return true;
}

bool vd_pte_pack(struct vd_pte v, uint32_t *out)
{
    if (!out || v.page_address > UINT32_MAX || v.page_address % 4096 ||
        (v.access != VD_RW && v.access != VD_RO && v.access != VD_WO))
        return false;
    const unsigned permission = v.access == VD_RO ? 4 :
                                v.access == VD_WO ? 2 : 0;
    *out = (uint32_t)v.page_address | 1u | permission |
           (v.cached ? 8u : 0u);
    return true;
}

bool vd_pte_unpack(uint32_t word, struct vd_pte *out)
{
    if (!out || !(word & 1u) || (word & 0xff0u) ||
        (word & 6u) == 6u)
        return false;
    struct vd_pte v;
    v.page_address = (uint64_t)(word & UINT32_C(0xfffff000));
    v.access = (word & 4u) ? VD_RO : (word & 2u) ? VD_WO : VD_RW;
    v.cached = (word & 8u) != 0;
    *out = v;
    return true;
}
