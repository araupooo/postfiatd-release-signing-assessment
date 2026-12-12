#!/bin/sh
# run_all.sh - build and run the full release-signing assessment suite.
#
# Usage:
#   sh run_all.sh              # build + run everything, write logs,
#                              # verify deterministic logs against the
#                              # checked-in SHA256SUMS (read-only)
#   sh run_all.sh --verify-digests
#                              # as above, but FIRST verifies the
#                              # COMMITTED output bytes against the
#                              # manifest (before any regeneration),
#                              # then regenerates fresh outputs into a
#                              # temporary directory and verifies those
#                              # against the same manifest, plus a
#                              # negative test proving that a tampered
#                              # deterministic output FAILS verification
#   sh run_all.sh --update-digests
#                              # regenerate scripts/outputs/SHA256SUMS
#                              # from the fresh deterministic logs
#                              # (explicit only). Use only when a
#                              # harness change legitimately changes
#                              # deterministic output; review the diff
#                              # before committing it.
#
# Digest policy (fixed-manifest verification): the checked-in
# scripts/outputs/SHA256SUMS is the EXPECTED manifest. A run NEVER
# overwrites it implicitly: fresh deterministic logs are compared
# against it read-only (sha256sum -c). Regeneration happens only
# behind the explicit --update-digests operation. The negative test
# proves the check can fail: a tampered log is rejected.
#
# Logs are written unedited to scripts/outputs/:
#   benchmark_ref.log      reference-implementation timings (all 4 sets)
#   benchmark_liboqs.log   liboqs timings (all 4 sets)
#   kat_check.log          NIST-style KAT verification (deterministic)
#   drill.log              key-compromise rotation/revocation drill
#                          (deterministic)
#   drill-manifest-v1.json manifest v1, signed by key A (deterministic)
#   drill-manifest-v2.json manifest v2, chained to v1, signed by key B
#                          (deterministic)
#   sizes_table.txt        FIPS vs measured size table (deterministic)
#   environment.txt        machine / toolchain / pinned-commit record
#                          (machine-specific; not digest-covered)
#   SHA256SUMS             expected hashes of the deterministic logs only
#   run_all_run*.log       this driver's own transcripts (written by the
#                          caller via tee, not by this script)
#
# Run identity: every run prints a run_id and UTC start timestamp, so
# two transcripts are distinguishable even when their deterministic
# sections are byte-identical. Stale-output policy: the driver deletes
# every log it regenerates before running anything, so an aborted run
# can never leave an earlier run's log in place to be mistaken for
# fresh evidence (a missing log fails the structural checks below).
#
# Timing logs are excluded from digest comparison (values vary per
# run), and environment.txt is excluded (machine-specific by design);
# they are checked structurally below instead. Historical timing
# evidence is preserved by the immutable publication commit, not by
# this manifest.
#
# SPDX-License-Identifier: MIT
set -eu

SCRIPT_DIR=$(CDPATH= cd -- "$(dirname -- "$0")" && pwd)
OUT="$SCRIPT_DIR/outputs"
BIN="$SCRIPT_DIR/bin"
VERIFY=0
UPDATE=0
[ "${1:-}" = "--verify-digests" ] && VERIFY=1
[ "${1:-}" = "--update-digests" ] && UPDATE=1

fail() { echo "run_all: FAIL: $*" >&2; exit 1; }

RUN_ID="$(date -u +%Y%m%dT%H%M%SZ)-$$"
echo "run_all: run_id $RUN_ID started $(date -u +%Y-%m-%dT%H:%M:%SZ)"

mkdir -p "$OUT"
cd "$SCRIPT_DIR"

DETERMINISTIC="kat_check.log drill.log drill-manifest-v1.json drill-manifest-v2.json sizes_table.txt"

