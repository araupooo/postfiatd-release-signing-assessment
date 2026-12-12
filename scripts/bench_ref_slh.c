/* bench_ref_slh.c - fixed-iteration benchmark of the sphincsplus
 * (SLH-DSA) reference implementation, one parameter set per build.
 *
 * Compile with -DPARAMS=sphincs-shake-128s (SLH-DSA-SHAKE-128s) or
 * -DPARAMS=sphincs-shake-256s (SLH-DSA-SHAKE-256s), plus
 * -DSLH_PARAM_NAME='"SLH-DSA-SHAKE-128s"' (or 256s) and
 * -DSPX_COMMIT='"<pinned commit>"'.
 * Signing is randomised: the pinned ref sign.c draws fresh randomness
 * via ref randombytes.c (/dev/urandom) on every sign (FIPS 205
 * randomised signing; the deterministic variant is
 * crypto_sign_signature_derand, not used here). The message is a fixed
 * 64-byte buffer. Timings are machine-specific and are NOT expected to
 * be byte-identical across runs. Iteration counts are smaller than the
 * ML-DSA harness because SLH-DSA signing is orders of magnitude slower
 * (reference SLH-DSA-SHAKE-128s signing measured ~1.6 s per signature
 * on the build machine, vs ~0.9 ms for ML-DSA-65); 50 samples still
 * give a stable median, and the counts are printed in the log.
 *
 * SPDX-License-Identifier: MIT
 */
#include <stddef.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "bench_common.h"
#include "api.h"

#define N_KEYPAIR 50
#define N_SIGN 50
#define N_VERIFY 200
#define MSG_LEN 64

#ifndef SLH_PARAM_NAME
#error "SLH_PARAM_NAME must be defined (e.g. \"SLH-DSA-SHAKE-128s\")"
#endif
#ifndef SPX_COMMIT
#error "SPX_COMMIT must be defined"
#endif

#define str_(s) #s
#define xstr_(s) str_(s)

static uint64_t t_keypair[N_KEYPAIR];
static uint64_t t_sign[N_SIGN];
static uint64_t t_verify[N_VERIFY];

int
main(void)
{
    uint8_t pk[CRYPTO_PUBLICKEYBYTES];
    uint8_t sk[CRYPTO_SECRETKEYBYTES];
    uint8_t sig[CRYPTO_BYTES];
    uint8_t msg[MSG_LEN];
    size_t siglen = 0;
    size_t i;
    uint64_t t0;

    memset(msg, 0xA5, sizeof(msg));

    printf("implementation: sphincs/sphincsplus reference "
           "(PARAMS=%s)\n",
           xstr_(PARAMS));
    printf("parameter_set: %s\n", SLH_PARAM_NAME);
    printf("commit: %s\n", SPX_COMMIT);
    printf("iterations: keypair=%d sign=%d verify=%d message_len=%d\n",
           N_KEYPAIR, N_SIGN, N_VERIFY, MSG_LEN);
    printf("sizes_bytes: public_key=%d secret_key=%d signature=%d\n",
           CRYPTO_PUBLICKEYBYTES, CRYPTO_SECRETKEYBYTES, CRYPTO_BYTES);

    if (crypto_sign_keypair(pk, sk) != 0) {
        fprintf(stderr, "FATAL: keypair failed\n");
        return 1;
    }
    if (crypto_sign_signature(sig, &siglen, msg, MSG_LEN, NULL, 0, sk) != 0) {
        fprintf(stderr, "FATAL: sign failed\n");
        return 1;
    }
    if (siglen != CRYPTO_BYTES) {
        fprintf(stderr, "FATAL: unexpected signature length %zu\n", siglen);
        return 1;
    }
    if (crypto_sign_verify(sig, siglen, msg, MSG_LEN, NULL, 0, pk) != 0) {
        fprintf(stderr, "FATAL: verify failed (round-trip)\n");
        return 1;
    }
    printf("round_trip: OK\n");

    for (i = 0; i < N_KEYPAIR; i++) {
        t0 = bench_now_ns();
        if (crypto_sign_keypair(pk, sk) != 0) {
            fprintf(stderr, "FATAL: keypair failed at iteration %zu\n", i);
            return 1;
        }
        t_keypair[i] = bench_now_ns() - t0;
    }
    for (i = 0; i < N_SIGN; i++) {
        t0 = bench_now_ns();
        if (crypto_sign_signature(sig, &siglen, msg, MSG_LEN, NULL, 0, sk) !=
            0) {
            fprintf(stderr, "FATAL: sign failed at iteration %zu\n", i);
            return 1;
        }
        t_sign[i] = bench_now_ns() - t0;
    }
    for (i = 0; i < N_VERIFY; i++) {
        t0 = bench_now_ns();
        if (crypto_sign_verify(sig, siglen, msg, MSG_LEN, NULL, 0, pk) != 0) {
            fprintf(stderr, "FATAL: verify failed at iteration %zu\n", i);
            return 1;
        }
        t_verify[i] = bench_now_ns() - t0;
    }

    bench_print_table_header();
    bench_print_row("keypair", t_keypair, N_KEYPAIR);
    bench_print_row("sign", t_sign, N_SIGN);
    bench_print_row("verify", t_verify, N_VERIFY);
    printf("status: PASS\n");
    return 0;
}
