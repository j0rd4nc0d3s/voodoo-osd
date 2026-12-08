# voodoo-osd - build with Open Watcom 2.0 (Linux/WSL, cross-compiling to Win32).
#   make CPU=6r all     i686 build (default)    make CPU=5r all   i586 build
#   make dist           copy the release files to dist/
#   make clean
# Requires: WATCOM set, $(WATCOM)/binl64 in PATH, awk. Warnings are errors.

CPU ?= 6r
VERSION ?= dev
ifeq ($(filter $(CPU),6r 5r),)
$(error CPU must be 6r (i686) or 5r (i586), got '$(CPU)')
endif
ifneq ($(MAKECMDGOALS),test)
ifneq ($(shell printf '%s' '$(VERSION)' | tr -d 'A-Za-z0-9.+-'),)
$(error VERSION may only contain letters, digits and . + -)
endif
ifndef WATCOM
$(error WATCOM is not set; see CONTRIBUTING.md)
endif
endif

CC := wcc386
AS := wasm
LD := wlink
AWK := awk
HOSTCC ?= cc

B := build/$(CPU)
# -s no stack checks, -zl no default libs (no C runtime), -wx -we max warnings as errors
CFLAGS := -zq -bt=nt -$(CPU) -ox -s -zl -wx -we '-dVO_VERSION="$(VERSION)"' -i=include -i=third_party/glide2x/sst1 -i=$(WATCOM)/h -i=$(WATCOM)/h/nt
SRCS := proxy log str path font scene render_glide render_lfb overlay card api2 pci
OBJS := $(SRCS:%=$(B)/%.obj) $(B)/exports_gen.obj $(B)/stubs.obj

.PHONY: all dist clean test

third_party/glide2x/sst1/glide.h:
	@echo "error: Glide headers missing; run tools/fetch-glide-headers.sh" >&2; exit 1
all: $(B)/glide2x.dll

$(B):
	mkdir -p $(B)

$(B)/%.obj: src/%.c include/vo.h include/vo_draw.h include/vo_core.h include/vo_card.h third_party/glide2x/sst1/glide.h | $(B)
	$(CC) $(CFLAGS) -fo=$@ $<

$(B)/exports_gen.c: src/exports.lst tools/gen-exports.awk | $(B)
	$(AWK) -v mode=names -f tools/gen-exports.awk $< > $@

$(B)/exports_gen.obj: $(B)/exports_gen.c include/vo.h
	$(CC) $(CFLAGS) -fo=$@ $<

$(B)/stubs.asm: src/exports.lst tools/gen-exports.awk | $(B)
	$(AWK) -v mode=asm -f tools/gen-exports.awk $< > $@

$(B)/stubs.obj: $(B)/stubs.asm
	$(AS) -zq -fo=$@ $<

# NOTE: '@' starts a file reference in wlink directives, so decorated names are quoted.
$(B)/glide2x.lnk: src/exports.lst tools/gen-exports.awk Makefile | $(B)
	{ echo "system nt_dll"; \
	  echo "option quiet, nodefaultlibs, start='_DllEntry@12', offset=0x6F000000"; \
	  echo "libpath $(WATCOM)/lib386/nt"; \
	  echo "libpath $(WATCOM)/lib386"; \
	  echo "library kernel32, version, user32, advapi32"; \
	  for o in $(OBJS); do echo "file $$o"; done; \
	  $(AWK) -v mode=lnk -f tools/gen-exports.awk src/exports.lst; \
	  echo "name $(B)/glide2x.dll"; } > $@

$(B)/glide2x.dll: $(OBJS) $(B)/glide2x.lnk
	$(LD) @$(B)/glide2x.lnk

dist: all
	mkdir -p dist
	cp $(B)/glide2x.dll dist/glide2x.dll
	cp glideovl.ini dist/glideovl.ini

# Host-side unit tests of the overlay logic (fake Glide, no Windows needed).
test: third_party/glide2x/sst1/glide.h
	mkdir -p build/test
	$(HOSTCC) -std=gnu99 -Wall -Wextra -Werror -g -fsanitize=address,undefined -Itests/stubs -Iinclude -Ithird_party/glide2x/sst1 tests/overlay_test.c src/str.c src/font.c src/scene.c src/render_glide.c src/render_lfb.c src/card.c -o build/test/overlay_test
	build/test/overlay_test
	$(HOSTCC) -std=gnu99 -Wall -Wextra -Werror -g -fsanitize=address,undefined -Itests/stubs -Iinclude tests/card_test.c src/card.c src/str.c -o build/test/card_test
	build/test/card_test

clean:
	rm -rf build dist
