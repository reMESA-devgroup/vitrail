/* SPDX-License-Identifier: GPL-2.0-only */
#include <assert.h>
#include <errno.h>
#include <stdint.h>
#include <stdio.h>
#include "include/remesa/sap_reloc.h"

#if defined(__i386__)
#define SAP_ABI __attribute__((regparm(0)))
#else
#define SAP_ABI
#endif

extern int SAP_ABI remesa_sap_rust_reloc(
    uint64_t, uint64_t, unsigned, unsigned, uint64_t, uint64_t, unsigned);
extern int SAP_ABI remesa_sap_rust_backing(
    unsigned, unsigned, unsigned, unsigned, unsigned, unsigned, uint64_t, uint64_t, unsigned);
extern unsigned SAP_ABI remesa_sap_rust_dup(const unsigned long *, unsigned);
static unsigned checks;
#define CHECK(x) do { assert(x); ++checks; } while (0)
static unsigned long pfns[32768];

static void reloc_cases(void)
{
    static const uint64_t edges[] = {
        0, 1, 4095, 4096, 4097, 8192, 16384,
        0xffffefff, 0xfffff000, 0xffffffff, 0x100000000ULL,
        0x100000001ULL, UINT64_MAX - 1, UINT64_MAX
    };
    static const unsigned aligns[] = {0, 1, 2, 3, 4, 4096, 8192, 0x80000000, UINT32_MAX};
    unsigned i, j, k, l, m, a;
    for (i=0; i<sizeof(edges)/sizeof(*edges); i++)
    for (j=0; j<sizeof(edges)/sizeof(*edges); j++)
    for (k=0; k<sizeof(edges)/sizeof(*edges); k++)
    for (l=0; l<sizeof(edges)/sizeof(*edges); l++)
    for (m=0; m<sizeof(aligns)/sizeof(*aligns); m++)
    for (a=0; a<4; a++) {
        int old = remesa_sap_reloc(edges[i], edges[j], a, 1, edges[k], edges[l], aligns[m]);
        CHECK(remesa_sap_rust_reloc(edges[i], edges[j], a, 1, edges[k], edges[l], aligns[m]) == -old);
    }
}

static void backing_cases(void)
{
    static const unsigned counts[] = {0, 1, 2, 32767, 32768, 32769, UINT32_MAX};
    static const uint64_t vas[] = {0, 4095, 4096, 4097, 0xfffff000, 0x100000000ULL, UINT64_MAX};
    unsigned shared, holds, mapped, pages, i, j, k, l;
    for (shared=0; shared<128; shared++)
    for (holds=0; holds<3; holds++)
    for (mapped=0; mapped<2; mapped++)
    for (pages=0; pages<2; pages++)
    for (i=0; i<sizeof(counts)/sizeof(*counts); i++)
    for (j=0; j<sizeof(counts)/sizeof(*counts); j++)
    for (k=0; k<sizeof(vas)/sizeof(*vas); k++)
    for (l=0; l<sizeof(vas)/sizeof(*vas); l++) {
        unsigned n=counts[i], used=counts[j];
        int old=0;
        if (shared || holds!=1 || mapped) old=-EACCES;
        else if (!pages || !n || used>32768 || n>32768-used ||
                 remesa_sap_reloc(vas[k], vas[l], 1, 1, vas[k], vas[l], 4096)) old=-ERANGE;
        CHECK(remesa_sap_rust_backing(shared,holds,mapped,pages,n,used,vas[k],vas[l],4096) == old);
    }
}

static void pfn_cases(void)
{
    unsigned i;
    CHECK(remesa_sap_rust_dup(NULL,1)==UINT32_MAX);
    CHECK(remesa_sap_rust_dup(pfns,0)==UINT32_MAX);
    CHECK(remesa_sap_rust_dup(pfns,32769)==UINT32_MAX);
    for(i=0;i<32768;i++) pfns[i]=4*i+100;
    CHECK(remesa_sap_rust_dup(pfns,1)==0);
    CHECK(remesa_sap_rust_dup(pfns,32768)==0);
    for(i=1;i<32768;i++) {
        unsigned long save=pfns[i];
        pfns[i]=pfns[i-1];
        CHECK(remesa_sap_rust_dup(pfns,32768)==i);
        pfns[i]=save;
    }
    pfns[10]=0;
    CHECK(remesa_sap_rust_dup(pfns,32768)==UINT32_MAX);
}

int main(void)
{
    reloc_cases();
    backing_cases();
    pfn_cases();
    printf("SAP parity: PASS (%u assertions, %zu-bit unsigned long)\n", checks, sizeof(unsigned long)*8);
    return 0;
}
