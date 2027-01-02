# Build, test and package Serge Vakulenko’s 4.99.10 port, with the bundled JWasm.
SRC  = versions/4.99
OUT  = build/4.99.10

JWASM_HOST := $(shell uname -s)-$(shell uname -m)
ifeq ($(JWASM_HOST),Darwin-arm64)
JWASM ?= $(CURDIR)/third_party/jwasm/bin/jwasm-macos-arm64
else ifeq ($(JWASM_HOST),Linux-x86_64)
JWASM ?= $(CURDIR)/third_party/jwasm/bin/jwasm-linux-x86_64
endif
need_jwasm = $(if $(JWASM),,$(error no bundled JWasm for $(JWASM_HOST); set JWASM=/path/to/jwasm))

.PHONY: vc-4.99.10
vc-4.99.10: $(OUT)/VC.COM $(OUT)/VC.OVL

# This file is a prerequisite so that programs built with other commands, such
# as the TASM ones of earlier revisions, are made again.
$(OUT)/VC.COM: $(SRC)/VC.ASM $(SRC)/VCDATA.INC tools/4.99.mk
	$(need_jwasm)@mkdir -p $(OUT)
	cd $(SRC) && "$(JWASM)" -q -Zg -Zne -DOFFICIAL -bin -Fo"$(CURDIR)/$@" VC.ASM

$(OUT)/VC.OVL: $(SRC)/VCOVL.ASM $(wildcard $(SRC)/*.INC) tools/check_segments.py tools/4.99.mk
	$(need_jwasm)@mkdir -p $(OUT)
	cd $(SRC) && "$(JWASM)" -q -Zne -DOFFICIAL -DTASMIDENT -Fl"$(CURDIR)/$(OUT)/VCOVL.LST" \
	    -Fo"$(CURDIR)/$@" -mz VCOVL.ASM
	@python3 tools/check_segments.py $(OUT)/VCOVL.LST || { rm -f $@; exit 1; }

.PHONY: test-lfn-4.99.10
test-lfn-4.99.10: package-4.99.10
	VC_BUILD="$(CURDIR)/$(OUT)" python3 tests/lfn/run.py

vc-4.99.10: $(OUT)/VC.HLP

# HelpVer in VCDATA.INC, which VC compares with the header of the file
HELPVER = $(shell sed -n "s/^HelpVer.*'\(.*\)'.*/\1/p" $(SRC)/VCDATA.INC)

$(OUT)/VC.HLP: $(SRC)/VCHELP.TXT $(SRC)/VCDATA.INC tools/vchelp.py
	@mkdir -p $(OUT)
	python3 tools/vchelp.py make $(SRC)/VCHELP.TXT "$(HELPVER)" $@

.PHONY: package-4.99.10
PACKAGE = build/vc49910.zip

package-4.99.10: $(PACKAGE)

# Always made again, because OUT may have changed. The same files give the same ZIP.
.PHONY: $(PACKAGE)
$(PACKAGE): $(OUT)/VC.COM $(OUT)/VC.OVL $(OUT)/VC.HLP $(SRC)/VCDATA.INC $(wildcard package/*) $(SRC)/LICENSE.TXT tools/package.py
	python3 tools/package.py $(OUT) $@

test-qemu-4.99.10: vc-4.99.10
	QEMU_DOS_IMAGE="$(or $(QEMU_DOS_IMAGE),$(wildcard ../msdos/out/floppy.img))" bash tests/test_volkov_e2e.sh 4.99.10
