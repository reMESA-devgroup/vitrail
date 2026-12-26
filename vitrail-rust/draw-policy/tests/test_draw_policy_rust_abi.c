/* SPDX-License-Identifier: MIT */
#include "../vitrail_draw_policy.h"
#include <assert.h>
#include <stddef.h>
#include <stdio.h>

_Static_assert(sizeof(struct remesa_draw_intent) == 32, "C ABI size");
_Static_assert(offsetof(struct remesa_draw_intent, pending_batch) == 12, "C ABI flags");
_Static_assert(offsetof(struct remesa_draw_intent, legacy) == 28, "C ABI last flag");
_Static_assert(sizeof(struct remesa_draw_selection) == 12, "C ABI result");

struct remesa_draw_selection c_oracle(const struct remesa_draw_intent *);

static void compare(const struct remesa_draw_intent *i)
{
   struct remesa_draw_selection a = c_oracle(i), b = remesa_draw_select(i);
   assert(a.route == b.route && a.reason == b.reason && a.error == b.error);
}

int main(void)
{
   for (uint32_t m = 0; m < (1u << 17); m++) {
      const struct remesa_draw_intent base = {
#define BIT(b) ((m & (1u << (b))) != 0)
         .pending_batch = BIT(0), .pending_clear = BIT(1), .auxiliary = BIT(2),
         .explicit_capture = BIT(3), .explicit_static = BIT(4), .static_ready = BIT(5),
         .historical_prepare = BIT(6), .historical_execute = BIT(7), .ssa = BIT(8),
         .native_candidate = BIT(9), .native_only = BIT(10), .cpu_geometry = BIT(11),
         .native_executable = BIT(12), .direct_fs = BIT(13), .sampled = BIT(14),
         .hybrid = BIT(15), .legacy = BIT(16),
#undef BIT
      };
      struct remesa_draw_intent i = base;
      compare(&i);
      i.prior_error = EOWNERDEAD;
      compare(&i);
      i = base; i.fixed_error = ENODATA;
      compare(&i);
      i = base; i.static_error = EIO;
      compare(&i);
   }
   compare(NULL);
   for (uint32_t m = 0; m < 64; m++)
      for (uint32_t pa = 0; pa <= 8; pa++)
         for (uint32_t tex = 0; tex <= 2; tex++)
            for (uint32_t sa = 0; sa <= 6; sa++)
               assert(remesa_rs_packed4_ready(m, pa, tex, sa) ==
                      (m == 31 && pa == 4 && tex == 1 && sa == 3));
   struct remesa_draw_intent uv = {.native_only = true};
   assert(remesa_draw_select(&uv).route == REMESA_ROUTE_CAPTURE);
   uv.native_candidate = true;
   uv.native_executable = remesa_rs_packed4_ready(31 & ~REMESA_PACKED4_ATTACHMENTS, 4, 1, 3);
   assert(remesa_draw_select(&uv).route == REMESA_ROUTE_CAPTURE);
   uv.native_executable = remesa_rs_packed4_ready(31, 4, 1, 3);
   assert(remesa_draw_select(&uv).route == REMESA_ROUTE_NATIVE);
   uv.prior_error = EOWNERDEAD;
   assert(remesa_draw_select(&uv).error == EOWNERDEAD);
   puts("PASS: 524288 C/Rust route comparisons; packed4 eligibility 12096 cases");
   return 0;
}
