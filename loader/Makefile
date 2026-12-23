XBE_TITLE = Star\ Wars\ The\ Phantom\ Menace
GEN_XISO = $(XBE_TITLE).iso
CFLAGS += -O2
SRCS = $(CURDIR)/main.c $(CURDIR)/peload.c $(CURDIR)/hle.c $(CURDIR)/gfx_port.c $(CURDIR)/gfx_render.c $(CURDIR)/a3d_mix.c $(CURDIR)/tpm_wave.c $(CURDIR)/tpm_dsound.c $(CURDIR)/gfx_nv2a.c $(CURDIR)/cheats.c $(CURDIR)/fastmem.c
SHADER_OBJS = ps.inl vs.inl
NXDK_DIR ?= $(CURDIR)/../nxdk
NXDK_SDL = y
include $(NXDK_DIR)/Makefile
