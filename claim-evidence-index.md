# Claim–Evidence Index (claims introduced by this pack only)

Each claim introduced by this pack, with the evidence that supports
it. Claims already established by earlier packs (for example the
lattice-benchmark pack's ML-KEM measurements) are not repeated here.
`PERMALINKS.md` gives the blob-permalink template for every file
(`https://github.com/araupooo/postfiatd-release-signing-assessment/blob/d468e0f428f2bddb9cd1ae01f696dcba514ecfdb/…`).

## Size claims (FIPS tables, confirmed by measurement)

| # | Claim | Evidence |
|---|---|---|
| C-1 | ML-DSA-65: pk 1,952 / sk 4,032 / sig 3,309 bytes | FIPS 204 Table 2; `scripts/outputs/sizes_table.txt` (ref + liboqs both match); `scripts/outputs/benchmark_ref.log` (`sizes_bytes:` under `parameter_set: ML-DSA-65`); `scripts/outputs/benchmark_liboqs.log` |
| C-2 | ML-DSA-87: pk 2,592 / sk 4,896 / sig 4,627 bytes | FIPS 204 Table 2; `sizes_table.txt`; both benchmark logs |
| C-3 | SLH-DSA-SHAKE-128s: pk 32 / sk 64 / sig 7,856 bytes | FIPS 205 Table 2; `sizes_table.txt`; both benchmark logs |
| C-4 | SLH-DSA-SHAKE-256s: pk 64 / sk 128 / sig 29,792 bytes | FIPS 205 Table 2; `sizes_table.txt`; both benchmark logs |
| C-5 | All measured sizes match the FIPS tables | `scripts/outputs/sizes_table.txt` — final line `sizes_table: ALL MEASURED SIZES MATCH FIPS TABLES` |

## Timing claims (medians; full distributions in the logs)

| # | Claim | Evidence |
|---|---|---|
| C-6 | Reference ML-DSA-65 sign median 837.236 µs; verify median 223.816 µs | `scripts/outputs/benchmark_ref.log`, `parameter_set: ML-DSA-65` table |
| C-7 | Reference ML-DSA-87 sign median 940.606 µs; verify median 362.319 µs | `scripts/outputs/benchmark_ref.log`, `parameter_set: ML-DSA-87` table |
| C-8 | Reference SLH-DSA-SHAKE-128s sign median 1632668.344 µs; verify median 1593.366 µs | `scripts/outputs/benchmark_ref.log`, `parameter_set: SLH-DSA-SHAKE-128s` table |
| C-9 | Reference SLH-DSA-SHAKE-256s sign median 2446835.940 µs; verify median 3350.383 µs | `scripts/outputs/benchmark_ref.log`, `parameter_set: SLH-DSA-SHAKE-256s` table |
| C-10 | liboqs ML-DSA-65 sign median 131.387 µs; verify median 57.927 µs | `scripts/outputs/benchmark_liboqs.log`, `parameter_set: ML-DSA-65` table |
| C-11 | liboqs ML-DSA-87 sign median 161.958 µs; verify median 82.834 µs | `scripts/outputs/benchmark_liboqs.log`, `parameter_set: ML-DSA-87` table |
| C-12 | liboqs SLH-DSA-SHAKE-128s sign median 1131649.648 µs; verify median 1031.999 µs | `scripts/outputs/benchmark_liboqs.log`, `parameter_set: SLH-DSA-SHAKE-128s` table |
| C-13 | liboqs SLH-DSA-SHAKE-256s sign median 1791408.406 µs; verify median 2460.253 µs | `scripts/outputs/benchmark_liboqs.log`, `parameter_set: SLH-DSA-SHAKE-256s` table |

## KAT claims

| # | Claim | Evidence |
|---|---|---|
| C-14 | liboqs ML-DSA-65 single and `--all` KAT hashes match `kats.json` | `scripts/outputs/kat_check.log` — `PASS: liboqs ML-DSA-65 single KAT hash matches kats.json` and `--all` |
| C-15 | liboqs ML-DSA-87 single and `--all` KAT hashes match `kats.json` | `scripts/outputs/kat_check.log` — same PASS lines for ML-DSA-87 |
| C-16 | Reference PQCgenKAT count=0 blocks for ML-DSA-65/87 are byte-identical to the liboqs single KAT outputs | `scripts/outputs/kat_check.log` — `PASS: reference ML-DSA-65/87 count=0 block byte-identical to liboqs single KAT` |
| C-17 | Reference PQCgenKAT count=0 blocks for SLH-DSA-SHAKE-128s/256s are byte-identical to the liboqs single KAT outputs | `scripts/outputs/kat_check.log` — `PASS: reference SLH-DSA-SHAKE-128s/256s count=0 block byte-identical to liboqs single KAT`. The liboqs single KATs for SLH-DSA are produced by the pack's `kat_slh` harness (`scripts/kat_slh.c`), which replicates upstream `kat_sig`'s procedure exactly; upstream `kat_sig` 0.16.0 cannot generate SLH-DSA KATs (its `combine_message_signature()` has no SLH-DSA branch — verified 2026-12-12). |
| C-18 | liboqs 0.16.0 ships no `kats.json` entry for SLH-DSA and its `test_kat.py` has no SLH-DSA coverage | Verified 2026-12-12 against `vendor/liboqs/tests/KATs/sig/kats.json` (key list has no SLH-DSA keys) and `vendor/liboqs/tests/test_kat.py:29-31`, which explicitly skips identifiers containing `SLH_DSA` (`pytest.skip('slhdsa not enabled for KATs')`, ACVP vectors instead) — the zero count for a hyphenated `SLH-DSA` grep follows from that skip, not from an absence of the identifier. Recorded in `scripts/outputs/kat_check.log` as `note:` lines. Consequence: C-17, not a hash comparison, is the SLH-DSA KAT verification. |

## Drill claims

| # | Claim | Evidence |
|---|---|---|
| C-19 | Manifest v1 (version 1, signed by key A) verifies under key A | `scripts/outputs/drill.log` — `check: v1 signature verifies under key A  PASS`; `scripts/outputs/drill-manifest-v1.json` |
| C-20 | Manifest v2 (version 2, chained to v1, signed by key B) verifies under key B | `scripts/outputs/drill.log` — `check: v2 signature verifies under key B  PASS`; `scripts/outputs/drill-manifest-v2.json`; chain field `prev_manifest_sha256` equals SHA-256 of v1 bytes |
| C-21 | v1 is rejected by the fixture revocation-policy comparison after key A is added to the fixture revocation set, although its signature still verifies cryptographically | `scripts/outputs/drill.log` — `check: v1 crypto still verifies under revoked key A (expected)  PASS` and `check: v1 rejected by revocation policy (signer key-A revoked)  PASS` |
| C-22 | Replaying v1 after v2 is published is rejected by the fixture version comparison (version 1 < 2) | `scripts/outputs/drill.log` — `check: v1 replay rejected (version 1 < current 2)  PASS` |
| C-23 | A tampered v2 (one artifact digest flipped) fails signature verification | `scripts/outputs/drill.log` — `check: tampered v2 fails signature verification  PASS` |
| C-24 | A v2 with a broken prev-hash chain fails the fixture chain comparison | `scripts/outputs/drill.log` — `check: v2 with broken prev-hash chain fails chain check  PASS` |
| C-25 | v2 fails verification under the wrong public key (key A) | `scripts/outputs/drill.log` — `check: v2 fails verification under the wrong public key (key A)  PASS` |
| C-26 | All drill checks pass (12 PASS, 0 FAIL) | `scripts/outputs/drill.log` — final line `drill: ALL CHECKS PASSED`. The 12 checks are: v1 verifies under key A; rotation key differs from compromised key; v2 verifies under key B; v1 crypto still verifies under revoked key A (expected); v1 rejected by revocation policy; v1 replay rejected; tampered v2 fails signature verification; v2 with broken prev-hash chain fails chain check; v2 fails under the wrong public key; v2 `prev_manifest_sha256` equals SHA-256 of v1; versions increment by exactly 1; artifact digests unchanged across rotation. |

## Postfiatd grounding claims (pinned commit `0085a1ff…`)

| # | Claim | Evidence |
|---|---|---|
| C-27 | Testnet releases are published unsigned via `gh release create` | postfiatd `.github/workflows/testnet-build.yml:27` (release job), `:70` (`gh release create`); no sign/digest/checksum step in any workflow (grep count 0 across `build.yml`, `mainnet-build.yml`, `testnet-build.yml`) |
| C-28 | Docker images are published as `agtipft/postfiatd:testnet-{light,medium,full}-$VERSION` | postfiatd `.github/workflows/build.yml:18-19` (registry `docker.io`, image `agtipft/postfiatd`), `:28` (matrix `light, medium, full`), `:71-77` (versioned + latest tag construction), `:86-94` (build and push); invoked for testnet by `.github/workflows/testnet-build.yml:21-25` (`network: testnet`). |
| C-29 | Version is extracted from `BuildInfo.cpp:39` (`versionString = "1.0.9"`) | postfiatd `.github/workflows/testnet-build.yml:38`; `src/libxrpl/protocol/BuildInfo.cpp:39` |
| C-30 | Transaction signing is classical only (ed25519 / secp256k1) | postfiatd `src/libxrpl/protocol/PublicKey.cpp:229,232` (key-encoding classification: `0xED` → ed25519, `0x02`/`0x03` → secp256k1); signing path `src/libxrpl/protocol/STTx.cpp:237-244` (`STTx::sign` → `ripple::sign`) and `src/libxrpl/protocol/SecretKey.cpp:256-275` (`sign` dispatch: ed25519 `:263-266`, secp256k1 `:269-275`). |
| C-31 | `mainnet-build.yml` (26 lines) has no release job | postfiatd `.github/workflows/mainnet-build.yml` |

## Reproducibility claims

| # | Claim | Evidence |
|---|---|---|
| C-32 | The two retained local `--verify-digests` runs verify committed and regenerated deterministic outputs against the committed digest manifest and reach `ALL HARNESSES PASSED`; clean-clone reproduction is documented but not independently evidenced by these transcripts | `scripts/outputs/SHA256SUMS`; transcripts `run_all_run2.log` / `run_all_run3.log` (committed-digest check, fresh-digest check, structural checks, negative test, final PASS) and `two-run-comparison.txt`; procedure in `fresh-clone-repro.md` |
| C-33 | A tampered deterministic output fails digest verification | `run_all.sh --verify-digests` negative test (see the `run_all_run*.log` transcripts); `scripts/outputs/SHA256SUMS` |
