// SPDX-License-Identifier: MIT
#![no_std]

const EINVAL: i32 = 22;
const EBUSY: i32 = 16;
const ENOTSUP: i32 = 95;

#[repr(C)]
#[derive(Clone, Copy)]
pub struct DrawIntent {
    prior_error: i32, fixed_error: i32, static_error: i32,
    pending_batch: bool, pending_clear: bool, auxiliary: bool,
    explicit_capture: bool, explicit_static: bool, static_ready: bool,
    historical_prepare: bool, historical_execute: bool, ssa: bool,
    native_candidate: bool, native_only: bool, cpu_geometry: bool, native_executable: bool,
    direct_fs: bool, sampled: bool, hybrid: bool, legacy: bool,
}
#[repr(u32)]
#[derive(Clone, Copy)]
enum Route { Reject, Legacy, Capture, Sampled, Hybrid, Ssa, HistoricalPrepare, HistoricalExecute, Native }
#[repr(u32)]
#[derive(Clone, Copy)]
enum Reason { Ok, PriorFailure, PendingBatch, PendingClear, FixedState, UnsupportedPair, ExplicitProfile, NativeTransportMissing }
#[repr(C)]
pub struct Selection { route: u32, reason: u32, error: i32 }

fn selection(route: Route, reason: Reason, error: i32) -> Selection {
    Selection { route: route as u32, reason: reason as u32, error }
}
fn reject(error: i32, reason: Reason) -> Selection { selection(Route::Reject, reason, error) }
fn select(in_: DrawIntent) -> Selection {
    use Reason::*;
    use Route::*;
    if in_.prior_error != 0 { return reject(in_.prior_error, PriorFailure); }
    if in_.pending_batch && (!in_.sampled || !in_.auxiliary || in_.explicit_capture ||
                            in_.explicit_static || in_.historical_prepare || in_.historical_execute) {
        return reject(EBUSY, PendingBatch);
    }
    let route = if in_.historical_execute { HistoricalExecute }
        else if in_.historical_prepare { HistoricalPrepare }
        else if in_.explicit_capture { Capture }
        else if in_.explicit_static {
            if !in_.static_ready {
                return reject(if in_.static_error != 0 { in_.static_error } else { ENOTSUP }, ExplicitProfile);
            }
            Sampled
        }
        else if in_.pending_batch { Sampled }
        else if in_.ssa { Ssa }
        else if in_.hybrid && !in_.pending_clear { Hybrid }
        else if in_.sampled || in_.static_ready { Sampled }
        else if in_.legacy && !in_.native_only && !in_.cpu_geometry && !in_.auxiliary { Legacy }
        else if in_.native_candidate && in_.native_executable { Native }
        else if in_.native_candidate || in_.native_only { Capture }
        else {
            const ENODATA: i32 = 61;
            return reject(match in_.static_error { 0 | ENOTSUP | ENODATA => ENOTSUP, e => e }, UnsupportedPair);
        };
    if in_.pending_clear && !matches!(route, Sampled | Ssa | Capture | Native) {
        return reject(EBUSY, PendingClear);
    }
    if matches!(route, Capture) { return selection(route, NativeTransportMissing, 0); }
    if in_.fixed_error != 0 { return reject(in_.fixed_error, FixedState); }
    selection(route, Ok, 0)
}
#[no_mangle]
pub unsafe extern "C" fn remesa_draw_select(in_: *const DrawIntent) -> Selection {
    // All callers pass a C struct initialized with valid C _Bool values.
    if in_.is_null() || (in_ as usize) % core::mem::align_of::<DrawIntent>() != 0 {
        return reject(EINVAL, Reason::UnsupportedPair);
    }
    select(unsafe { in_.read() })
}

// Each bit is an already-validated Gallium fact. No ioctl, memory owner
// mutation, or hardware action is reachable from this function.
#[no_mangle]
pub extern "C" fn remesa_rs_packed4_ready(required: u32, pa: u32, textures: u32,
                                           sampler_sa: u32) -> bool {
    const VALID: u32 = 0x1f;
    required == VALID && pa == 4 && textures == 1 && sampler_sa == 3
}
