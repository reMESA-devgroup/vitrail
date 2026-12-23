#!/bin/sh
# SPDX-License-Identifier: MIT
set -eu
here=$(CDPATH= cd -- "$(dirname -- "$0")" && pwd)
tmp=$(mktemp -d)
trap 'rm -rf "$tmp"' EXIT HUP INT TERM
"${CC:-cc}" -std=c11 -Wall -Wextra -Werror -I"$here" -I"$here/include" \
  "$here/draw_packet.c" "$here/resource.c" "$here/test_review_smoke.c" \
  -lm -o "$tmp/review-smoke"
"$tmp/review-smoke"
