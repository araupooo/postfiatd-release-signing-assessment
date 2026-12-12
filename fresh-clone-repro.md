# Fresh-Clone Reproduction

Reproduce the pack's deterministic outputs from a clean checkout, without
trusting any committed output file.

## Prerequisites

- `git`, `python3` (3.8 or newer; standard library only — no packages),
  `sha256sum`, a POSIX shell, `cc`, `cmake`, `libssl-dev`.
- Network access is needed once, to clone the three pinned vendor
  repositories (the Makefile does this and verifies each checkout hash
  before building). No network access is needed after that, except to
  fetch the postfiatd source for line verification (step 4, optional).

## 1. Clone the published repository

The publication repository URL and immutable pack commit are **publication
prerequisites** — they do not exist yet at the time this file was written,
and no commit hash has been invented here. Fill them in when the
repository is published:

```
# Repository URL: https://github.com/araupooo/postfiatd-release-signing-assessment
# Pack commit:    d468e0f428f2bddb9cd1ae01f696dcba514ecfdb
git clone https://github.com/araupooo/postfiatd-release-signing-assessment release-signing-assessment
cd release-signing-assessment
git checkout d468e0f428f2bddb9cd1ae01f696dcba514ecfdb
git status   # must be clean
```

## 2. Run the suite

```
(cd scripts && sh run_all.sh --verify-digests)
```

Expected: exit code 0 and the final line `run_all: ALL HARNESSES PASSED`.
The script:

1. verifies the committed deterministic output bytes in `scripts/outputs/`
   against the committed `scripts/outputs/SHA256SUMS` manifest — before
   any regeneration, so a tampered committed file fails here rather than
   being silently healed;
2. clones the pinned vendor sources (dilithium, liboqs 0.16.0,
   sphincsplus bas/fips205) and verifies each checkout hash, then
   clean-rebuilds every harness;
3. runs the reference and liboqs benchmarks, the NIST KAT checks, the
   key-compromise drill, and the size-table generator, writing unedited
   logs to `scripts/outputs/`;
4. verifies the fresh deterministic outputs against the same manifest
   (the manifest itself is never regenerated during verification);
5. runs a negative tamper test: a copy of a deterministic output with
   one byte appended must fail digest verification.

Timing logs (`benchmark_ref.log`, `benchmark_liboqs.log`) are checked
structurally only — timing values are machine-specific and are never
compared byte-for-byte. `environment.txt` is machine-specific by
design and is not digest-covered.

## 3. Check the digests match the published values

The subshell below keeps the working directory at the repository root for
step 4:

```
(cd scripts/outputs && sha256sum -c SHA256SUMS)
```

Expected: all five files `OK`. The committed digests are:

| File | SHA-256 |
|---|---|
| `kat_check.log` | `369da526db93cff3dc90e7ed551b71171f1385d80a150c87a3076155e7cccf6a` |
| `drill.log` | `0f5ad3702388c66715eabcb56086d01b4a24c21019e3ed179632bff9b398cbd6` |
| `drill-manifest-v1.json` | `ec01c51b88d979bb596e671cfdadb5c74efea76fae7a0e521d0528a957c35296` |
| `drill-manifest-v2.json` | `a39cebf8301ab90b2e4d20695b0c06370531590290021494e50c656e76d2d919` |
| `sizes_table.txt` | `ac1507b3117d75a63efab74b6e77251ba3a33224d26a9c8d4ca0ba74668e8a0f` |

The two neutral-path reference runs are committed as
`run_all_run2.log` and `run_all_run3.log` (run 1 was the
`--update-digests` run that created `SHA256SUMS`); runs 2 and 3 both
reach `ALL HARNESSES PASSED` and produce exactly the digests above.
`two-run-comparison.txt` records the comparison: the transcripts
differ in run_id, start timestamp, and parallel CMake build-output
ordering and progress percentages (benchmark timing rows are written
to the separate benchmark log files, not to these transcripts), and
both show the same outcomes — committed-digest verification,
fresh-digest verification, structural checks, and the negative
tamper test all pass.

## 4. (Optional) Verify the cited source lines

```
git clone https://github.com/postfiatorg/postfiatd.git postfiatd-0085a1f
cd postfiatd-0085a1f
git checkout 0085a1ff885d6a446369cf73a4430f75af22be55
git rev-parse HEAD   # must print 0085a1ff885d6a446369cf73a4430f75af22be55
grep -n "release:" .github/workflows/testnet-build.yml
# expected: release job at line 27
grep -n "versionString" src/libxrpl/protocol/BuildInfo.cpp
# expected: versionString = "1.0.9" at line 39
grep -n "KeyType::ed25519\|KeyType::secp256k1" src/libxrpl/protocol/PublicKey.cpp
# expected: ed25519 at 229, secp256k1 at 232
```

## 5. (Optional) Reproduce the CI run

The repository's GitHub Actions workflow (`.github/workflows/ci.yml`)
runs the same `run_all.sh --verify-digests` step on every push and pull
request, plus a pages deployment job. A green CI run on the published
commit is the independent check that the committed outputs reproduce
from a clean environment.
