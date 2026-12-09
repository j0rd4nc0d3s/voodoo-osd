# voodoo-osd - build with Open Watcom 2.0 (Linux/WSL, cross-compiling to Win32).
#   make CPU=6r all     i686 build (default)    make CPU=5r all   i586 build
#   make dist           copy the release files to dist/
#   make clean
# Requires: WATCOM set, $(WATCOM)/binl64 in PATH, awk. Warnings are errors.

CPU ?= 6r
VERSION ?= dev
# FILEVERSION from VERSION: 0.3.0 -> 0,3,0,0; 0.4.0-rc.1 -> 0,4,0,0; dev -> 0,0,0,0
VER_NUM := $(shell printf '%s' '$(VERSION)' | awk -F'[.+-]' '{ printf "%d,%d,%d,0", $$1+0, $$2+0, $$3+0 }')
ifeq ($(filter $(CPU),6r 5r),)
$(error CPU must be 6r (i686) or 5r (i586), got '$(CPU)')
endif
# goals that only use the host compiler need neither Open Watcom nor a valid VERSION
NEEDS_WATCOM := $(if $(MAKECMDGOALS),$(filter-out test check-ini,$(MAKECMDGOALS)),all)
ifneq ($(NEEDS_WATCOM),)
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
G2 := $(B)/g2
G3 := $(B)/g3
# -s no stack checks, -zl no default libs (no C runtime), -wx -we max warnings as errors
CFLAGS := -zq -bt=nt -$(CPU) -ox -s -zl -wx -we '-dVO_VERSION="$(VERSION)"' -i=include -i=$(WATCOM)/h -i=$(WATCOM)/h/nt
CFLAGS2 := $(CFLAGS) -i=third_party/glide2x/sst1
CFLAGS3 := $(CFLAGS) -dVO_GLIDE3 -i=third_party/glide3x/h5
COMMON := proxy log str path options lines layer output clock stats bench cpu texmem gamma image shot font scene render_glide render_lfb overlay card pci
OBJS2 := $(COMMON:%=$(G2)/%.obj) $(G2)/api2.obj $(G2)/exports_gen.obj $(G2)/stubs.obj
OBJS3 := $(COMMON:%=$(G3)/%.obj) $(G3)/api3.obj $(G3)/exports_gen.obj $(G3)/stubs.obj
HEADERS := include/vo.h include/vo_draw.h include/vo_core.h include/vo_card.h include/vo_out.h include/vo_clock.h include/vo_stats.h include/vo_bench.h include/vo_cpu.h include/vo_texmem.h include/vo_image.h include/vo_shot.h include/vo_opts.h include/vo_lines.h

.PHONY: all dist clean test check-ini FORCE tool

third_party/glide2x/sst1/glide.h third_party/glide3x/h5/glide.h:
	@echo "error: Glide headers missing; run tools/fetch-glide-headers.sh" >&2; exit 1
all: $(B)/glide2x.dll $(B)/glide3x.dll $(B)/voodoo-osd.exe

$(G2) $(G3):
	mkdir -p $@

# VERSION goes into every object and the version resources: rebuild when it changes
$(B)/version.stamp: FORCE | $(G2)
	@echo '$(VERSION)' | cmp -s - $@ || echo '$(VERSION)' > $@
FORCE:

$(G2)/%.obj: src/%.c $(HEADERS) $(B)/version.stamp third_party/glide2x/sst1/glide.h | $(G2)
	$(CC) $(CFLAGS2) -fo=$@ $<

$(G3)/%.obj: src/%.c $(HEADERS) $(B)/version.stamp third_party/glide3x/h5/glide.h | $(G3)
	$(CC) $(CFLAGS3) -fo=$@ $<

$(G2)/exports.stamp: src/exports.lst | $(G2)
	cp $< $(G2)/exports.lst && touch $@
$(G3)/exports.stamp: src/exports3.lst | $(G3)
	cp $< $(G3)/exports.lst && touch $@

%/exports_gen.c: %/exports.stamp tools/gen-exports.awk
	$(AWK) -v mode=names -f tools/gen-exports.awk $*/exports.lst > $@

%/stubs.asm: %/exports.stamp tools/gen-exports.awk
	$(AWK) -v mode=asm -f tools/gen-exports.awk $*/exports.lst > $@

$(G2)/exports_gen.obj: $(G2)/exports_gen.c include/vo.h
	$(CC) $(CFLAGS2) -fo=$@ $<
