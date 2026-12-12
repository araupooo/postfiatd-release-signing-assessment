# Post-Quantum Release-Signing Assessment for postfiatd

**Scope.** Measurements and procedures for post-quantum release
signing for postfiatd: ML-DSA-65/87 (FIPS 204) compared with
SLH-DSA-SHAKE-128s/256s (FIPS 205), measured on the reference
implementations and liboqs 0.16.0, with a rotation/revocation drill
fixture. Release artifacts are binaries, manifests, and update
metadata.

**Pinned sources.**

| Source | Pin |
|---|---|
| postfiatd | commit `0085a1ff885d6a446369cf73a4430f75af22be55` |
| pq-crystals/dilithium (ML-DSA reference) | commit `d35ba3fe5449bee3e6d43e1f296c3ca818bd36be` |
| open-quantum-safe/liboqs | tag 0.16.0, commit `5a1a854b0dc9f2141bdc771c555ee60c37950183` |
| sphincs/sphincsplus (SLH-DSA reference) | branch `bas/fips205`, commit `ef36d20ff3588324ad69f844507b8217f008f35a` |
| NIST FIPS 204 (ML-DSA) | fetched 2026-12-12; SHA-256 `57239b9f84c03227eda3ca0991204dc7764c79af9ce2e6824eda774918d46b6b` |
| NIST FIPS 205 (SLH-DSA) | fetched 2026-12-12; SHA-256 `8ef34228276f3386d23cb0da8c14592b8cfb0db3358016bba64df7a004f8d13d` |

**Reproduction.** `(cd scripts && sh run_all.sh --verify-digests)`
(see `fresh-clone-repro.md`; the two retained local verification
transcripts `scripts/outputs/run_all_run2.log` and
`run_all_run3.log` end in `ALL HARNESSES PASSED`). All numbers in
this report are taken from the committed logs in
`scripts/outputs/`; the deterministic logs are digest-pinned in
`scripts/outputs/SHA256SUMS`.

## 1. Current state of postfiatd releases (findings F-1–F-4)

**F-1 — Testnet releases are published unsigned.** The testnet
workflow (`.github/workflows/testnet-build.yml:21-25`) invokes the
reusable build workflow (`build.yml`, `network: testnet`), which
builds and pushes Docker images
`agtipft/postfiatd:testnet-{light,medium,full}-$VERSION`
(`build.yml:18-19` registry/image, `:28` matrix, `:71-77` tags,
`:86-94` build and push). The release job (`testnet-build.yml:27`)
then creates a GitHub release with `gh release create` (`:70`). The
version is extracted from `src/libxrpl/protocol/BuildInfo.cpp:39`
(`versionString = "1.0.9"`) at `testnet-build.yml:38`, and the release
notes are auto-generated (`:54`). No step signs the release, the
binaries, or the images.

**F-2 — No checksum, digest, or signature step exists in any release
workflow.** A case-insensitive search for `sign|digest|sha256|checksum`
across `build.yml`, `mainnet-build.yml`, and `testnet-build.yml` returns
zero matches. The image build (`build.yml:80,86,92`) logs in and pushes
with `push: true`, but nothing records a digest for the release.

**F-3 — Release artifacts are identified by version tag only.** Images
are tagged `testnet-{light,medium,full}-$VERSION` and the release is
named by tag. A consumer has no signed manifest binding the tag to the
artifact bytes, so a substituted artifact under the same tag is
undetectable from the release page alone.

**F-4 — Transaction signing is classical only; no release-signing
format exists.** `src/libxrpl/protocol/PublicKey.cpp:229,232`
returns `KeyType::ed25519` / `KeyType::secp256k1` only, and the
signing path (`src/libxrpl/protocol/STTx.cpp:237-244`,
`src/libxrpl/protocol/SecretKey.cpp:256-275`) dispatches to ed25519
(`:263-266`) or secp256k1 (`:269-275`) only. Nothing in the pinned
tree signs release artifacts. The `mainnet-build.yml` workflow (26
lines) has no release job.

## 2. Comparison matrix

Sizes are from FIPS 204 Table 2 / FIPS 205 Table 2 and were confirmed
byte-for-byte by both the reference implementations and liboqs (see
`sizes_table.txt`; all measured sizes match the FIPS tables).

| Parameter set | Category | Public key (bytes) | Secret key (bytes) | Signature (bytes) |
|---|---:|---:|---:|---:|
| ML-DSA-65 | 3 | 1,952 | 4,032 | 3,309 |
| ML-DSA-87 | 5 | 2,592 | 4,896 | 4,627 |
| SLH-DSA-SHAKE-128s | 1 | 32 | 64 | 7,856 |
| SLH-DSA-SHAKE-256s | 5 | 64 | 128 | 29,792 |

