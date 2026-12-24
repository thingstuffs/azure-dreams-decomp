# Original-style build. `make check` is the complete-image proof: it compares every image with the disc and writes
# build/check.json (docs/BUILD.md, "Configure, compile and compare").
.DEFAULT_GOAL := all
MAKEFLAGS += --no-builtin-rules
.SUFFIXES:
.DELETE_ON_ERROR:
.PHONY: all check configure
export TMPDIR := $(CURDIR)/build/.state/tmp
# Serial phases run at nice 10 at least. A caller that is already niced (the landing and lanes run make at nice 10)
# keeps its own priority: stacking another 10 put configure and check at 19, below the lanes they wait for. Never
# raises priority above the caller's.
NICE := nice -n $(shell n=$$(nice); if [ "$$n" -ge 10 ] 2>/dev/null; then echo 0; else echo $$((10 - n)); fi)
# Assembler text in C units: reads the macro-expanded text of every unit of the plan (overlays, modules, the executable,
# the decoded images' units) and refuses a unit that carries assembler other than a symbol rename, a listed
# instruction template or a listed exact line. Cached or not, every make and make check runs it; it reads no object and
# is not an object cache key input. See docs/CLOSURE.md ("Assembler in C units").
.PHONY: asm-check
asm-check: build/build.mk
	@$(NICE) python3 tools/lint/closure_asm.py check
all: asm-check
check: asm-check

# Every .c and .inc file under src/ has a reader in the plan, and no routine of a module stands in two files.
.PHONY: source-readers
source-readers: build/build.mk
	@$(NICE) python3 tools/lint/source_readers.py
check: source-readers

all: images
check: images
	@$(NICE) python3 tools/build/mkbuild.py check
# Source-set stamp (tools/source_set.py): rewritten only when a .c/.h file under src/ or include/ is added, deleted or
# renamed. A deletion or a move dates no surviving file, so without it a plan made before the change (a seeded root, or
# one configured before the change) kept naming the old path and make check failed until a manual make configure.
# Configure and the build.mk remake rule touch build.mk after generate: the plan is verified for the current inputs
# (as land_make acknowledges it), so the stamp does not regenerate it again.
SOURCE_SET := build/.state/source-set.txt
SOURCE_SET_UPDATE := $(shell python3 tools/source_set.py --stamp $(SOURCE_SET))
$(SOURCE_SET): ;
configure: build/.state/setup.ok
	@$(NICE) python3 tools/build/mkbuild.py generate
	@touch build/build.mk
# layout_inline.jsonl is not a prerequisite: every batch rewrites its source-derived extents, which bootstrap does not
# read, and generate (configure and the build.mk remake rule) runs bootstrap first, which rebuilds the views when its
# structure changes.
build/.state/setup.ok: $(wildcard tools/gate/*.py tools/gate/*.sh) config/overlays/modules.json config/overlays/module_placements.json tools/build/mk_slus_root.sh tools/build/mk_ovl_root.sh tools/build/configure.py tools/source_layout.py config/slus_006.14.yaml config/slus_modules.json config/slus_partitions.json ledger/rows.jsonl ledger/layout.jsonl ledger/tu_layout.jsonl
	@$(NICE) python3 tools/build/mkbuild.py bootstrap
build/build.mk: build/.state/setup.ok tools/build/mkbuild.py $(SOURCE_SET)
	@$(NICE) python3 tools/build/mkbuild.py generate
	@touch $@
ifeq ($(filter configure,$(MAKECMDGOALS)),)
include build/build.mk
# Every compile rule depends on this stamp: the order-only prerequisite makes each of them wait for the assembler
# check without making any of them out of date.
build/.state/compiletools.ok: | asm-check
endif

# Every built C object against what the genuine ASPSX 2.79 makes of the same compiler output. It is no part of `make check`:
# ASPSX.EXE is an optional input (docs/BUILD.md). It needs the images built, and says so when they are not.
.PHONY: genuine-check
genuine-check:
	@$(NICE) python3 tools/fidelity/genuine_gate.py

# Decoded code has an independent exact/recompressed image producer.
.PHONY: decoded-images decoded-check decoded-genuine-check
all: decoded-images
check: decoded-images
decoded-check:
	@$(NICE) python3 tools/decoded_images.py check
	@$(NICE) python3 tools/coverage.py --check-streams
decoded-genuine-check:
	@$(NICE) python3 tools/decoded/genuine.py --if-available
decoded-images: build/.state/compiletools.ok
	@$(NICE) python3 tools/decoded_images.py build