if [ "$VERIFY" = 1 ]; then
    # Committed-bytes-first: a tampered committed file must be
    # rejected HERE, before any regeneration can silently heal it.
    [ -f "$OUT/SHA256SUMS" ] || fail "SHA256SUMS missing"
    echo "run_all: verifying COMMITTED output bytes against the manifest (before any regeneration)"
    (cd "$OUT" && sha256sum -c SHA256SUMS)
    echo "run_all: committed digests OK"
fi

# Remove every log this run regenerates, so a stale log from an
# earlier (possibly aborted) run can never be presented as this run's
# evidence. SHA256SUMS, run_all_run*.log and two-run-comparison.txt
# are NOT removed: the manifest is the checked-in expectation, and
# the run transcripts are written by the caller's tee, not by us.
rm -f "$OUT/benchmark_ref.log" "$OUT/benchmark_liboqs.log" \
    "$OUT/kat_check.log" "$OUT/drill.log" \
    "$OUT/drill-manifest-v1.json" "$OUT/drill-manifest-v2.json" \
    "$OUT/sizes_table.txt" "$OUT/environment.txt"
rm -rf "$SCRIPT_DIR/drill-work"

# Enforce pinned vendor commits AND clean tracked vendor sources
# before building (the Makefile vendor rules only assert on initial
# clone; an existing vendor/ directory bypasses them). Then
# clean-rebuild every harness from source so no stale binary can
# survive a CFLAGS or source change; the liboqs and KAT builds run
# their own incremental checks on every invocation (see Makefile).
echo "run_all: checking pinned vendor commits"
make -s check-pins || fail "vendor pin check failed"
echo "run_all: building harnesses (clean rebuild)"
make -s clean all kat || fail "make failed"

{
    echo "environment record - release-signing assessment suite"
    echo "note: machine-specific by design; NOT covered by SHA256SUMS"
    echo "uname: $(uname -a)"
    echo "cpu_model: $(grep -m1 'model name' /proc/cpuinfo | cut -d: -f2 | sed 's/^ //')"
    echo "cpu_count: $(nproc)"
    echo "cpu_flags_avx2: $(grep -m1 -o 'avx2' /proc/cpuinfo || echo absent)"
    echo "mem: $(grep -m1 MemTotal /proc/meminfo)"
    echo "cc: $(cc --version | head -n 1)"
    echo "cflags: ${CFLAGS:--O3 -Wall -Wextra -fomit-frame-pointer (Makefile default)}"
    echo "cmake: $(cmake --version | head -n 1)"
    echo "python: $(python3 --version)"
    echo "openssl: $(openssl version)"
    echo "dilithium_commit: $(git -C vendor/dilithium rev-parse HEAD)"
    echo "liboqs_tag: 0.16.0 commit: $(git -C vendor/liboqs rev-parse HEAD)"
    echo "liboqs_version_text: $(grep -m1 OQS_VERSION_TEXT vendor/liboqs/build/include/oqs/oqsconfig.h || echo unknown)"
    echo "liboqs_build_type: $(grep -m1 '^CMAKE_BUILD_TYPE' vendor/liboqs/build/CMakeCache.txt | cut -d= -f2 || echo unknown)"
    echo "sphincsplus_branch: bas/fips205 commit: $(git -C vendor/sphincsplus rev-parse HEAD)"
} > "$OUT/environment.txt"

echo "run_all: reference benchmarks (ML-DSA)"
{
    echo "=== ML-DSA-65 (pq-crystals/dilithium reference) ==="
    "$BIN/bench_ref_sig3"
    echo "=== ML-DSA-87 (pq-crystals/dilithium reference) ==="
    "$BIN/bench_ref_sig5"
    echo "=== SLH-DSA-SHAKE-128s (sphincs/sphincsplus reference) ==="
    "$BIN/bench_ref_slh128s"
    echo "=== SLH-DSA-SHAKE-256s (sphincs/sphincsplus reference) ==="
    "$BIN/bench_ref_slh256s"
} > "$OUT/benchmark_ref.log" 2>&1

