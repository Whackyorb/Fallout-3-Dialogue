# Build on Linux using the MinGW-w64 KERNEL32 and MSVCRT import libraries.
CAPRICA ?= build/caprica/Caprica.exe
MCM_SOURCE = build/caprica/imports/MCM.psc
WINE = WINEPREFIX="$(CURDIR)/build/wine" WINEDEBUG=-all WINEDLLOVERRIDES='mscoree,mshtml=' DISPLAY='' WAYLAND_DISPLAY='' wine64
HAXE ?= $(or $(firstword $(wildcard build/haxe_*/haxe)),haxe)
MINGW_LIB ?= /usr/x86_64-w64-mingw32/sys-root/mingw/lib
TARGET = --target=x86_64-w64-windows-gnu
WIN = $(TARGET) -std=c++17 -Wall -Wextra -Werror -Isrc -fms-extensions -ffreestanding -fno-exceptions -fno-rtti -funwind-tables
LINK = -mi386pep --no-insert-timestamp --nxcompat --dynamicbase --high-entropy-va
LIBS = -L$(MINGW_LIB) -lmsvcrt -lkernel32

.PHONY: all release diagnostics test test-host test-menu audit
all: release
release: dist/F3dialog-0.3.0.zip

build dist:
	mkdir -p $@

build/F3dialog.dll: src/plugin.cpp src/dialogue.h src/scaleform.h src/settings.h Makefile | build
	clang++ $(WIN) -Oz -c $< -o build/plugin.o
	ld $(LINK) --dll -e DllMain -s -o $@ build/plugin.o $(LIBS)

diagnostics: dist/F3dialog-0.3.0-diag.zip

dist/F3dialog-0.3.0-diag.zip: build/diagnostics/F3dialog.dll build/reset/F3dialogReset.pex tools/package.py | dist
	python3 tools/package.py $@ --diagnostics

build/diagnostics/F3dialog.dll: src/plugin.cpp src/mcm_diagnostics.h src/dialogue.h src/scaleform.h src/settings.h Makefile | build
	mkdir -p $(@D)
	clang++ $(WIN) -O2 -DF3_DIAGNOSTICS -c $< -o $(@D)/plugin.o
	ld $(LINK) --dll -e DllMain -s -o $@ $(@D)/plugin.o $(LIBS)

# Compile just the global reset function. Neither import is packaged.
build/reset/F3dialogReset.pex build/reset/F3dialogReset.pas &: src/F3dialogReset.psc $(CAPRICA) $(MCM_SOURCE) Makefile | build
	mkdir -p build/reset/imports
	cp "$(MCM_SOURCE)" build/reset/imports/MCM.psc
	printf 'Scriptname ScriptObject Native Hidden\n' > build/reset/imports/ScriptObject.psc
	printf 'Flag Hidden 0 { Script }\n' > build/reset/flags.flg
	cd src && $(WINE) "$(abspath $(CAPRICA))" -g fallout4 -i ../build/reset/imports -o ../build/reset \
		-f ../build/reset/flags.flg --ignorecwd -O -r --final --enable-debug-info=0 --dump-asm $(<F)

dist/F3dialog-0.3.0.zip: build/F3dialog.dll tools/package.py build/reset/F3dialogReset.pex | dist
	python3 tools/package.py $@

build/tests: tests/resolver.cpp src/dialogue.h | build
	$(CXX) -std=c++20 -Isrc -Wall -Wextra -Werror $< -o $@

build/scaleform-tests: tests/scaleform.cpp src/scaleform.h src/settings.h | build
	$(CXX) -std=c++20 -Isrc -Wall -Wextra -Werror $< -o $@

test: build/tests build/scaleform-tests all diagnostics build/reset/F3dialogReset.pas
	./build/tests
	./build/scaleform-tests
	python3 -m unittest discover -s tests

build/host.exe: tests/host.cpp tests/host.s src/dialogue.h src/scaleform.h src/settings.h Makefile | build
	clang++ $(WIN) -O2 -c tests/host.cpp -o build/host.o
	clang $(TARGET) -c tests/host.s -o build/calls.o
	ld $(LINK) --image-base=0x140000000 --section-start=.fixture=0x140100000 --section-start=.gfxtest=0x141ad0000 --section-start=.subget=0x14107e000 --section-start=.subpref=0x142f3b000 -e start -o $@ build/host.o build/calls.o $(LIBS)

# Empty module exercises optional detection without distributing MCM.
build/mcm.dll: Makefile | build
	echo 'int placeholder;' | clang $(TARGET) -x c -c - -o build/placeholder.o
	ld $(LINK) --dll -e 0 -o $@ build/placeholder.o

test-host: build/host.exe build/F3dialog.dll build/mcm.dll
	mkdir -p build/Data/MCM/Settings
	printf '[Main]\niCapitalisation=1\nsText=255, 177, 255\nsHighlight=#FFD764\n' >build/Data/MCM/Settings/F3dialog.ini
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
test-diagnostics: diagnostics build/host.exe build/mcm.dll
	mkdir -p build/diagnostics/Data/F4SE/Plugins build/diagnostics/Data/MCM/Settings
	touch build/diagnostics/Data/F4SE/Plugins/F3dialog.mcmdebug build/diagnostics/Data/F4SE/Plugins/F3dialog.debug
	cp build/host.exe build/mcm.dll build/diagnostics/
	printf '[Main]\niCapitalisation=1\nsText=255, 177, 255\nsHighlight=#FFD764\n' >build/diagnostics/Data/MCM/Settings/F3dialog.ini
	cd build/diagnostics && : > F3dialog-MCM.log && $(WINE) host.exe
	grep 'observer ready' build/diagnostics/F3dialog-MCM.log
	grep 'code=00000000C0000005' build/diagnostics/F3dialog-MCM.log
