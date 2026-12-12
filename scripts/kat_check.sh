#!/bin/sh
# kat_check.sh - NIST known-answer test verification for signatures.
#
# Two independent checks, both printed with full SHA-256 digests:
#   1. liboqs KAT: run the liboqs KAT generator (single count and
#      --all), SHA-256 the stdout. For ML-DSA-65/87 the hashes are
#      compared against the pinned hashes in liboqs
#      tests/KATs/sig/kats.json (the same check liboqs runs in its own
#      tests/test_kat.py). For SLH-DSA-SHAKE-128s and SLH-DSA-SHAKE-256s
#      there is NO kats.json entry in liboqs 0.16.0 and no SLH-DSA
#      coverage in its test_kat.py (verified 2026-12-12), so no
#      expected hash exists to compare against; the hashes are recorded
#      and the cross-implementation check below is the verification
#      for those two algorithms.
#
#      Upstream gap (verified 2026-12-12): liboqs 0.16.0's kat_sig
#      CANNOT generate SLH-DSA KATs at all — its
#      combine_message_signature() has no SLH-DSA branch (grep finds
#      no SLH/SPHINCS case; the else branch returns OQS_ERROR), so it
#      fails with "combine_message_signature failed!" for every SLH-DSA
#      algorithm. The SLH legs therefore use the pack's own kat_slh
#      harness (scripts/kat_slh.c), which replicates kat_sig's sig_kat
#      procedure exactly (same NIST AES-256-CTR DRBG, same seed/message
#      schedule, same output format) with the missing piece supplied:
#      sm = signature || msg, the NIST KAT signed-message layout
#      kat_sig itself uses for ML-DSA.
#
#      liboqs algorithm names (0.16.0): kat_sig takes the liboqs
#      identifier, NOT the FIPS display name. liboqs 0.16.0 registers
#      SLH-DSA as SLH_DSA_PURE_SHAKE_128S / SLH_DSA_PURE_SHAKE_256S
#      (underscores; hyphenated form arrived in 0.17). Verified
#      2026-12-12 by enumerating OQS_SIG_alg_identifier() against the
#      pinned build (221 SIG algs). check_sig() therefore takes the
#      display name ($1, used for labels and output filenames) and the
#      liboqs identifier ($5, passed to kat_sig) separately.
#   2. Cross-implementation: run the pq-crystals / sphincsplus
#      PQCgenKAT generators and diff the count=0 block byte-for-byte
#      against the liboqs single output. Both generators implement
#      the same NIST KAT procedure (AES-256-CTR DRBG, entropy input
#      0..47), so agreement means two independent implementations
#      produce identical KAT vectors.
#
# Usage: sh kat_check.sh [workdir]
# Exit code is non-zero on any mismatch. All output goes to stdout so the
# caller (run_all.sh) can capture it unedited as kat_check.log.
#
# Working-file isolation: the PQCgenKAT generators write their .rsp /
# .req files into a script-owned temporary child directory of the work
# directory (removed by trap on exit); this script never globs for or
# deletes files in a caller-supplied directory, and it operates only on
# the exact response filenames below. The liboqs single/all outputs and
# the extracted count-0 blocks are written to the work directory itself
# (they are shipped KAT artifacts, see scripts/kat-work/).
#
# SPDX-License-Identifier: MIT
set -eu

SCRIPT_DIR=$(CDPATH= cd -- "$(dirname -- "$0")" && pwd)
VENDOR="$SCRIPT_DIR/vendor"
BIN="$SCRIPT_DIR/bin"
WORKDIR=${1:-"$SCRIPT_DIR/kat-work"}
LIBOQS_BUILD="$VENDOR/liboqs/build"
FAIL=0

mkdir -p "$WORKDIR"
cd "$WORKDIR"
TMPD=$(mktemp -d "$WORKDIR/.kat-tmp.XXXXXX")
trap 'rm -rf "$TMPD"' EXIT INT TERM

echo "kat_check: NIST known-answer tests (signatures)"
echo "liboqs: vendor/liboqs @ 0.16.0 (5a1a854b0dc9f2141bdc771c555ee60c37950183)"
echo "dilithium ref: vendor/dilithium @ d35ba3fe5449bee3e6d43e1f296c3ca818bd36be"
echo "sphincsplus ref: vendor/sphincsplus @ bas/fips205 (ef36d20ff3588324ad69f844507b8217f008f35a)"

