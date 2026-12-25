/* SPDX-License-Identifier: MIT
 * Host model only: numeric register fields do not grant execution authority.
 */
#include <assert.h>
#include <inttypes.h>
#include <stdio.h>
#include "native-fields.h"
#include "vitrail_program_registers.h"
#include "vitrail_sgx535_event_fields.h"
#include "remesa/resource.h"

int main(void)
{
    struct vd_va_fields f = {0};
    uint64_t addr = 0;
    unsigned split_cases = 0, pte_cases = 0, rejected = 0;
    /* Exhaustively cross all 1024 directory indices with all 1024 table
     * indices; cycle the low byte offsets and add the actual end boundaries.
     * Independent expected values constructed with masks and shifts.
     */
    for (uint32_t d = 0; d < 1024; ++d)
        for (uint32_t t = 0; t < 1024; ++t) {
            uint32_t off = (d * 17 + t * 31) & 4095;
            uint32_t va = (d << 22) | (t << 12) | off;
            assert(vd_va_split(va, &f));
            assert(f.directory == d && f.table == t && f.offset == off);
            assert(vd_va_join(f, &addr) && addr == va);
            ++split_cases;
        }
    assert(vd_va_split(0xffffffff, &f) && f.directory == 1023 &&
           f.table == 1023 && f.offset == 4095);
    assert(!vd_va_split(UINT64_C(1) << 32, &f) && f.directory == 1023);
    assert(!vd_va_join((struct vd_va_fields){1024,0,0}, &addr));
    assert(!vd_va_join((struct vd_va_fields){0,1024,0}, &addr));
    assert(!vd_va_join((struct vd_va_fields){0,0,4096}, &addr));

    struct vd_va_span s;
    assert(vd_span_plan(0x3fffff, 2, &s));
    assert(s.pages == 2 && s.first.directory == 0 && s.last.directory == 1);
    assert(vd_span_plan(0, UINT64_C(1) << 32, &s) && s.pages == 1048576);
    assert(!vd_span_plan(0xffffffff, 2, &s) && s.pages == 1048576);
    assert(!vd_span_plan(0, 0, &s) && !vd_span_plan(1, UINT64_MAX, &s));

    for (uint64_t page = 0; page <= 0xfffff000; page += 4096)
        for (unsigned access = VD_RW; access <= VD_WO; ++access)
            for (unsigned cached = 0; cached < 2; ++cached) {
                struct vd_pte in = {page, (enum vd_access)access, cached};
                struct vd_pte dec = {0};
                uint32_t word = 0;
                const uint32_t expected = (uint32_t)page | 1u |
                    (access == VD_RO ? 4u : access == VD_WO ? 2u : 0u) |
                    (cached ? 8u : 0u);
                assert(vd_pte_pack(in, &word) && word == expected);
                assert(vd_pte_unpack(word, &dec) && dec.page_address == page &&
                       dec.access == in.access && dec.cached == in.cached);
                ++pte_cases;
            }
    /* All twelve low bits: reject every undefined low-field combination. */
    for (uint32_t low = 0; low < 4096; ++low) {
        const bool expected = (low & 1u) && !(low & 0xff0u) &&
                              (low & 6u) != 6u;
        struct vd_pte p = {0x3000, VD_RO, true};
        bool ok = vd_pte_unpack(0x12345000 | low, &p);
        assert(ok == expected);
        if (!ok) {
            assert(p.page_address == 0x3000 && p.access == VD_RO && p.cached);
            ++rejected;
        }
    }
    uint32_t word = 0xdeadbeefu;
    assert(!vd_pte_pack((struct vd_pte){1, VD_RW, false}, &word));
    assert(!vd_pte_pack((struct vd_pte){UINT64_C(1)<<32, VD_RW, false}, &word));
    assert(!vd_pte_pack((struct vd_pte){0, (enum vd_access)3, false}, &word));
    assert(word == 0xdeadbeefu);

    /* Already-published Linux-derived numerical register codec. */
    uint32_t use, pds;
    assert(!remesa_use_base_pack_address(0x10000, REMESA_USE_VERTEX, &use));
    assert(!remesa_pds_base_pack(0x00100000, &pds));
    assert(use == 0x200 && pds == 0x00100000);
    printf("synthetic USE base field=%08" PRIx32 ", PDS base field=%08" PRIx32 "\n", use,pds);

    /* Read-only snapshot and an unauthenticated synthetic receipt are
     * deliberately kept separate: no event-to-retire policy is here.
     */
    struct vitrail_sgx535_event_report report = vitrail_sgx535_decode_events(0,0,0,0);
    assert(!report.events && !report.requesters && !report.may_be_fault);
    struct remesa_resource r;
    assert(remesa_resource_init(&r, 1, 4096) == REMESA_OK);
    assert(remesa_resource_map(&r, 0x10000, 4096) == REMESA_OK);
    assert(remesa_resource_begin(&r, 2) == REMESA_OK);
    assert(remesa_resource_unmap(&r) == REMESA_BUSY);
    assert(remesa_resource_retire(&r, 1) == REMESA_INVALID);
    assert(remesa_resource_readable(&r, 0, 4) == REMESA_UNPUBLISHED);
    assert(remesa_resource_retire(&r, 2) == REMESA_OK);
    assert(remesa_resource_readable(&r, 0, 4) == REMESA_UNPUBLISHED);
    assert(remesa_resource_publish(&r, 2) == REMESA_OK);
    assert(remesa_resource_readable(&r, 0, 4) == REMESA_OK);
    assert(remesa_resource_unmap(&r) == REMESA_OK);
    printf("PASS %u VA round trips, %u PTE round trips, %u low-field refusals; "
           "span, launch fields and lifetime; host only; no GPU\n",
           split_cases, pte_cases, rejected);
}
