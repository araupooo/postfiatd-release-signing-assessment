# Makefile - release-signing assessment harnesses
#
# Pinned dependencies (verified 2026-12-12):
#   pq-crystals/dilithium commit d35ba3fe5449bee3e6d43e1f296c3ca818bd36be
#   open-quantum-safe/liboqs tag 0.16.0
#                          commit 5a1a854b0dc9f2141bdc771c555ee60c37950183
#   sphincs/sphincsplus branch bas/fips205
#                          commit ef36d20ff3588324ad69f844507b8217f008f35a
#   FIPS 204 / FIPS 205 PDFs: nvlpubs.nist.gov (sha256 recorded in
#   research/external/)
#
# `make vendor` clones the pinned sources into scripts/vendor/.
# `make all` builds every harness. `make kat` builds the NIST KAT
# generators. Run the suite with ./run_all.sh, not by hand.
#
# Build-integrity policy: `make check-pins` asserts the pinned commits
# AND that no tracked vendor file is modified or staged, so a dirty
# checkout fails the run instead of silently building from changed
# sources. `liboqs` and `kat` are phony targets: every build invokes
# the dependency build systems' own incremental checks (cmake --build
# / the reference Makefiles), which decide what to rebuild. If vendor
# source, the compiler, or the CMake configuration changes,
# incremental reuse is NOT valid: run `make rebuild-deps` for a full
# dependency rebuild (wipes vendor/liboqs/build and the KAT
# generators) before re-running the suite.
#
# SPDX-License-Identifier: MIT

CC ?= cc
CFLAGS ?= -O3 -Wall -Wextra -fomit-frame-pointer
ROOT := $(CURDIR)
VENDOR := $(ROOT)/vendor
BIN := $(ROOT)/bin

DILITHIUM_COMMIT := d35ba3fe5449bee3e6d43e1f296c3ca818bd36be
LIBOQS_TAG := 0.16.0
LIBOQS_COMMIT := 5a1a854b0dc9f2141bdc771c555ee60c37950183
SPX_BRANCH := bas/fips205
SPX_COMMIT := ef36d20ff3588324ad69f844507b8217f008f35a

DILITHIUM_REF := $(VENDOR)/dilithium/ref
LIBOQS := $(VENDOR)/liboqs
LIBOQS_BUILD := $(LIBOQS)/build
SPX_REF := $(VENDOR)/sphincsplus/ref

DILITHIUM_SOURCES := sign.c packing.c polyvec.c poly.c ntt.c reduce.c \
	rounding.c fips202.c symmetric-shake.c
SPX_SOURCES := address.c randombytes.c merkle.c wots.c wotsx1.c utils.c \
	utilsx1.c fors.c sign.c fips202.c hash_shake.c thash_shake_simple.c

.PHONY: all vendor liboqs kat check-pins clean rebuild-deps

all: $(BIN)/bench_ref_sig3 $(BIN)/bench_ref_sig5 \
	$(BIN)/bench_ref_slh128s $(BIN)/bench_ref_slh256s \
	$(BIN)/bench_liboqs_sig $(BIN)/sig_tool $(BIN)/kat_slh

# check-pins: assert the vendor checkouts are at the pinned commits
# AND that no tracked vendor file is modified or staged, before any
# build. The vendor clone rules only assert on initial clone; an
# existing vendor/ directory bypasses them, so this target is the
# enforcement point (run_all.sh calls it before building). A dirty
# vendor tree fails here instead of building from changed sources;
# pristine checkouts are required (see the build-integrity policy in
# the header comment).
.PHONY: check-pins
check-pins: $(VENDOR)/dilithium $(VENDOR)/liboqs $(VENDOR)/sphincsplus
	test "$$(git -C $(VENDOR)/dilithium rev-parse HEAD)" = "$(DILITHIUM_COMMIT)"
	test "$$(git -C $(VENDOR)/liboqs rev-parse HEAD)" = "$(LIBOQS_COMMIT)"
	test "$$(git -C $(VENDOR)/sphincsplus rev-parse HEAD)" = "$(SPX_COMMIT)"
	git -C $(VENDOR)/dilithium diff --quiet HEAD --
	git -C $(VENDOR)/dilithium diff --cached --quiet HEAD --
	git -C $(VENDOR)/liboqs diff --quiet HEAD --
	git -C $(VENDOR)/liboqs diff --cached --quiet HEAD --
	git -C $(VENDOR)/sphincsplus diff --quiet HEAD --
	git -C $(VENDOR)/sphincsplus diff --cached --quiet HEAD --

