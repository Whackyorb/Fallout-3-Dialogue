# Build on Linux using the MinGW-w64 KERNEL32 and MSVCRT import libraries.
HAXE ?= $(or $(firstword $(wildcard build/haxe_*/haxe)),haxe)
MINGW_LIB ?= /usr/x86_64-w64-mingw32/sys-root/mingw/lib
TARGET = --target=x86_64-w64-windows-gnu
WIN = $(TARGET) -std=c++17 -Wall -Wextra -Werror -Isrc -fms-extensions -ffreestanding -fno-exceptions -fno-rtti -funwind-tables
LINK = -mi386pep --no-insert-timestamp --nxcompat --dynamicbase --high-entropy-va
LIBS = -L$(MINGW_LIB) -lmsvcrt -lkernel32

.PHONY: all release diagnostics test test-host test-menu audit
all: release
release: dist/F3dialog-0.2.0.zip

build dist:
	mkdir -p $@

build/F3dialog.dll: src/plugin.cpp src/dialogue.h src/scaleform.h Makefile | build
	clang++ $(WIN) -Oz -c $< -o build/plugin.o
	ld $(LINK) --dll -e DllMain -s -o $@ build/plugin.o $(LIBS)

diagnostics: build/diagnostics/F3dialog.dll

build/diagnostics/F3dialog.dll: src/plugin.cpp src/dialogue.h src/scaleform.h Makefile | build
	mkdir -p $(@D)
	clang++ $(WIN) -O2 -DF3_DIAGNOSTICS -c $< -o $(@D)/plugin.o
	ld $(LINK) --dll -e DllMain -s -o $@ $(@D)/plugin.o $(LIBS)

dist/F3dialog-0.2.0.zip: build/F3dialog.dll tools/package.py | dist
	python3 tools/package.py $@

build/tests: tests/resolver.cpp src/dialogue.h | build
	$(CXX) -std=c++20 -Isrc -Wall -Wextra -Werror $< -o $@

build/scaleform-tests: tests/scaleform.cpp src/scaleform.h | build
	$(CXX) -std=c++20 -Isrc -Wall -Wextra -Werror $< -o $@

test: build/tests build/scaleform-tests all
	./build/tests
	./build/scaleform-tests
	python3 -m unittest discover -s tests

build/host.exe: tests/host.cpp tests/host.s src/dialogue.h src/scaleform.h Makefile | build
	clang++ $(WIN) -O2 -c tests/host.cpp -o build/host.o
	clang $(TARGET) -c tests/host.s -o build/calls.o
	ld $(LINK) --image-base=0x140000000 --section-start=.fixture=0x140100000 --section-start=.gfxtest=0x141ad0000 -e start -o $@ build/host.o build/calls.o $(LIBS)

test-host: build/host.exe build/F3dialog.dll
	cd build && WINEPREFIX="$(CURDIR)/build/wine" WINEDEBUG=-all WINEDLLOVERRIDES='mscoree,mshtml=' DISPLAY='' WAYLAND_DISPLAY='' wine64 host.exe

build/Layout.hx: build/scaleform-tests
	./build/scaleform-tests --fixture > $@

build/test.swf: tests/Fixture.hx build/Layout.hx Makefile | build
	$(HAXE) -cp tests -cp build -main Fixture -swf-version 11.2 -D swf-header=1280:720:30:000000 -D dontWaitStage -swf $@

test-menu: build/test.swf
	node tests/menu.cjs

audit:
	python3 tools/audit.py "$(DATA)"