Measured medians on the build machine (AMD EPYC 9D25, 4 vCPU, AVX2;
`cc` 13.3.0, `-O3`; 64-byte message; reference implementations, hedged /
randomised signing):

| Parameter set | Keypair median (µs) | Sign median (µs) | Verify median (µs) |
|---|---:|---:|---:|
| ML-DSA-65 | 247.892 | 837.236 | 223.816 |
| ML-DSA-87 | 346.995 | 940.606 | 362.319 |
| SLH-DSA-SHAKE-128s | 216505.957 | 1632668.344 | 1593.366 |
| SLH-DSA-SHAKE-256s | 208600.413 | 2446835.940 | 3350.383 |

liboqs 0.16.0 medians (same machine, same message):

| Parameter set | Keypair median (µs) | Sign median (µs) | Verify median (µs) |
|---|---:|---:|---:|
| ML-DSA-65 | 57.417 | 131.387 | 57.927 |
| ML-DSA-87 | 82.824 | 161.958 | 82.834 |
| SLH-DSA-SHAKE-128s | 146661.711 | 1131649.648 | 1031.999 |
| SLH-DSA-SHAKE-256s | 142086.635 | 1791408.406 | 2460.253 |

Full distributions (min / mean / median / p95 / max) are in
`scripts/outputs/benchmark_ref.log` and
`scripts/outputs/benchmark_liboqs.log`. Iteration counts: ML-DSA
500 keypair / 500 sign / 1000 verify (reference) and 200 / 200 / 500
(liboqs); SLH-DSA 50 / 50 / 200 in both harnesses.

**F-5 — ML-DSA-65 signatures are less than half the size of
SLH-DSA-SHAKE-128s signatures (3,309 vs 7,856 bytes), while SLH-DSA
public keys are tiny (32 vs 1,952 bytes).** For release manifests,
signature size dominates (the manifest carries one signature per
release; the public key is distributed once). At category 5 the gap
widens: ML-DSA-87 signs in 4,627 bytes; SLH-DSA-SHAKE-256s needs
29,792.

**F-6 — Reference SLH-DSA signing is roughly 1950x
slower than ML-DSA-65 signing on this machine (median
1632668.344 µs vs 837.236 µs).** The gap is
implementation, not algorithm alone: the sphincsplus reference uses the
portable Keccak (fips202.c) with no AVX2 path, while liboqs's SHAKE
(XKCP, AVX2) closes much of the gap — compare the liboqs SLH-DSA
medians above. SLH-DSA-SHAKE-128s verification medians are
1593.366 µs (reference) and 1031.999 µs (liboqs).

**F-7 — liboqs 0.16.0 is an integration library, not a production
approval.** Its README states it does not currently recommend relying
on the library in a production environment. It is measured here as the
maintained integration path (one API for all four algorithms, KAT
vectors, active maintenance), not as an endorsement for production
use. The reference implementations are the standard-conformance
baseline.