vendor: $(VENDOR)/dilithium $(VENDOR)/liboqs $(VENDOR)/sphincsplus

$(VENDOR)/dilithium:
	git clone --quiet https://github.com/pq-crystals/dilithium.git $@
	git -C $@ checkout --quiet $(DILITHIUM_COMMIT)
	test "$$(git -C $@ rev-parse HEAD)" = "$(DILITHIUM_COMMIT)"

$(VENDOR)/liboqs:
	git clone --quiet --depth 1 --branch $(LIBOQS_TAG) \
		https://github.com/open-quantum-safe/liboqs.git $@
	test "$$(git -C $@ rev-parse HEAD)" = "$(LIBOQS_COMMIT)"

$(VENDOR)/sphincsplus:
	git clone --quiet --branch $(SPX_BRANCH) \
		https://github.com/sphincs/sphincsplus.git $@
	git -C $@ checkout --quiet $(SPX_COMMIT)
	test "$$(git -C $@ rev-parse HEAD)" = "$(SPX_COMMIT)"

# liboqs is PHONY: every build runs cmake's own incremental checks,
# which decide what to rebuild. A directory prerequisite alone would
# make this a no-op after the first build and let stale dependency
# binaries survive a source change.
liboqs: $(VENDOR)/liboqs
	if [ ! -d $(LIBOQS_BUILD) ]; then \
		cmake -S $(LIBOQS) -B $(LIBOQS_BUILD) \
			-DCMAKE_BUILD_TYPE=Release -DOQS_BUILD_ONLY_LIB=OFF; \
	fi
	cmake --build $(LIBOQS_BUILD) -j4
	test -f $(LIBOQS_BUILD)/lib/liboqs.a
	test -x $(LIBOQS_BUILD)/tests/kat_sig

kat: $(VENDOR)/dilithium $(VENDOR)/sphincsplus | $(BIN)
	$(MAKE) -C $(DILITHIUM_REF) nistkat/PQCgenKAT_sign3
	$(MAKE) -C $(DILITHIUM_REF) nistkat/PQCgenKAT_sign5
	# PARAMS is a make VARIABLE, not a file prerequisite: a stale
	# PQCgenKAT_sign left in the ref dir by a previous PARAMS is
	# silently reused (observed 2026-12-12: both binaries were the
	# 256s build). Force a rebuild for each parameter set.
	$(MAKE) -C $(SPX_REF) clean >/dev/null
	rm -f $(SPX_REF)/PQCgenKAT_sign
	$(MAKE) -C $(SPX_REF) PQCgenKAT_sign PARAMS=sphincs-shake-128s
	cp $(SPX_REF)/PQCgenKAT_sign $(BIN)/PQCgenKAT_sign_slh128s
	$(MAKE) -C $(SPX_REF) clean >/dev/null
	rm -f $(SPX_REF)/PQCgenKAT_sign
	$(MAKE) -C $(SPX_REF) PQCgenKAT_sign PARAMS=sphincs-shake-256s
	cp $(SPX_REF)/PQCgenKAT_sign $(BIN)/PQCgenKAT_sign_slh256s

# Full dependency rebuild: required when vendor source, the compiler,
# or the CMake configuration changes (incremental reuse is only valid
# when none of those changed). run_all.sh does NOT call this; it is an
# explicit operator step, documented in fresh-clone-repro.md.
rebuild-deps: clean
	rm -rf $(LIBOQS_BUILD) \
		$(DILITHIUM_REF)/nistkat/PQCgenKAT_sign3 \
		$(DILITHIUM_REF)/nistkat/PQCgenKAT_sign5 \
		$(BIN)/PQCgenKAT_sign_slh128s \
		$(BIN)/PQCgenKAT_sign_slh256s
	$(MAKE) liboqs kat

$(BIN):
	mkdir -p $(BIN)

