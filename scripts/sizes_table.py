#!/usr/bin/env python3
"""sizes_table.py - build the deterministic size comparison table.

Parses the `sizes_bytes:` lines out of the benchmark logs (reference
implementations and liboqs) and cross-checks them against the FIPS 204
Table 2 / FIPS 205 Table 2 values recorded in the research notes. The
output is fully deterministic: sizes do not vary between runs.

Usage: python3 sizes_table.py <benchmark_ref.log> <benchmark_liboqs.log>
Writes sizes_table.txt to stdout.

SPDX-License-Identifier: MIT
"""

import re
import sys

# FIPS 204 Table 2 / FIPS 205 Table 2 (bytes). Source: the fetched
# NIST PDFs (research/external/fips-204.pdf, fips-205.pdf).
FIPS = {
    "ML-DSA-65": {"pk": 1952, "sk": 4032, "sig": 3309, "source": "FIPS 204 Table 2"},
    "ML-DSA-87": {"pk": 2592, "sk": 4896, "sig": 4627, "source": "FIPS 204 Table 2"},
    "SLH-DSA-SHAKE-128s": {"pk": 32, "sk": 64, "sig": 7856, "source": "FIPS 205 Table 2"},
    "SLH-DSA-SHAKE-256s": {"pk": 64, "sk": 128, "sig": 29792, "source": "FIPS 205 Table 2"},
}

SIZE_RE = re.compile(
    r"sizes_bytes: public_key=(\d+) secret_key=(\d+) signature=(\d+)")


def parse_log(path):
    """Return {parameter_set: (pk, sk, sig)} from a benchmark log."""
    found = {}
    current = None
    with open(path) as f:
        for line in f:
            m = re.match(r"parameter_set: (\S+)", line)
            if m:
                current = m.group(1)
                continue
            m = SIZE_RE.search(line)
            if m and current is not None:
                found[current] = tuple(int(x) for x in m.groups())
                current = None
    return found


def main():
    ref = parse_log(sys.argv[1])
    lib = parse_log(sys.argv[2])
    missing = [a for a in FIPS if a not in ref or a not in lib]
    if missing:
        print("sizes_table: missing measurements for %s" % ", ".join(missing),
              file=sys.stderr)
        return 1
    print("size comparison table - ML-DSA vs SLH-DSA (bytes)")
    print("sources: FIPS 204 Table 2 / FIPS 205 Table 2; "
          "reference implementations (dilithium, sphincsplus); liboqs 0.16.0")
    print()
    print("%-20s %10s %10s %10s %8s" %
          ("parameter_set", "public_key", "secret_key", "signature", "match"))
    all_match = True
    for alg in ["ML-DSA-65", "ML-DSA-87",
                "SLH-DSA-SHAKE-128s", "SLH-DSA-SHAKE-256s"]:
        want = (FIPS[alg]["pk"], FIPS[alg]["sk"], FIPS[alg]["sig"])
        for label, got in (("ref", ref[alg]), ("liboqs", lib[alg])):
            match = "YES" if got == want else "NO"
            if got != want:
                all_match = False
            print("%-20s %10d %10d %10d %8s  [%s vs %s]" %
                  (alg, got[0], got[1], got[2], match, label,
                   FIPS[alg]["source"]))
    print()
    print("fips_reference: " +
          ", ".join("%s pk=%d sk=%d sig=%d" %
                    (a, FIPS[a]["pk"], FIPS[a]["sk"], FIPS[a]["sig"])
                    for a in FIPS))
    if all_match:
        print("sizes_table: ALL MEASURED SIZES MATCH FIPS TABLES")
        return 0
    print("sizes_table: SIZE MISMATCH PRESENT")
    return 1


if __name__ == "__main__":
    sys.exit(main())
