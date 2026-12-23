#!/bin/sh
# SPDX-License-Identifier: MIT
set -eu
root=$(CDPATH= cd -- "$(dirname -- "$0")/.." && pwd)
v="$root/mesa/src/gallium/drivers/vitrail"
inc="$root/mesa/src/gallium/include"
tmp=$(mktemp -d)
trap 'rm -rf "$tmp"' EXIT HUP INT TERM
# Some distributions install the exported DRM headers under libdrm/ rather
# than drm/. Keep the original experimental UAPI header unchanged.
drm=${DRM_INCLUDE_DIR:-$(pkg-config --variable=includedir libdrm)/libdrm}
if [ ! -f "$drm/drm.h" ]; then drm=/usr/include/drm; fi
ln -s "$drm" "$tmp/drm"
# VA_INCLUDE_DIR optionally points at a directory containing va/va.h.
va=${VA_INCLUDE_DIR:-$(pkg-config --variable=includedir libva)}
"${CC:-cc}" -std=c11 -Wall -Wextra -Werror -I"$tmp" -I"$drm" -I"$va" \
  -I"$v" -I"$v/transport" -I"$inc" "$root/tests/review_test.c" \
  "$v/vitrail_msvdx.c" "$v/vitrail_msvdx_fence.c" \
  "$v/transport/remesa_vaapi_contract.c" "$v/transport/remesa_vaapi_h264.c" \
  "$v/transport/remesa_vaapi_h264_frame.c" "$v/transport/remesa_vaapi_nv12_copy.c" \
  -o "$tmp/review-test"
"$tmp/review-test"