# --- reference SIG benchmarks: ML-DSA (hedged/randomised signing) ---
$(BIN)/bench_ref_sig3: bench_ref_sig.c bench_common.h $(VENDOR)/dilithium | $(BIN)
	$(CC) $(CFLAGS) -DDILITHIUM_MODE=3 \
		-DDILITHIUM_COMMIT='"$(DILITHIUM_COMMIT)"' \
		-I$(DILITHIUM_REF) \
		$(addprefix $(DILITHIUM_REF)/,$(DILITHIUM_SOURCES)) \
		$(DILITHIUM_REF)/randombytes.c bench_ref_sig.c -o $@
$(BIN)/bench_ref_sig5: bench_ref_sig.c bench_common.h $(VENDOR)/dilithium | $(BIN)
	$(CC) $(CFLAGS) -DDILITHIUM_MODE=5 \
		-DDILITHIUM_COMMIT='"$(DILITHIUM_COMMIT)"' \
		-I$(DILITHIUM_REF) \
		$(addprefix $(DILITHIUM_REF)/,$(DILITHIUM_SOURCES)) \
		$(DILITHIUM_REF)/randombytes.c bench_ref_sig.c -o $@

# --- reference SIG benchmarks: SLH-DSA (randomised signing) ---
$(BIN)/bench_ref_slh128s: bench_ref_slh.c bench_common.h $(VENDOR)/sphincsplus | $(BIN)
	$(CC) $(CFLAGS) -DPARAMS=sphincs-shake-128s \
		-DSLH_PARAM_NAME='"SLH-DSA-SHAKE-128s"' \
		-DSPX_COMMIT='"$(SPX_COMMIT)"' \
		-I$(SPX_REF) \
		$(addprefix $(SPX_REF)/,$(SPX_SOURCES)) \
		bench_ref_slh.c -o $@
$(BIN)/bench_ref_slh256s: bench_ref_slh.c bench_common.h $(VENDOR)/sphincsplus | $(BIN)
	$(CC) $(CFLAGS) -DPARAMS=sphincs-shake-256s \
		-DSLH_PARAM_NAME='"SLH-DSA-SHAKE-256s"' \
		-DSPX_COMMIT='"$(SPX_COMMIT)"' \
		-I$(SPX_REF) \
		$(addprefix $(SPX_REF)/,$(SPX_SOURCES)) \
		bench_ref_slh.c -o $@

# --- liboqs SIG benchmark (all four algorithms) ---
$(BIN)/bench_liboqs_sig: bench_liboqs_sig.c bench_common.h liboqs | $(BIN)
	$(CC) $(CFLAGS) -DLIBOQS_COMMIT='"$(LIBOQS_COMMIT)"' \
		-I$(LIBOQS_BUILD)/include bench_liboqs_sig.c \
		$(LIBOQS_BUILD)/lib/liboqs.a -lcrypto -o $@

# --- deterministic signing tool for the compromise drill (ML-DSA-65) ---
$(BIN)/sig_tool: sig_tool.c det_randombytes.c $(VENDOR)/dilithium | $(BIN)
	$(CC) $(CFLAGS) -DDILITHIUM_MODE=3 \
		-DDILITHIUM_COMMIT='"$(DILITHIUM_COMMIT)"' \
		-I$(DILITHIUM_REF) \
		$(addprefix $(DILITHIUM_REF)/,$(DILITHIUM_SOURCES)) \
		det_randombytes.c sig_tool.c -lcrypto -o $@

# --- SLH-DSA KAT generator (pack-owned; upstream kat_sig 0.16.0 has no
# SLH branch in combine_message_signature, so it cannot produce SLH-DSA
# KATs; see kat_slh.c). Replicates kat_sig's sig_kat procedure with
# sm = signature || msg. The NIST DRBG (rand_nist.c) is test-only code
# in upstream liboqs and is NOT in liboqs.a, so it is compiled in here
# from the pinned vendor tree, unchanged.
$(BIN)/kat_slh: kat_slh.c $(LIBOQS)/src/common/rand/rand_nist.c liboqs | $(BIN)
	$(CC) $(CFLAGS) -DLIBOQS_COMMIT='"$(LIBOQS_COMMIT)"' \
		-I$(LIBOQS_BUILD)/include kat_slh.c \
		$(LIBOQS)/src/common/rand/rand_nist.c \
		$(LIBOQS_BUILD)/lib/liboqs.a -lcrypto -o $@

clean:
	rm -rf $(BIN)
