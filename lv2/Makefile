#!/usr/bin/make -f
# VZ-riban as an LV2 plugin: DPF (DSP + native X11 GUI with Cairo) and a zynthian widget. An optional target of this
# repository: `make -C lv2` from the top. The FM-1 firmware never needs any of this.
#
# DPF is not a submodule: the first build clones it into lv2/dpf/ at DPF_COMMIT (and its own submodules). Moving the
# pin is a deliberate change: set DPF_COMMIT, `make dpf-update`, build and test.

DPF_URL ?= https://github.com/DISTRHO/DPF.git
DPF_COMMIT ?= 4238e1c7f0351bbe488d79f0899c540543ac7583

include dpf/Makefile.base.mk

dpf/Makefile.base.mk:
	@echo "DPF: cloning $(DPF_URL) at $(DPF_COMMIT) into dpf/"
	rm -rf dpf.tmp && git init -q dpf.tmp
	git -C dpf.tmp fetch -q --depth 1 $(DPF_URL) $(DPF_COMMIT)
	git -C dpf.tmp checkout -q FETCH_HEAD
	git -C dpf.tmp submodule -q update --init --recursive --depth 1
	rm -rf dpf && mv dpf.tmp dpf

dpf-update:
	rm -rf dpf
	$(MAKE) dpf/Makefile.base.mk

dpf-check:
	@test "$$(git -C dpf rev-parse HEAD)" = "$(DPF_COMMIT)" || \
		{ echo "dpf/ is not at DPF_COMMIT $(DPF_COMMIT): make dpf-update"; exit 1; }

PLUGIN = vz_riban
PREFIX ?= /usr/local
LV2_DIR ?= $(PREFIX)/lib/lv2

all: dpf-check dgl plugins gen zyngui presets

dgl:
ifeq ($(HAVE_CAIRO),true)
	$(MAKE) -C dpf/dgl cairo
endif

plugins: dgl
	$(MAKE) all -C plugins/$(PLUGIN)

ifneq ($(CROSS_COMPILING),true)
gen: plugins dpf/utils/lv2_ttl_generator
	@$(CURDIR)/dpf/utils/generate-ttl.sh

dpf/utils/lv2_ttl_generator:
	$(MAKE) -C dpf/utils/lv2-ttl-generator
else
gen:
endif

# Add the zynthian widget (zyngui:widget), help page and port extras to the generated bundle
zyngui: gen
	python3 tools/zyngui_bundle.py bin/$(PLUGIN).lv2

# The 128 VZ-riban voices as presets, 16 banks of 8 (after zyngui: both append to manifest.ttl)
presets: zyngui
	python3 tools/gen_presets.py bin/$(PLUGIN).lv2

# Offline tests of the built bundle against the firmware's engine (needs liblilv-dev)
test: all
	sh tests/run.sh

install: all
	install -d $(DESTDIR)$(LV2_DIR)
	cp -r bin/$(PLUGIN).lv2 $(DESTDIR)$(LV2_DIR)/

clean:
	$(MAKE) clean -C dpf/dgl
	$(MAKE) clean -C dpf/utils/lv2-ttl-generator
	$(MAKE) clean -C plugins/$(PLUGIN)
	rm -rf bin build

.PHONY: all dpf-update dpf-check dgl plugins gen zyngui presets test install clean
