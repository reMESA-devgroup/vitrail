/* SPDX-License-Identifier: MIT */
#ifndef REMESA_DRAW_POLICY_H
#define REMESA_DRAW_POLICY_H
#include <stdbool.h>
#include <errno.h>
#include <stdint.h>
#include <string.h>
/* Pure policy: Gallium state has already been inspected by the frontend.
 * A route selects an existing executor; it never establishes GPU admission.
 * Capture is a diagnostic, not an executor. No environment reads, resource
 * ownership changes, allocations, or calls into a backend are permitted here. */
enum remesa_draw_route {
   REMESA_ROUTE_REJECT,
   REMESA_ROUTE_LEGACY,
   REMESA_ROUTE_CAPTURE,
   REMESA_ROUTE_SAMPLED,
   REMESA_ROUTE_HYBRID,
   REMESA_ROUTE_SSA,
   REMESA_ROUTE_HISTORICAL_PREPARE,
   REMESA_ROUTE_HISTORICAL_EXECUTE,
   REMESA_ROUTE_NATIVE
};
static inline const char *
remesa_draw_route_name(enum remesa_draw_route route)
{
   switch (route) {
   case REMESA_ROUTE_REJECT:
      return "reject";
   case REMESA_ROUTE_LEGACY:
      return "legacy";
   case REMESA_ROUTE_CAPTURE:
      return "capture";
   case REMESA_ROUTE_SAMPLED:
      return "sampled";
   case REMESA_ROUTE_HYBRID:
      return "hybrid";
   case REMESA_ROUTE_SSA:
      return "ssa";
   case REMESA_ROUTE_HISTORICAL_PREPARE:
      return "historical_prepare";
   case REMESA_ROUTE_HISTORICAL_EXECUTE:
      return "historical_execute";
   case REMESA_ROUTE_NATIVE:
      return "native";
   }
   return "unknown";
}
enum remesa_draw_reason {
   REMESA_DRAW_OK,
   REMESA_DRAW_PRIOR_FAILURE,
   REMESA_DRAW_PENDING_BATCH,
   REMESA_DRAW_PENDING_CLEAR,
   REMESA_DRAW_FIXED_STATE,
   REMESA_DRAW_UNSUPPORTED_PAIR,
   REMESA_DRAW_EXPLICIT_PROFILE,
   REMESA_DRAW_NATIVE_TRANSPORT_MISSING
};
struct remesa_draw_intent {
   int prior_error, fixed_error, static_error;
   bool pending_batch, pending_clear, auxiliary;
   bool explicit_capture, explicit_static, static_ready;
   bool historical_prepare, historical_execute, ssa;
   bool native_candidate, native_only, cpu_geometry, native_executable,
      direct_fs;
   bool sampled, hybrid, legacy;
};
/* The compositor clips its own damage; culling is outside that contract */
static inline bool
remesa_draw_hybrid_scissor(bool hybrid, unsigned cull, bool scissor_valid)
{
   return hybrid && !cull && scissor_valid;
}

/* Keep the existing direct-FS clipper and the separate compositor clipper
 * Do not enable any route that was absent before scissor validation */
static inline void
remesa_draw_restrict_scissor(struct remesa_draw_intent *in, unsigned cull,
                             bool scissor_valid)
{
   in->sampled = in->sampled && in->direct_fs;
   in->static_ready = in->ssa = in->legacy = false;
   in->hybrid = remesa_draw_hybrid_scissor(in->hybrid, cull, scissor_valid);
}

/* Strict qualification only narrows an already selected route. The caller
 * still runs the existing physical admission and resource checks. A sampled
 * draw must use hardware VS inputs and a normal hardware texture stage. */
static inline bool
remesa_draw_requires_no_fallback(enum remesa_draw_route route, bool full_native,
                                 bool static_tex0, bool software_vertex,
                                 bool auxiliary, bool direct_fs)
{
   if (software_vertex || auxiliary || direct_fs)
      return false;
   if (route == REMESA_ROUTE_NATIVE)
      return full_native;
   return route == REMESA_ROUTE_SAMPLED && static_tex0;
}

/* Private compositor scratch emits a checked triangle list
 * An explicit setting still takes precedence over the private default */
static inline bool
remesa_draw_dynamic_enabled(bool hre, bool private_carrier, const char *opt)
{
   return hre && (opt ? !strcmp(opt, "1") : private_carrier);
}

