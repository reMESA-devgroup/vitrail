#!/bin/sh
# SPDX-License-Identifier: MIT
set -eu
here=$(CDPATH= cd -- "$(dirname -- "$0")" && pwd)
root=$(CDPATH= cd -- "$here/../.." && pwd)
helper="$root/vitrail_ddk/reference/helpers"
core="$root/vitrail-3D/beta-core"
tmp=$(mktemp -d)
trap 'rm -rf "$tmp"' EXIT HUP INT TERM
"${CC:-cc}" -std=c11 -O2 -Wall -Wextra -Werror     -I"$helper" -I"$core/regs" -I"$core/include"     "$here/native-field-lab.c" "$here/native-fields.c"     "$helper/vitrail_program_registers.c"     "$core/regs/vitrail_sgx535_event_fields.c" "$core/resource.c"     -o "$tmp/native-field-lab"
"$tmp/native-field-lab"
