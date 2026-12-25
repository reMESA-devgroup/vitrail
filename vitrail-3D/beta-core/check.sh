#!/bin/sh
# SPDX-License-Identifier: MIT
set -eu
here=$(CDPATH= cd -- "$(dirname -- "$0")" && pwd)
tmp=$(mktemp -d)
trap 'rm -rf "$tmp"' EXIT HUP INT TERM
cd "$here"
build() {
  name=$1; shift
  "${CC:-cc}" -std=c11 -Wall -Wextra -Werror -I. -Iinclude "$@" -lm -o "$tmp/$name"
  "$tmp/$name"
}
build shader-storage vitrail_shader_storage.c tests/test_shader_storage.c -Wl,--wrap=malloc -Wl,--wrap=calloc -Wl,--wrap=free
build texture-contract -DREMESA_TEXTURE_TEST vitrail_texture.c tests/test_texture_contract.c
build cube-atlas tests/test_r95_cube_atlas.c
build render-pass vitrail_render_pass.c tests/test_render_pass.c
"${CC:-cc}" -std=c11 -Wall -Wextra -Werror -I. -Iinclude -fsyntax-only resource.c draw_packet.c
printf '%s\n' 'PASS portable resource and draw-contract compilation; no GPU'
