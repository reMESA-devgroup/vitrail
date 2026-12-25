#!/bin/sh
# SPDX-License-Identifier: MIT
set -eu
here=$(CDPATH= cd -- "$(dirname -- "$0")" && pwd)
root=$(CDPATH= cd -- "$here/../.." && pwd)
core="$root/vitrail-3D/beta-core"
tmp=$(mktemp -d)
trap 'rm -rf "$tmp"' EXIT HUP INT TERM
"${CC:-cc}" -std=c11 -Wall -Wextra -Werror -O2 -I"$core/include" \
    "$here/driver-lab.c" "$core/draw_packet.c" "$core/resource.c" -lm -o "$tmp/driver-lab"
"$tmp/driver-lab"
