# SPDX-License-Identifier: GPL-2.0-only
# Include from the FIRE436 RGB lab module's Kbuild (not the stock kernel).
remesa_gma500gfx-y += remesa_sap_policy.o
targets += remesa_sap_policy.o

ifeq ($(CONFIG_X86_32),y)
SAP_RUSTC ?= rustc
SAP_RUST_SYSROOT ?= $(shell $(SAP_RUSTC) --print sysroot)
quiet_cmd_sap_rust = RUSTC   $@
      cmd_sap_rust = $(SAP_RUSTC) --sysroot $(SAP_RUST_SYSROOT) --target i686-unknown-linux-gnu --edition=2021 --crate-type=lib --emit=obj -C target-cpu=i486 -C target-feature=-mmx,-sse,-sse2,-avx -C panic=abort -C opt-level=2 -C overflow-checks=no -C relocation-model=static -C code-model=kernel -C force-unwind-tables=no -C no-redzone=yes $< -o $@

$(obj)/remesa_sap_policy.o: $(src)/remesa_sap_policy.rs FORCE
	$(call if_changed,sap_rust)
else
$(obj)/remesa_sap_policy.o:
	@echo "FIRE436 Rust SAP: this build requires CONFIG_X86_32=y" >&2; false
endif