**F-8 — liboqs 0.16.0 ships no KAT reference hashes for SLH-DSA.**
`tests/KATs/sig/kats.json` has no SLH-DSA entries and its `test_kat.py`
has no SLH-DSA coverage (verified 2026-12-12). Upstream `kat_sig`
cannot generate SLH-DSA KATs at all in 0.16.0 — its
`combine_message_signature()` has no SLH-DSA branch (verified
2026-12-12) — so the liboqs single KAT outputs for SLH-DSA in this
pack come from the pack's own `kat_slh` harness (`scripts/kat_slh.c`),
which replicates `kat_sig`'s procedure exactly with `sm = signature
|| msg`. The KAT verification for SLH-DSA is therefore the
cross-implementation check (reference PQCgenKAT count=0 block
byte-identical to the liboqs single KAT output), not a hash
comparison against a shipped expectation. For ML-DSA-65/87 both checks
pass: the liboqs single and `--all` KAT hashes match `kats.json`,
and the reference count=0 blocks are byte-identical to the liboqs
single outputs. See `kat_check.log`.

## 3. Comparison summary

ML-DSA-65 has the smallest category-3 signature measured (3,309
bytes) and the fastest verification of the four (median 223.816 µs
reference); ML-DSA-87 has the smallest category-5 signature (4,627
bytes). SLH-DSA-SHAKE-128s has the smallest public key (32 bytes)
and its security rests on hash functions alone (no lattice
assumption). Signature-size ratios: SLH-DSA-SHAKE-128s signatures
(7,856 bytes, category 1) are 2.37 times the size of ML-DSA-65
signatures (3,309 bytes, category 3); SLH-DSA-SHAKE-256s signatures
(29,792 bytes, category 5) are 6.44 times the size of ML-DSA-87
signatures (4,627 bytes, category 5). SLH-DSA-SHAKE-128s reference
signing is roughly 1950x slower than ML-DSA-65 signing. The
SLH-DSA path is implemented and KAT-verified in this pack (see §6
and `kat_check.log`).

1. **Signature size.** Release manifests carry signatures, not
   public keys. ML-DSA-65's 3,309-byte signature is the smallest
   category-3 option measured, and ML-DSA-87's 4,627 bytes is the
   smallest category-5 option.
2. **Verification speed.** ML-DSA-65 verifies in a median
   223.816 µs (reference) — the fastest of the four measured.
3. **Measured implementations.** Both ML-DSA parameter sets are
   measured in two implementations (pq-crystals reference and
   liboqs 0.16.0), and the reference implementation's deterministic
   signing variant makes the compromise drill reproducible.
4. **SLH-DSA differs in its assumption base.** SLH-DSA's security
   rests on hash functions alone (no lattice assumption). Its
   signature-size ratios against the ML-DSA sets are stated above
   (2.37x at the 128s/ML-DSA-65 pair, 6.44x at the 256s/ML-DSA-87
   pair), and its reference signing is three orders of magnitude
   slower.
5. **Category levels.** Category 3 (ML-DSA-65) matches the
   post-quantum security level of AES-192-class threats. ML-DSA-87
   (category 5) costs ~1.12x the signing time and a ~40% larger
   signature.

## 4. Rollback-protection design (versioned hash-chained manifests)

A release manifest is a JSON document with exactly these fields:

```json
{
  "format": "postfiatd-release-manifest",
  "version": 2,
  "prev_manifest_sha256": "<sha256 of the manifest version 1 bytes>",
  "artifacts": [
    {"name": "postfiatd-1.0.9-linux-amd64.tar.gz",
     "sha256": "<full 64-hex digest>", "bytes": 1234}
  ],
  "signer_key_id": "key-B"
}
```

Rules, checked by the drill on its fixtures (see `drill.log`):

1. **Version monotonicity.** A manifest is accepted only if its
   `version` is exactly one more than the previously accepted
   manifest's version. Replaying an older manifest (version N after
   version N+1 is published) is rejected as a rollback, even though
   its signature is still cryptographically valid.
2. **Hash chain.** `prev_manifest_sha256` must equal the SHA-256 of
   the previous manifest's exact bytes. A manifest with a broken or
   missing chain link is rejected.
3. **Artifact binding.** Every artifact's SHA-256 and byte count are
   inside the signed manifest. Changing one artifact byte causes
   digest/size binding verification to fail (the verifier recomputes
   the artifact digest and byte count and compares them with the
   signed manifest); changing one digest character in the signed
   manifest causes signature verification to fail. Fixture scope: the
   drill records artifact digests and byte counts at manifest
   construction and checks they are unchanged across rotation; it
   does not re-retrieve artifacts or mutate artifact bytes as an
   acceptance test, so digest/size recomputation at acceptance time
   is a verifier step this fixture does not exercise.
4. **Signer binding.** `signer_key_id` is inside the signed manifest.
   The design rule is that a manifest is accepted only if its signer
   is not in the revocation set (see §5) and its signature verifies
   under that signer's public key. Fixture scope: the drill compares
   `signer_key_id` against an in-memory revocation set and selects
   public-key files directly for verification; resolving
   `signer_key_id` through a trusted registry is not exercised.
5. **Key identifiers.** The drill labels its two signers `key-A` and
   `key-B` and records each key's fingerprint as the first 16 hex
   characters of SHA-256(public key) — key-A: `a1e99b4424a1859c`,
   key-B: `132d493ab848f067` (see `drill.log`). The manifest's
   `signer_key_id` field carries the label, and the revocation set
   references the same label. A key id is a label
   for humans and for the revocation set, not a substitute for the
   public key: verification always uses the full public key.
6. **No timestamps.** Manifests carry no wall-clock field, so the
   chain is deterministic and reproducible; ordering comes from the
   version number and the hash chain alone.

The drill (`scripts/drill.py`, log `drill.log`, manifests
`drill-manifest-v1.json` / `drill-manifest-v2.json`) runs the
enumerated fixture checks with ML-DSA-65: v1 signed by key A, then
key A revoked in the fixture's revocation set and rotated to key B,
with v2 (version 2, chained to v1) signed by key B. The manifest
format carries no algorithm field; no SLH-DSA drill run is included
in this pack.

## 5. Compromise drill: actions performed and checks

The drill is a deterministic fixture (`scripts/drill.py`), not a
general stateful verifier. The actions it performs, in order:

1. **Fixture setup.** Key A is generated from a fixed public test
   seed, manifest v1 (version 1, `prev_manifest_sha256` null, signer
   `key-A`) is constructed over the fixture artifacts and signed by
   key A, and the signature is verified under key A.
2. **Revocation comparison.** The fixture constructs the revocation
   set `{key-A}` in memory. v1's signature still verifies
   cryptographically under key A; the policy comparison
   (`signer_key_id` not in the revocation set) rejects v1. Revocation
   is a policy decision, not a cryptographic failure.
3. **Rotation.** Key B is generated from a second fixed public test
   seed, and manifest v2 (version 2, `prev_manifest_sha256` =
   SHA-256 of the v1 bytes, signer `key-B`, same artifact digests)
   is signed by key B and verified under key B.
4. **Twelve checks.** `drill.log` records 12 checks, 12 PASS,
   0 FAIL: v1 verifies under key A; the rotation key differs from
   the compromised key; v2 verifies under key B; v1 still verifies
   cryptographically under revoked key A (expected); v1 is rejected
   by the revocation-policy comparison; v1 replay is rejected by the
   version comparison (1 < 2); a tampered v2 (one artifact-digest
   character changed inside the signed manifest) fails signature
   verification; a v2 with a broken `prev_manifest_sha256` fails the
   chain comparison; v2 fails verification under the wrong public
   key (key A); v2's `prev_manifest_sha256` equals SHA-256 of v1;
   versions increment by exactly 1; artifact digests are unchanged
   across rotation.

Scope limits: compromise detection, authenticated publication of a
revocation or of a replacement public key, persistent
accepted-version state across runs, artifact re-retrieval and
digest/size recomputation at acceptance time, and release
withdrawal are not implemented or exercised by this fixture. The
fixed test seeds exist only to make the drill reproducible.

## 6. What this pack proves (and what it does not)

Proves:

- All four parameter sets produce FIPS-conformant sizes (measured =
  FIPS tables, both implementations).
- liboqs 0.16.0 KAT vectors for ML-DSA-65/87 match the shipped
  `kats.json` expectations (single and `--all`).
- The reference PQCgenKAT count=0 blocks for all four parameter sets
  are byte-identical to the liboqs single KAT outputs (two independent
  implementations agree).
- The twelve deterministic fixture checks pass (`drill.log`:
  12 PASS, 0 FAIL): rotation, revocation-policy comparison, replay
  version comparison, hash-chain comparison, and tamper rejection
  on the fixture manifests.
- The two retained local verification runs (`run_all_run2.log`,
  `run_all_run3.log`, both `sh run_all.sh --verify-digests`) reach
  `ALL HARNESSES PASSED`: committed deterministic outputs verify
  against the digest manifest before regeneration, regenerated
  outputs verify against the same manifest, and a tampered output
  is rejected by the negative test. Clean-clone reproduction is
  documented in `fresh-clone-repro.md`; the retained transcripts
  are local runs and do not by themselves establish fresh-clone
  provenance.

Does not prove:

- Production readiness of liboqs (explicitly not recommended for
  production by its own README).
- Security of any particular key-management or distribution channel
  for the release-signing keys — this pack covers the signing
  algorithm, the manifest format, and the rotation procedure, not key
  custody.
- That the postfiatd release workflow has adopted this design — §1
  documents the current unsigned state; adoption is a separate
  decision.

## 7. Method

- Benchmarks: fixed iteration counts, 64-byte fixed message,
  `clock_gettime(CLOCK_MONOTONIC_RAW)` around each single operation,
  min / mean / median / p95 / max in microseconds. Hedged (ML-DSA)
  and randomised (SLH-DSA) signing, as the references default to.
- KATs: liboqs `kat_sig` (ML-DSA) / pack `kat_slh` (SLH-DSA, upstream
  `kat_sig` 0.16.0 cannot generate SLH-DSA KATs) single + `--all`;
  ML-DSA hashes vs `kats.json`; reference PQCgenKAT generators
  (dilithium `nistkat/`, sphincsplus `ref/`) cross-checked count=0
  byte-for-byte.
- Drill: deterministic ML-DSA-65 via `sig_tool` with fixed public
  test seeds (`a1…a1` for key A, `b2…b2` for key B) and a SHA-256
  counter DRBG (`det_randombytes.c`); every digest in the log is a
  full 64-hex SHA-256.
- Digest policy: `scripts/outputs/SHA256SUMS` is the expected manifest
  for the deterministic logs only (`kat_check.log`, `drill.log`,
  `drill-manifest-v1.json`, `drill-manifest-v2.json`,
  `sizes_table.txt`). `run_all.sh --verify-digests` verifies the
  committed bytes against it before regenerating, verifies the fresh
  outputs against it, and proves a tampered output fails. Timing
  logs and `environment.txt` are machine-specific and are checked
  structurally, never byte-compared.
