/* SPDX-License-Identifier: MIT
 * Host-only arithmetic over documented Linux v5.10 SGX MMU fields.
 * No allocation, DMA mapping, page-table update or device access.
 */
#ifndef VITRAIL_DDK_NATIVE_FIELDS_H
#define VITRAIL_DDK_NATIVE_FIELDS_H
#include <stdbool.h>
#include <stdint.h>
struct vd_va_fields {
    uint32_t directory, table, offset;
};
struct vd_va_span {
    struct vd_va_fields first, last;
    uint64_t pages;
};
enum vd_access {
    VD_RW, VD_RO, VD_WO
};
struct vd_pte {
    uint64_t page_address;
    enum vd_access access;
    bool cached;
};
/* Output unchanged on failure. Span has a nonzero byte length. */
bool vd_va_split(uint64_t address, struct vd_va_fields *out);
bool vd_va_join(struct vd_va_fields fields, uint64_t *out);
bool vd_span_plan(uint64_t address, uint64_t bytes, struct vd_va_span *out);
/* Conservative 4 KiB x86 software model. The caller supplies a numerical
 * page address, not an authenticated device mapping. Valid entries only;
 * reject reserved/unknown bits and conflicting permissions.
 */
bool vd_pte_pack(struct vd_pte value, uint32_t *out);
bool vd_pte_unpack(uint32_t word, struct vd_pte *out);
#endif