check_sig() {
    # $1 = display name (labels, output filenames)
    # $2 = ref KAT binary path
    # $3 = exact response filename the generator produces
    #      (e.g. PQCsignKAT_Dilithium3.rsp)
    # $4 = "kats" if a kats.json entry exists for this alg, "nokats" if
    #      not (SLH-DSA: liboqs 0.16.0 ships no entry; verified 2026-12-12)
    # $5 = liboqs identifier passed to the KAT tool (0.16.0 names;
    #      see header)
    # $6 = KAT tool: "kat_sig" (upstream, ML-DSA) or "kat_slh" (pack
    #      harness, SLH-DSA; upstream kat_sig cannot do SLH-DSA)
    alg=$1
    gen=$2
    rsp=$3
    kats=$4
    oqs_name=$5
    tool=$6
    if [ "$tool" = "kat_slh" ]; then
        kat_bin="$BIN/kat_slh"
    else
        kat_bin="$LIBOQS_BUILD/tests/kat_sig"
    fi
    echo "--- SIG $alg ---"
    "$kat_bin" "$oqs_name" > "liboqs-$alg-single.txt"
    "$kat_bin" "$oqs_name" --all > "liboqs-$alg-all.txt"
    single_hash=$(sha256sum "liboqs-$alg-single.txt" | cut -d' ' -f1)
    all_hash=$(sha256sum "liboqs-$alg-all.txt" | cut -d' ' -f1)
    echo "$tool $alg (single) sha256 = $single_hash"
    echo "$tool $alg (--all)  sha256 = $all_hash"
    if [ "$kats" = "kats" ]; then
        want_single=$(python3 -c "import json;print(json.load(open('$VENDOR/liboqs/tests/KATs/sig/kats.json'))['$alg']['single'])")
        want_all=$(python3 -c "import json;print(json.load(open('$VENDOR/liboqs/tests/KATs/sig/kats.json'))['$alg']['all'])")
        echo "kats.json $alg single expected = $want_single"
        echo "kats.json $alg all    expected = $want_all"
        if [ "$single_hash" = "$want_single" ]; then
            echo "PASS: liboqs $alg single KAT hash matches kats.json"
        else
            echo "FAIL: liboqs $alg single KAT hash MISMATCH"
            FAIL=1
        fi
        if [ "$all_hash" = "$want_all" ]; then
            echo "PASS: liboqs $alg --all KAT hash matches kats.json"
        else
            echo "FAIL: liboqs $alg --all KAT hash MISMATCH"
            FAIL=1
        fi
    else
        echo "note: liboqs 0.16.0 kats.json has no $alg entry; no expected hash to compare (cross-implementation check below is the verification)"
    fi
    (cd "$TMPD" && "$gen" > /dev/null 2>&1)
    [ -f "$TMPD/$rsp" ] || { echo "FAIL: reference generator produced no $rsp"; FAIL=1; return; }
    echo "reference generator produced $rsp"
    echo "reference $rsp sha256 = $(sha256sum "$TMPD/$rsp" | cut -d' ' -f1)"
    awk '/^count = 0$/{f=1} f{print} /^sm = /{if(f) exit}' "$TMPD/$rsp" > "ref-$alg-count0.txt"
    if cmp -s "ref-$alg-count0.txt" "liboqs-$alg-single.txt"; then
        echo "PASS: reference $alg count=0 block byte-identical to liboqs single KAT"
    else
        echo "FAIL: reference $alg count=0 block DIFFERS from liboqs single KAT"
        diff "ref-$alg-count0.txt" "liboqs-$alg-single.txt" | head -20 || true
        FAIL=1
    fi
}

check_sig ML-DSA-65 "$VENDOR/dilithium/ref/nistkat/PQCgenKAT_sign3" PQCsignKAT_Dilithium3.rsp kats ML-DSA-65 kat_sig
check_sig ML-DSA-87 "$VENDOR/dilithium/ref/nistkat/PQCgenKAT_sign5" PQCsignKAT_Dilithium5.rsp kats ML-DSA-87 kat_sig
check_sig SLH-DSA-SHAKE-128s "$BIN/PQCgenKAT_sign_slh128s" PQCsignKAT_64.rsp nokats SLH_DSA_PURE_SHAKE_128S kat_slh
check_sig SLH-DSA-SHAKE-256s "$BIN/PQCgenKAT_sign_slh256s" PQCsignKAT_128.rsp nokats SLH_DSA_PURE_SHAKE_256S kat_slh

if [ "$FAIL" = 0 ]; then
    echo "kat_check: ALL CHECKS PASSED"
    exit 0
else
    echo "kat_check: FAILURES PRESENT"
    exit 1
fi
