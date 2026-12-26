#!/bin/sh
# SPDX-License-Identifier: MIT
set -eu
cd "$(dirname "$0")"
RUSTC=${RUSTC:-rustc}
CC=${CC:-cc}
tmp=$(mktemp -d)
trap 'rm -rf "$tmp"' EXIT HUP INT TERM
compile() {
    "$RUSTC" --edition=2021 --crate-type=lib --emit=obj -C panic=abort -C opt-level=2 -C overflow-checks=no -C force-unwind-tables=no -C relocation-model=static "$1" -o "$2"
}
compile draw-policy/vitrail_draw_policy.rs "$tmp/draw.o"
"$CC" -std=c11 -O2 -Wall -Wextra -Werror -no-pie draw-policy/oracle.c draw-policy/tests/test_draw_policy_rust_abi.c "$tmp/draw.o" -o "$tmp/draw-test"
"$tmp/draw-test"
compile sap/remesa_sap_policy.rs "$tmp/sap.o"
test -z "$(nm -u "$tmp/sap.o")"
"$CC" -std=c11 -O2 -Wall -Wextra -Werror -no-pie -Isap sap/test-sap.c "$tmp/sap.o" -o "$tmp/sap-test"
"$tmp/sap-test"