$(G3)/exports_gen.obj: $(G3)/exports_gen.c include/vo.h
	$(CC) $(CFLAGS3) -fo=$@ $<

# the version resource of each proxy (src/version.rc)
$(G2)/version.res: src/version.rc Makefile $(B)/version.stamp | $(G2)
	wrc -q -r -bt=nt -dVO_RC_GLIDE=2 -dVO_RC_NUM=$(VER_NUM) '-dVO_RC_STR="$(VERSION)"' -i=$(WATCOM)/h -i=$(WATCOM)/h/nt -fo=$@ $<
$(G3)/version.res: src/version.rc Makefile $(B)/version.stamp | $(G3)
	wrc -q -r -bt=nt -dVO_RC_GLIDE=3 -dVO_RC_NUM=$(VER_NUM) '-dVO_RC_STR="$(VERSION)"' -i=$(WATCOM)/h -i=$(WATCOM)/h/nt -fo=$@ $<

%/stubs.obj: %/stubs.asm
	$(AS) -zq -fo=$@ $<

# ---- voodoo-osd.exe, the configuration tool (app/): shares some of src/ with the proxies ----
GA := $(B)/app
APP_SHARED := options lines card scene font gamma path str output log pci
APP_OWN := main cfg bind page capture install_page about preview verinfo install known pe selftest selftest_inst guitest
OBJSA := $(APP_SHARED:%=$(GA)/%.obj) $(APP_OWN:%=$(GA)/%.obj)
CFLAGSA := $(CFLAGS) -i=app -i=third_party/glide2x/sst1
APP_HEADERS := app/app.h app/pe.h app/res/resource.h $(HEADERS)

$(GA):
	mkdir -p $@

$(GA)/%.obj: src/%.c $(HEADERS) $(B)/version.stamp third_party/glide2x/sst1/glide.h | $(GA)
	$(CC) $(CFLAGSA) -fo=$@ $<
$(GA)/%.obj: app/%.c $(APP_HEADERS) $(B)/version.stamp third_party/glide2x/sst1/glide.h | $(GA)
	$(CC) $(CFLAGSA) -fo=$@ $<

$(GA)/voodoo-osd.res: app/res/voodoo-osd.rc app/res/resource.h app/res/voodoo-osd.ico app/res/backdrop.bmp Makefile $(B)/version.stamp | $(GA)
	wrc -q -r -bt=nt -dVO_RC_NUM=$(VER_NUM) '-dVO_RC_STR="$(VERSION)"' -i=app/res -i=$(WATCOM)/h -i=$(WATCOM)/h/nt -fo=$@ $<

$(B)/voodoo-osd.exe: $(OBJSA) $(GA)/voodoo-osd.res Makefile
	{ echo "system nt_win"; \
	  echo "option quiet, nodefaultlibs, start='_start@0', offset=0x00400000, stack=0x100000"; \
	  echo "option resource=$(GA)/voodoo-osd.res"; \
	  echo "libpath $(WATCOM)/lib386/nt"; \
	  echo "libpath $(WATCOM)/lib386"; \
	  echo "library kernel32, user32, gdi32, comctl32, comdlg32, shell32, ole32, version, advapi32"; \
	  for o in $(OBJSA); do echo "file $$o"; done; \
	  echo "name $@"; } > $(GA)/voodoo-osd.lnk
	$(LD) @$(GA)/voodoo-osd.lnk

# NOTE: '@' starts a file reference in wlink directives, so decorated names are quoted.
# $(call link,<dll name>,<objects>,<export list>,<image base>,<resource file>)
define link
{ echo "system nt_dll"; \
  echo "option quiet, nodefaultlibs, start='_DllEntry@12', offset=$(4)"; \
  echo "option resource=$(5)"; \
  echo "libpath $(WATCOM)/lib386/nt"; \
  echo "libpath $(WATCOM)/lib386"; \
  echo "library kernel32, version, user32, advapi32"; \
  for o in $(2); do echo "file $$o"; done; \
  $(AWK) -v mode=lnk -f tools/gen-exports.awk $(3); \
  echo "name $(B)/$(1)"; } > $(B)/$(1).lnk
$(LD) @$(B)/$(1).lnk
endef

$(B)/glide2x.dll: $(OBJS2) $(G2)/version.res src/exports.lst Makefile
	$(call link,glide2x.dll,$(OBJS2),src/exports.lst,0x6F000000,$(G2)/version.res)

