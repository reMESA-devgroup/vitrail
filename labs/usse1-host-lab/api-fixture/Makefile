# SPDX-License-Identifier: MIT
CC ?= cc
PKG_CONFIG ?= pkg-config
CFLAGS ?= -O2 -g
WARN = -std=c11 -Wall -Wextra -Werror
EGL_GLES_CFLAGS = $(shell $(PKG_CONFIG) --cflags egl glesv2)
EGL_GLES_LIBS = $(shell $(PKG_CONFIG) --libs egl glesv2)
.PHONY: all
all: sgx-api-fixture
sgx-api-fixture: sgx-api-fixture.c
	$(CC) $(CPPFLAGS) $(CFLAGS) $(WARN) $(EGL_GLES_CFLAGS) $< $(LDFLAGS) $(EGL_GLES_LIBS) -o $@
