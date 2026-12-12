# Postfiatd Release-Signing Assessment (ML-DSA vs SLH-DSA)

Measurements of ML-DSA-65/87 (FIPS 204) and SLH-DSA-SHAKE-128s/256s
(FIPS 205) for postfiatd release signing, on the reference
implementations and liboqs 0.16.0, with a rotation/revocation drill
fixture.

**In one paragraph.** Release manifests carry signatures, not
public keys, and ML-DSA-65's 3,309-byte signature is the smallest
category-3 option measured; it also verifies fastest (median
223.816 µs reference). SLH-DSA's security rests on hash functions
alone (no lattice assumption). Signature-size ratios:
SLH-DSA-SHAKE-128s signatures (7,856 bytes, category 1) are 2.37
times the size of ML-DSA-65 signatures (3,309 bytes, category 3),
and its reference signing is roughly 1950x slower. The SLH-DSA
path is implemented and KAT-verified in this pack.

## Measured results (build machine: AMD EPYC 9D25, 4 vCPU, AVX2)

Sizes — FIPS 204 Table 2 / FIPS 205 Table 2, confirmed by both
implementations (all measured sizes match):

| Parameter set | Category | Public key | Secret key | Signature |
|---|---:|---:|---:|---:|
| ML-DSA-65 | 3 | 1,952 B | 4,032 B | 3,309 B |
| ML-DSA-87 | 5 | 2,592 B | 4,896 B | 4,627 B |
| SLH-DSA-SHAKE-128s | 1 | 32 B | 64 B | 7,856 B |
| SLH-DSA-SHAKE-256s | 5 | 64 B | 128 B | 29,792 B |

Reference-implementation medians (64-byte message; microseconds):

| Parameter set | Sign median (µs) | Verify median (µs) |
|---|---:|---:|
| ML-DSA-65 | 837.236 | 223.816 |
| ML-DSA-87 | 940.606 | 362.319 |
| SLH-DSA-SHAKE-128s | 1632668.344 | 1593.366 |
| SLH-DSA-SHAKE-256s | 2446835.940 | 3350.383 |

## What this pack contains

- `release-signing-report.md` — the assessment: current unsigned
  state of postfiatd releases, comparison matrix, comparison
  summary, versioned hash-chained rollback design, compromise
  drill, method.
- `claim-evidence-index.md` — every claim introduced by this pack,
  with the evidence that supports it.
- `PERMALINKS.md` — pinned postfiatd source permalinks and
  pack-file permalink templates.
- `fresh-clone-repro.md` — reproduce the deterministic outputs from a
  clean checkout.
- `scripts/` — the harnesses and the full suite driver:
  `run_all.sh` (benchmarks, NIST KAT checks, compromise drill, size
  table, digest verification, negative tamper test),
  `bench_ref_sig.c`, `bench_ref_slh.c`, `bench_liboqs_sig.c`,
  `sig_tool.c`, `kat_check.sh`, `drill.py`, `sizes_table.py`,
  `Makefile`, and `outputs/` with the unedited logs.
- `.github/workflows/ci.yml` — `assess` (runs the suite with
  `--verify-digests` on every push/PR) + `pages` jobs.

## Reproduce

```sh
cd scripts
sh run_all.sh --verify-digests
```

Expected: exit code 0, final line `run_all: ALL HARNESSES PASSED`.
The deterministic logs (`kat_check.log`, `drill.log`,
`drill-manifest-v1.json`, `drill-manifest-v2.json`, `sizes_table.txt`)
are verified against the committed `scripts/outputs/SHA256SUMS`
before any regeneration, then regenerated fresh and verified again;
a tampered output is proven to fail verification by the negative
test. Timing logs are machine-specific and are checked structurally,
never byte-compared.

## Key facts

- postfiatd testnet releases are currently published **unsigned**
  (`gh release create`, no signature/checksum/digest step in any
  release workflow); transaction signing is classical only
  (ed25519 / secp256k1); no release-signing format exists in the
  pinned tree.
- The compromise drill is a deterministic fixture: 12 checks,
  12 PASS, 0 FAIL — rotation to a new key, revocation-policy
  comparison, replay version comparison, hash-chain comparison,
  and tamper rejection on the fixture manifests.
- liboqs 0.16.0 KAT vectors for ML-DSA-65/87 match the shipped
  `kats.json`; for SLH-DSA the verification is the
  cross-implementation check (reference PQCgenKAT count=0 blocks
  byte-identical to liboqs single KAT outputs) — liboqs 0.16.0 ships
  no `kats.json` entry for SLH-DSA.
- liboqs is measured as an integration library, not a production
  approval (its own README does not recommend relying on it in
  production).

## Pinned sources

- postfiatd `0085a1ff885d6a446369cf73a4430f75af22be55`
- dilithium `d35ba3fe5449bee3e6d43e1f296c3ca818bd36be`
- liboqs 0.16.0 (`5a1a854b0dc9f2141bdc771c555ee60c37950183`)
- sphincsplus `bas/fips205` (`ef36d20ff3588324ad69f844507b8217f008f35a`)
- FIPS 204 SHA-256 `57239b9f84c03227eda3ca0991204dc7764c79af9ce2e6824eda774918d46b6b`
- FIPS 205 SHA-256 `8ef34228276f3386d23cb0da8c14592b8cfb0db3358016bba64df7a004f8d13d`