$(B)/glide3x.dll: $(OBJS3) $(G3)/version.res src/exports3.lst Makefile
	$(call link,glide3x.dll,$(OBJS3),src/exports3.lst,0x6E000000,$(G3)/version.res)

dist: all
	mkdir -p dist
	cp $(B)/glide2x.dll dist/glide2x.dll
	cp $(B)/glide3x.dll dist/glide3x.dll
	cp $(B)/voodoo-osd.exe dist/voodoo-osd.exe
	cp glideovl.ini dist/glideovl.ini

# Host-side unit tests of the overlay logic (fake Glide, no Windows needed).
test: third_party/glide2x/sst1/glide.h
	mkdir -p build/test
	$(HOSTCC) -std=gnu99 -Wall -Wextra -Werror -g -fsanitize=address,undefined -Itests/stubs -Iinclude -Ithird_party/glide2x/sst1 tests/overlay_test.c src/options.c src/lines.c src/path.c src/gamma.c src/texmem.c src/bench.c src/stats.c src/clock.c src/str.c src/font.c src/scene.c src/render_glide.c src/render_lfb.c src/card.c -o build/test/overlay_test
	build/test/overlay_test
	$(HOSTCC) -std=gnu99 -Wall -Wextra -Werror -g -fsanitize=address,undefined -Itests/stubs -Iinclude tests/card_test.c src/card.c src/str.c -o build/test/card_test
	build/test/card_test
	$(HOSTCC) -std=gnu99 -Wall -Wextra -Werror -g -fsanitize=address,undefined -Itests/stubs -Iinclude tests/output_test.c src/output.c src/options.c src/gamma.c src/path.c src/str.c -o build/test/output_test
	build/test/output_test
	$(HOSTCC) -std=gnu99 -Wall -Wextra -Werror -g -fsanitize=address,undefined -Itests/stubs -Iinclude tests/stats_test.c src/stats.c -o build/test/stats_test
	build/test/stats_test
	$(HOSTCC) -std=gnu99 -Wall -Wextra -Werror -g -fsanitize=address,undefined -Itests/stubs -Iinclude tests/bench_test.c src/bench.c src/options.c src/gamma.c src/path.c src/stats.c src/str.c -o build/test/bench_test
	build/test/bench_test
	$(HOSTCC) -std=gnu99 -Wall -Wextra -Werror -g -fsanitize=address,undefined -Itests/stubs -Iinclude tests/cpu_test.c src/cpu.c src/str.c -o build/test/cpu_test
	build/test/cpu_test
	$(HOSTCC) -std=gnu99 -Wall -Wextra -Werror -g -fsanitize=address,undefined -Itests/stubs -Iinclude -Ithird_party/glide2x/sst1 tests/texmem_test.c src/texmem.c -o build/test/texmem_test
	build/test/texmem_test
	$(HOSTCC) -std=gnu99 -Wall -Wextra -Werror -g -fsanitize=address,undefined -Itests/stubs -Iinclude tests/options_test.c src/options.c src/gamma.c src/path.c src/str.c -o build/test/options_test
	build/test/options_test
	$(HOSTCC) -std=gnu99 -Wall -Wextra -Werror -g -fsanitize=address,undefined tests/pe_test.c app/pe.c -o build/test/pe_test
	build/test/pe_test
	mkdir -p build/test/img
	$(HOSTCC) -std=gnu99 -Wall -Wextra -Werror -g -fsanitize=address,undefined -Itests/stubs -Iinclude tests/image_test.c src/image.c src/gamma.c -lm -o build/test/image_test
	build/test/image_test build/test/img
	python3 -I tests/image_check.py build/test/img
	$(HOSTCC) -std=gnu99 -Wall -Wextra -Werror -g -fsanitize=address,undefined -Itests/stubs -Iinclude -Ithird_party/glide2x/sst1 tests/shot_test.c src/shot.c src/options.c src/path.c src/gamma.c src/image.c src/str.c -o build/test/shot_test
	ASAN_OPTIONS=detect_leaks=0 build/test/shot_test
	$(MAKE) --no-print-directory check-ini

# glideovl.ini and the README against the option table (src/options.c).
check-ini:
	mkdir -p build/test
	$(HOSTCC) -std=gnu99 -Wall -Wextra -Werror -Itests/stubs -Iinclude tests/dump_options.c src/options.c src/gamma.c src/path.c src/str.c -o build/test/dump_options
	tools/check-ini.sh build/test/dump_options glideovl.ini README.md

clean:
	rm -rf build dist
