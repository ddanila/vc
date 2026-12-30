# Native build for Serge Vakulenko’s 4.99.10 port.
SRC  = versions/4.99
OUT  = build/4.99.10

ifeq ($(shell uname -s),Darwin)
JWASM ?= $(CURDIR)/third_party/jwasm/bin/jwasm-macos-arm64
else
JWASM ?= $(CURDIR)/third_party/jwasm/bin/jwasm-linux-x86_64
endif

.PHONY: vc-4.99.10
vc-4.99.10: $(OUT)/VC.COM $(OUT)/VC.OVL

$(OUT)/VC.COM: $(SRC)/VC.ASM $(SRC)/VCDATA.INC
	@mkdir -p $(OUT)
	cd $(SRC) && $(JWASM) -q -Zg -Zne -DOFFICIAL -bin -Fo$(CURDIR)/$@ VC.ASM

$(OUT)/VC.OVL: $(SRC)/VCOVL.ASM $(wildcard $(SRC)/*.INC) tools/check_segments.py
	@mkdir -p $(OUT)
	cd $(SRC) && $(JWASM) -q -Zne -DOFFICIAL -DTASMIDENT -Fl$(CURDIR)/$(OUT)/VCOVL.LST \
	    -Fo$(CURDIR)/$@ -mz VCOVL.ASM
	@python3 tools/check_segments.py $(OUT)/VCOVL.LST || { rm -f $@; exit 1; }

.PHONY: test-lfn-4.99.10
test-lfn-4.99.10: vc-4.99.10
	python3 tests/lfn/run.py
