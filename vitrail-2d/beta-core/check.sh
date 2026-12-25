#!/bin/sh
# SPDX-License-Identifier: MIT
set -eu
here=$(CDPATH= cd -- "$(dirname -- "$0")" && pwd)
tmp=$(mktemp -d)
trap 'rm -rf "$tmp"' EXIT HUP INT TERM
cd "$here"
for test in test_public_copy test_twod_fill; do
  "${CC:-cc}" -std=c11 -Wall -Wextra -Werror -I. vitrail_twod.c "tests/$test.c" -o "$tmp/$test"
  "$tmp/$test"
done