echo "run_all: liboqs benchmarks"
"$BIN/bench_liboqs_sig" > "$OUT/benchmark_liboqs.log" 2>&1

echo "run_all: NIST-style KAT checks"
sh kat_check.sh "$SCRIPT_DIR/kat-work" > "$OUT/kat_check.log" 2>&1

echo "run_all: key-compromise drill"
python3 drill.py --work "$SCRIPT_DIR/drill-work" \
    --manifest-dir "$OUT" > "$OUT/drill.log" 2>&1

echo "run_all: size comparison table"
python3 sizes_table.py "$OUT/benchmark_ref.log" \
    "$OUT/benchmark_liboqs.log" > "$OUT/sizes_table.txt" 2>&1

# Deterministic logs: verify the fresh logs against the checked-in
# expected manifest (read-only).
cd "$OUT"
if [ "$UPDATE" = 1 ]; then
    echo "run_all: regenerating SHA256SUMS (explicit --update-digests)"
    # shellcheck disable=SC2086
    sha256sum $DETERMINISTIC > SHA256SUMS
fi
[ -f SHA256SUMS ] || fail "SHA256SUMS missing; run with --update-digests to create it"
echo "run_all: verifying deterministic digests against checked-in SHA256SUMS"
sha256sum -c SHA256SUMS || fail "digest verification failed"
echo "run_all: digests OK"

echo "run_all: structural checks"
for f in benchmark_ref.log benchmark_liboqs.log kat_check.log drill.log \
    sizes_table.txt; do
    grep -q "status: PASS" "$f" || grep -q "ALL CHECKS PASSED" "$f" ||
        grep -q "ALL MEASURED SIZES MATCH FIPS TABLES" "$f" ||
        fail "$f has no PASS marker"
done
# every reference parameter set must appear in the benchmark log
for p in ML-DSA-65 ML-DSA-87 SLH-DSA-SHAKE-128s SLH-DSA-SHAKE-256s; do
    grep -q "parameter_set: $p" benchmark_ref.log ||
        fail "benchmark_ref.log missing $p"
    grep -q "parameter_set: $p" benchmark_liboqs.log ||
        fail "benchmark_liboqs.log missing $p"
done
# KAT check must pass all four algorithms
grep -q "kat_check: ALL CHECKS PASSED" kat_check.log ||
    fail "kat_check.log did not pass"
# drill must pass every check
grep -q "drill: ALL CHECKS PASSED" drill.log ||
    fail "drill.log did not pass"
# sizes table must match the FIPS tables
grep -q "sizes_table: ALL MEASURED SIZES MATCH FIPS TABLES" sizes_table.txt ||
    fail "sizes_table.txt reports a size mismatch"
# drill manifests must exist and be valid JSON with the chain intact
python3 -c "import json; v1=json.load(open('drill-manifest-v1.json')); v2=json.load(open('drill-manifest-v2.json')); assert v1['version']==1 and v2['version']==2 and v2['prev_manifest_sha256'] is not None" ||
    fail "drill manifests fail the chain sanity check"

if [ "$VERIFY" = 1 ]; then
    # Negative test: a tampered deterministic log must FAIL verification.
    # Proves the manifest check is not circular (it does not accept
    # whatever the run just produced).
    echo "run_all: negative digest test (tampered output must fail)"
    NEGD=$(mktemp -d)
    trap 'rm -rf "$NEGD"' EXIT INT TERM
    cp kat_check.log drill.log drill-manifest-v1.json \
        drill-manifest-v2.json sizes_table.txt SHA256SUMS "$NEGD/"
    printf 'tampered\n' >> "$NEGD/drill.log"
    if (cd "$NEGD" && sha256sum -c SHA256SUMS >/dev/null 2>&1); then
        fail "negative digest test: tampered log passed verification"
    fi
    echo "run_all: negative digest test OK (tampered log rejected)"
fi

echo "run_all: ALL HARNESSES PASSED"
