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

# The emulator is built from a copy with our corrections: DOS clears the carry
# flag when AH=47h succeeds, kvikdos leaves it as it was.
KVIKDOS_COPY = build/kvikdos

$(KVIKDOS_COPY)/.patched: tests/patches/kvikdos.patch $(KVIKDOS_SRC_DEPS) $(KVIKDOS_CPU_DEPS) \
                          $(KVIKDOS_DIR)/test_harness.c $(KVIKDOS_DIR)/test_harness.h
	rm -rf $(KVIKDOS_COPY)
	mkdir -p $(KVIKDOS_COPY)
	cp -R $(KVIKDOS_DIR)/*.c $(KVIKDOS_DIR)/*.h $(KVIKDOS_DIR)/XTulator $(KVIKDOS_COPY)
	git apply --directory=$(KVIKDOS_COPY) tests/patches/kvikdos.patch
	touch $@

# Shared objects (built once, reused by all test binaries).
build/tests/test_harness.o: $(KVIKDOS_COPY)/.patched
	@mkdir -p $(@D)
	$(CC) $(CFLAGS) -c -o $@ $(KVIKDOS_COPY)/test_harness.c

build/tests/cpu8086.o: $(KVIKDOS_COPY)/.patched
	@mkdir -p $(@D)
	$(CC) $(CPU_CFLAGS) -c -o $@ $(KVIKDOS_COPY)/cpu8086.c

HARNESS = build/tests/test_harness.o build/tests/cpu8086.o

build/tests/test_%: tests/test_%.c tests/test_common.h $(HARNESS)
	$(CC) $(CFLAGS) -DVC_49910 -Wno-unused-function -I$(KVIKDOS_DIR) -o $@ $< $(HARNESS) -lpthread

TEST_BINS_4_99_10 = $(addprefix build/tests/, $(TEST_GROUPS_BASE) $(TEST_GROUPS_EDITOR))
.PHONY: test-kvikdos-4.99.10
test-kvikdos-4.99.10: vc-4.99.10 $(TEST_BINS_4_99_10)
	$(call run_kvikdos,4.99.10,$(OUT)/VC.COM,$(TEST_BINS_4_99_10),$(OUT)/VC.OVL)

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
