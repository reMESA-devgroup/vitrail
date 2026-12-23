#!/bin/sh
# SPDX-License-Identifier: MIT
set -eu
here=$(CDPATH= cd -- "$(dirname -- "$0")" && pwd)
tmp=$(mktemp -d)
trap 'rm -rf "$tmp"' EXIT HUP INT TERM
"${CC:-cc}" -std=c11 -Wall -Wextra -Werror -I"$here" \
  "$here/vitrail_program_registers.c" "$here/test_program_registers.c" \
  -o "$tmp/check-register-fields"
"$tmp/check-register-fields"
