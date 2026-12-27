# SPDX-License-Identifier: MIT
CC ?= cc
CFLAGS ?= -std=c11 -O2 -Wall -Wextra -Werror
.PHONY: check
check: test-research-target test-host-pack
	./test-research-target
	./test-host-pack
test-research-target: vitrail_research_target.c vitrail_offline_symbolic.c vitrail_shader_ir.c vitrail_usse.c vitrail_pds.c host_color.c tests/test_research_target.c
	$(CC) $(CFLAGS) $^ -o $@
test-host-pack: vitrail_texture_state.c tests/test_public_bgra_mip_pack.c
	$(CC) $(CFLAGS) $^ -o $@
