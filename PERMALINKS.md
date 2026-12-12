# Permalinks

Pinned postfiatd commit: `0085a1ff885d6a446369cf73a4430f75af22be55`
Postfiatd repository: `https://github.com/postfiatorg/postfiatd`

## Publication (to be filled when the repository exists)

- Pack repository URL: **`<REPO>` — not yet published; fill in the public
  repository URL when it is created.**
- Pack commit: **`<COMMIT>` — not yet published; fill in the immutable
  commit hash when the pack is committed.**
- Landing page URL: **`<REPO>` rendered at
  `https://<owner>.github.io/<repo>/` — fill in when GitHub Pages is
  enabled.**
- CI run URL: **fill in the Actions run URL when the first CI run passes.**

Until those are filled, every `<REPO>` / `<COMMIT>` template in this pack
refers to the publication repository and commit described above. No commit
hash has been invented anywhere in this pack.

## How to use the templates

Replace `<REPO>` with the repository URL (e.g.
`https://github.com/araupooo/postfiatd-release-signing-assessment`)
and `<COMMIT>` with the full 40-character commit hash. A blob permalink
then looks like:

```
<REPO>/blob/<COMMIT>/release-signing-report.md
```

A raw-log permalink looks like:

```
<REPO>/raw/<COMMIT>/scripts/outputs/kat_check.log
```

## Pack-file permalinks (templates)

| File | Blob permalink template |
|---|---|
| `README.md` | `<REPO>/blob/<COMMIT>/README.md` |
| `release-signing-report.md` | `<REPO>/blob/<COMMIT>/release-signing-report.md` |
| `claim-evidence-index.md` | `<REPO>/blob/<COMMIT>/claim-evidence-index.md` |
| `PERMALINKS.md` | `<REPO>/blob/<COMMIT>/PERMALINKS.md` |
| `fresh-clone-repro.md` | `<REPO>/blob/<COMMIT>/fresh-clone-repro.md` |
| `index.html` | `<REPO>/blob/<COMMIT>/index.html` |
| `scripts/Makefile` | `<REPO>/blob/<COMMIT>/scripts/Makefile` |
| `scripts/bench_ref_sig.c` | `<REPO>/blob/<COMMIT>/scripts/bench_ref_sig.c` |
| `scripts/bench_ref_slh.c` | `<REPO>/blob/<COMMIT>/scripts/bench_ref_slh.c` |
| `scripts/bench_liboqs_sig.c` | `<REPO>/blob/<COMMIT>/scripts/bench_liboqs_sig.c` |
| `scripts/bench_common.h` | `<REPO>/blob/<COMMIT>/scripts/bench_common.h` |
| `scripts/det_randombytes.c` | `<REPO>/blob/<COMMIT>/scripts/det_randombytes.c` |
| `scripts/sig_tool.c` | `<REPO>/blob/<COMMIT>/scripts/sig_tool.c` |
| `scripts/kat_check.sh` | `<REPO>/blob/<COMMIT>/scripts/kat_check.sh` |
| `scripts/drill.py` | `<REPO>/blob/<COMMIT>/scripts/drill.py` |
| `scripts/sizes_table.py` | `<REPO>/blob/<COMMIT>/scripts/sizes_table.py` |
| `scripts/run_all.sh` | `<REPO>/blob/<COMMIT>/scripts/run_all.sh` |
| `scripts/outputs/benchmark_ref.log` | `<REPO>/blob/<COMMIT>/scripts/outputs/benchmark_ref.log` |
| `scripts/outputs/benchmark_liboqs.log` | `<REPO>/blob/<COMMIT>/scripts/outputs/benchmark_liboqs.log` |
| `scripts/outputs/kat_check.log` | `<REPO>/blob/<COMMIT>/scripts/outputs/kat_check.log` |
| `scripts/outputs/drill.log` | `<REPO>/blob/<COMMIT>/scripts/outputs/drill.log` |
| `scripts/outputs/drill-manifest-v1.json` | `<REPO>/blob/<COMMIT>/scripts/outputs/drill-manifest-v1.json` |
| `scripts/outputs/drill-manifest-v2.json` | `<REPO>/blob/<COMMIT>/scripts/outputs/drill-manifest-v2.json` |
| `scripts/outputs/sizes_table.txt` | `<REPO>/blob/<COMMIT>/scripts/outputs/sizes_table.txt` |
| `scripts/outputs/SHA256SUMS` | `<REPO>/blob/<COMMIT>/scripts/outputs/SHA256SUMS` |
| `scripts/outputs/environment.txt` | `<REPO>/blob/<COMMIT>/scripts/outputs/environment.txt` |
| `.github/workflows/ci.yml` | `<REPO>/blob/<COMMIT>/.github/workflows/ci.yml` |

