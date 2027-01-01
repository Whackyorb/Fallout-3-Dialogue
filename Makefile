# Build on Linux using the MinGW-w64 KERNEL32 and MSVCRT import libraries.
VERSION = 0.5.0
HEADERS = src/dialogue.h src/captions.h src/scaleform.h src/placement.h src/hud_bounds.h
WINE = WINEPREFIX="$(CURDIR)/build/wine" WINEDEBUG=-all WINEDLLOVERRIDES='mscoree,mshtml=' DISPLAY='' WAYLAND_DISPLAY='' wine64
HAXE ?= $(or $(firstword $(wildcard build/haxe_*/haxe)),haxe)
MINGW_LIB ?= /usr/x86_64-w64-mingw32/sys-root/mingw/lib
TARGET = --target=x86_64-w64-windows-gnu
WIN = $(TARGET) -std=c++17 -Wall -Wextra -Werror -Isrc -fms-extensions -ffreestanding -fno-exceptions -fno-rtti -fno-ident
SMALL = -Oz -flto=thin -ffunction-sections -fdata-sections -fno-unwind-tables -fno-asynchronous-unwind-tables
LINK = --no-insert-timestamp --nxcompat --dynamicbase --high-entropy-va
LIBS = -L$(MINGW_LIB) -lmsvcrt -lkernel32
LLVM_ROOT ?= $(CURDIR)/build/llvm/usr
ifneq ($(wildcard $(LLVM_ROOT)/bin/ld.lld),)
LLD ?= LD_LIBRARY_PATH="$(LLVM_ROOT)/lib64$${LD_LIBRARY_PATH:+:$$LD_LIBRARY_PATH}" "$(LLVM_ROOT)/bin/ld.lld"
endif
LLD ?= ld.lld

.PHONY: all release diagnostics test test-host test-menu audit
all: release
release: dist/F3dialog-$(VERSION).zip

build dist:
	mkdir -p $@

build/F3dialog.dll: src/plugin.cpp $(HEADERS) Makefile | build
	clang++ $(WIN) $(SMALL) -c $< -o build/plugin.o
	$(LLD) -m i386pep $(LINK) --dll -e DllMain -s --gc-sections -o $@ build/plugin.o $(LIBS)

diagnostics: build/diagnostics/F3dialog-$(VERSION)-diag.zip

build/diagnostics/F3dialog-$(VERSION)-diag.zip: build/diagnostics/F3dialog.dll tools/package.py
	python3 tools/package.py $@ --diagnostics

build/diagnostics/F3dialog.dll: src/plugin.cpp src/diagnostics.h $(HEADERS) Makefile | build
	mkdir -p $(@D)
	clang++ $(WIN) -funwind-tables -O2 -DF3_DIAGNOSTICS -c $< -o $(@D)/plugin.o
	ld -mi386pep $(LINK) --dll -e DllMain -s -o $@ $(@D)/plugin.o $(LIBS)

dist/F3dialog-$(VERSION).zip: build/F3dialog.dll tools/package.py | dist
	python3 tools/package.py $@

build/tests: tests/resolver.cpp src/dialogue.h | build
	$(CXX) -std=c++20 -Isrc -Wall -Wextra -Werror $< -o $@

build/scaleform-tests: tests/scaleform.cpp src/scaleform.h src/placement.h src/hud_bounds.h src/dialogue.h Makefile | build
	$(CXX) -DF3_DIAGNOSTICS -std=c++20 -Isrc -Wall -Wextra -Werror $< -o $@

build/placement-tests: tests/placement.cpp src/scaleform.h src/placement.h src/hud_bounds.h src/dialogue.h Makefile | build
	$(CXX) -std=c++20 -Isrc -Wall -Wextra -Werror $< -o $@

test: build/tests build/scaleform-tests build/placement-tests all diagnostics
	./build/tests
	./build/scaleform-tests
	./build/placement-tests
	python3 -m unittest discover -s tests

HOST_SECTIONS = --section-start=.fixture=0x140100000 --section-start=.gfxtest=0x141ad0000 \
                --section-start=.menubase=0x140a72000 --section-start=.dialog=0x141042000 \
                --section-start=.fixed=0x14167c000 --section-start=.models=0x143273000 --section-start=.audio=0x141086000
build/diagnostics/host.exe: HOST_FLAGS = -DF3_DIAGNOSTICS
build/host.exe build/diagnostics/host.exe: tests/host.cpp tests/host.s $(HEADERS) Makefile | build
	mkdir -p $(@D)
	clang++ $(WIN) $(HOST_FLAGS) -funwind-tables -O2 -c tests/host.cpp -o $(@D)/host.o
	clang $(TARGET) -c tests/host.s -o $(@D)/calls.o
	ld -mi386pep $(LINK) --image-base=0x140000000 $(HOST_SECTIONS) -e start -o $@ $(@D)/host.o $(@D)/calls.o $(LIBS)

test-host: build/host.exe build/F3dialog.dll
	cd build && $(WINE) host.exe

build/Layout.hx: build/scaleform-tests
	./build/scaleform-tests --fixture > $@

build/test.swf: tests/Fixture.hx build/Layout.hx Makefile | build
	$(HAXE) -cp tests -cp build -main Fixture -swf-version 11.2 -D swf-header=1280:720:30:000000 -D dontWaitStage -swf $@

test-menu: build/test.swf
	node tests/menu.cjs

audit:
	python3 tools/audit.py "$(DATA)"

.PHONY: test-diagnostics
test-diagnostics: diagnostics build/diagnostics/host.exe
	mkdir -p build/diagnostics/Data/F4SE/Plugins
	touch build/diagnostics/Data/F4SE/Plugins/F3dialog.debug
	cd build/diagnostics && : > F3dialog-faults.log && $(WINE) host.exe
	grep 'observer ready' build/diagnostics/F3dialog-faults.log
	grep 'code=00000000C0000005' build/diagnostics/F3dialog-faults.log