struct remesa_draw_selection {
   enum remesa_draw_route route;
   enum remesa_draw_reason reason;
   int error;
};
/* A prepared capture can still carry unresolved scene prerequisites. Route
 * selection cannot turn those into hardware state: only a zero mask may
 * cross the route-3 issue boundary. */
static inline int
remesa_draw_capture_incomplete_error(uint32_t incomplete)
{
   return incomplete ? EOPNOTSUPP : 0;
}
static inline struct remesa_draw_selection
remesa_draw_reject(int error, enum remesa_draw_reason reason)
{
   return (struct remesa_draw_selection){REMESA_ROUTE_REJECT, reason, error};
}
/* First native release slice: one non-indexed, non-instanced triangle.
 * Topology values belong to Gallium; the caller checks TRIANGLES. */
static inline bool
remesa_fire_normal_shape(bool triangles, unsigned calls, unsigned vertices,
                         unsigned instances, bool indexed, bool indirect,
                         bool restarted, bool start_instance, bool draw_id)
{
   return triangles && calls == 1 && vertices == 3 && instances == 1 &&
          !indexed && !indirect && !restarted && !start_instance && !draw_id;
}
static inline struct remesa_draw_selection
remesa_draw_select(const struct remesa_draw_intent *in)
{
   struct remesa_draw_selection out = {REMESA_ROUTE_REJECT, REMESA_DRAW_OK, 0};
   if (!in)
      return remesa_draw_reject(EINVAL, REMESA_DRAW_UNSUPPORTED_PAIR);
   if (in->prior_error)
      return remesa_draw_reject(in->prior_error, REMESA_DRAW_PRIOR_FAILURE);
   /* The queued atlas belongs to the sampled executor. Incompatible state
  * cannot consume it, clear its owner, or start a second scene. */
   if (in->pending_batch && (!in->sampled || !in->auxiliary ||
                             in->explicit_capture || in->explicit_static ||
                             in->historical_prepare || in->historical_execute))
      return remesa_draw_reject(EBUSY, REMESA_DRAW_PENDING_BATCH);
   if (in->historical_execute || in->historical_prepare) {
      out.route = in->historical_execute ? REMESA_ROUTE_HISTORICAL_EXECUTE
                                         : REMESA_ROUTE_HISTORICAL_PREPARE;
   } else if (in->explicit_capture) {
      out.route = REMESA_ROUTE_CAPTURE;
   } else if (in->explicit_static) {
      if (!in->static_ready)
         return remesa_draw_reject(
            in->static_error ? in->static_error : EOPNOTSUPP,
            REMESA_DRAW_EXPLICIT_PROFILE);
      out.route = REMESA_ROUTE_SAMPLED;
   } else if (in->pending_batch) {
      out.route = REMESA_ROUTE_SAMPLED;
   } else if (in->ssa) {
      out.route = REMESA_ROUTE_SSA;
   } else if (in->hybrid && !in->pending_clear) {
      out.route = REMESA_ROUTE_HYBRID;
   } else if (in->sampled || in->static_ready) {
      out.route = REMESA_ROUTE_SAMPLED;
   } else if (in->legacy && !in->native_only && !in->cpu_geometry &&
              !in->auxiliary) {
      out.route = REMESA_ROUTE_LEGACY;
   } else if (in->native_candidate && in->native_executable) {
      out.route = REMESA_ROUTE_NATIVE;
   } else if (in->native_candidate || in->native_only) {
      out.route = REMESA_ROUTE_CAPTURE;
   } else
      return remesa_draw_reject(in->static_error &&
                                      in->static_error != ENOTSUP &&
                                      in->static_error != ENODATA
                                   ? in->static_error
                                   : EOPNOTSUPP,
                                REMESA_DRAW_UNSUPPORTED_PAIR);
   /* Only existing scene executors with a depth-prefix contract may consume
  * a pending clear. Capture may inspect it but must not consume it. */
   if (in->pending_clear && out.route != REMESA_ROUTE_SAMPLED &&
       out.route != REMESA_ROUTE_SSA && out.route != REMESA_ROUTE_CAPTURE &&
       out.route != REMESA_ROUTE_NATIVE)
      return remesa_draw_reject(EBUSY, REMESA_DRAW_PENDING_CLEAR);
   if (out.route == REMESA_ROUTE_CAPTURE) {
      out.reason = REMESA_DRAW_NATIVE_TRANSPORT_MISSING;
      return out;
   }
   if (in->fixed_error)
      return remesa_draw_reject(in->fixed_error, REMESA_DRAW_FIXED_STATE);
   return out;
}
#endif
