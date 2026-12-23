#!/bin/sh
# SPDX-License-Identifier: MIT
set -eu
root=$(CDPATH= cd -- "$(dirname -- "$0")/.." && pwd)
v="$root/mesa/src/gallium/drivers/vitrail/transport"
tmp=$(mktemp -d)
trap 'rm -rf "$tmp"' EXIT HUP INT TERM
va=${VA_INCLUDE_DIR:-$(pkg-config --variable=includedir libva)}
"${CC:-cc}" -std=c11 -Wall -Wextra -Werror -I"$v" -I"$va" \
  "$root/tests/command_review_test.c" "$v/remesa_vaapi_msvdx_packet.c" \
  "$v/remesa_vaapi_msvdx_state.c" "$root/reference/remesa_vaapi_msvdx_vlc.c" \
  -o "$tmp/command-review-test"
"$tmp/command-review-test"
