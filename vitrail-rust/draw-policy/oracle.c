/* SPDX-License-Identifier: MIT */
#define remesa_draw_select oracle_local_select
#include "base/vitrail_draw_policy.h"
struct remesa_draw_selection c_oracle(const struct remesa_draw_intent *in)
{
   return oracle_local_select(in);
}