Raw-log permalinks use `/raw/` instead of `/blob/` with the same path, e.g.
`<REPO>/raw/<COMMIT>/scripts/outputs/kat_check.log`.

## Postfiatd source permalinks (pinned commit)

Every line range in this pack was checked with `grep -n` against a local
checkout of the pinned commit.

| Claim | Permalink |
|---|---|
| Testnet release job (`testnet-build.yml:27`) | `https://github.com/postfiatorg/postfiatd/blob/0085a1ff885d6a446369cf73a4430f75af22be55/.github/workflows/testnet-build.yml#L27` |
| Version extracted from BuildInfo (`testnet-build.yml:38`; `BuildInfo.cpp:39`) | `https://github.com/postfiatorg/postfiatd/blob/0085a1ff885d6a446369cf73a4430f75af22be55/.github/workflows/testnet-build.yml#L38` / `https://github.com/postfiatorg/postfiatd/blob/0085a1ff885d6a446369cf73a4430f75af22be55/src/libxrpl/protocol/BuildInfo.cpp#L39` |
| Auto-generated release notes (`testnet-build.yml:54`) | `https://github.com/postfiatorg/postfiatd/blob/0085a1ff885d6a446369cf73a4430f75af22be55/.github/workflows/testnet-build.yml#L54` |
| Docker images published as `agtipft/postfiatd:testnet-{light,medium,full}-$VERSION` (registry/image `build.yml:18-19`, matrix `:28`, tags `:71-77`, build/push `:86-94`; testnet invocation `testnet-build.yml:21-25`) | `https://github.com/postfiatorg/postfiatd/blob/0085a1ff885d6a446369cf73a4430f75af22be55/.github/workflows/build.yml#L18-L19` / `https://github.com/postfiatorg/postfiatd/blob/0085a1ff885d6a446369cf73a4430f75af22be55/.github/workflows/build.yml#L28` / `https://github.com/postfiatorg/postfiatd/blob/0085a1ff885d6a446369cf73a4430f75af22be55/.github/workflows/build.yml#L71-L77` / `https://github.com/postfiatorg/postfiatd/blob/0085a1ff885d6a446369cf73a4430f75af22be55/.github/workflows/build.yml#L86-L94` / `https://github.com/postfiatorg/postfiatd/blob/0085a1ff885d6a446369cf73a4430f75af22be55/.github/workflows/testnet-build.yml#L21-L25` |
| `gh release create` (`testnet-build.yml:70`) | `https://github.com/postfiatorg/postfiatd/blob/0085a1ff885d6a446369cf73a4430f75af22be55/.github/workflows/testnet-build.yml#L70` |
| No release job in mainnet workflow (`mainnet-build.yml`, 26 lines) | `https://github.com/postfiatorg/postfiatd/blob/0085a1ff885d6a446369cf73a4430f75af22be55/.github/workflows/mainnet-build.yml` |
| Transaction signing is classical only (key classification `PublicKey.cpp:229,232`; signing path `STTx.cpp:237-244`, `SecretKey.cpp:256-275`) | `https://github.com/postfiatorg/postfiatd/blob/0085a1ff885d6a446369cf73a4430f75af22be55/src/libxrpl/protocol/PublicKey.cpp#L229-L232` / `https://github.com/postfiatorg/postfiatd/blob/0085a1ff885d6a446369cf73a4430f75af22be55/src/libxrpl/protocol/STTx.cpp#L237-L244` / `https://github.com/postfiatorg/postfiatd/blob/0085a1ff885d6a446369cf73a4430f75af22be55/src/libxrpl/protocol/SecretKey.cpp#L256-L275` |

## Primary standards

| Source | URL | Fetched |
|---|---|---|
| NIST FIPS 204 (ML-DSA) | `https://nvlpubs.nist.gov/nistpubs/FIPS/NIST.FIPS.204.pdf` | 2026-12-12; SHA-256 `57239b9f84c03227eda3ca0991204dc7764c79af9ce2e6824eda774918d46b6b` |
| NIST FIPS 205 (SLH-DSA) | `https://nvlpubs.nist.gov/nistpubs/FIPS/NIST.FIPS.205.pdf` | 2026-12-12; SHA-256 `8ef34228276f3386d23cb0da8c14592b8cfb0db3358016bba64df7a004f8d13d` |

## Reference implementations (pinned)

| Source | Pin |
|---|---|
| pq-crystals/dilithium | commit `d35ba3fe5449bee3e6d43e1f296c3ca818bd36be` |
| open-quantum-safe/liboqs | tag 0.16.0, commit `5a1a854b0dc9f2141bdc771c555ee60c37950183` |
| sphincs/sphincsplus | branch `bas/fips205`, commit `ef36d20ff3588324ad69f844507b8217f008f35a` |
