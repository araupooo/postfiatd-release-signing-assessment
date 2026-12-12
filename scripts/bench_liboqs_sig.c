/* bench_liboqs_sig.c - fixed-iteration benchmark of liboqs signature
 * schemes (the maintained integration/prototyping library): ML-DSA-65,
 * ML-DSA-87, SLH-DSA-SHAKE-128s, SLH-DSA-SHAKE-256s.
 *
 * Upstream states liboqs is not recommended for production or
 * sensitive data (README.md: "WE DO NOT CURRENTLY RECOMMEND RELYING
 * ON THIS LIBRARY IN A PRODUCTION ENVIRONMENT"); production readiness
 * is unresolved -- liboqs is measured here as an integration library,
 * not a production approval.
 *
 * Iteration counts are 200 keypair / 200 sign / 500 verify for ML-DSA
 * and 50 keypair / 50 sign / 200 verify for SLH-DSA: SLH-DSA signing
 * is orders of magnitude slower than ML-DSA, and 50 samples still give
 * a stable median. The counts are printed per algorithm in the log.
 * Timings are machine-specific and are NOT expected to be byte-identical
 * across runs.
 *
 * liboqs algorithm names (0.16.0): the FIPS 205 display name
 * ("SLH-DSA-SHAKE-128s") is NOT the liboqs identifier. liboqs 0.16.0
 * registers SLH-DSA as SLH_DSA_PURE_SHAKE_128S /
 * SLH_DSA_PURE_SHAKE_256S (underscores; the hyphenated form arrived
 * in 0.17). Verified 2026-12-12 by enumerating
 * OQS_SIG_alg_identifier() against the pinned build (221 SIG algs);
 * OQS_SIG_new("SLH-DSA-SHAKE-128s") returns NULL. bench_sig() therefore
 * takes the display name (printed as parameter_set, kept identical to
 * the reference logs) and the liboqs identifier separately.
 *
 * SPDX-License-Identifier: MIT
 */
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <oqs/oqs.h>

#include "bench_common.h"

#define N_ML_KEYPAIR 200
#define N_ML_SIGN 200
#define N_ML_VERIFY 500
#define N_SLH_KEYPAIR 50
#define N_SLH_SIGN 50
#define N_SLH_VERIFY 200
#define MSG_LEN 64

static uint64_t t1[N_ML_KEYPAIR];
static uint64_t t2[N_ML_SIGN];
static uint64_t t3[N_ML_VERIFY];

static void
die(const char *what)
{
    fprintf(stderr, "FATAL: %s\n", what);
    exit(1);
}

static void
bench_sig(const char *display_name, const char *oqs_name,
          size_t n_keypair, size_t n_sign, size_t n_verify)
{
    OQS_SIG *sig = OQS_SIG_new(oqs_name);
    uint8_t *pk, *sk, *signature, msg[MSG_LEN];
    size_t siglen = 0;
    size_t i;
    uint64_t t0;

    if (sig == NULL)
        die("OQS_SIG_new failed (algorithm not enabled?)");
    memset(msg, 0xA5, sizeof(msg));
    pk = malloc(sig->length_public_key);
    sk = malloc(sig->length_secret_key);
    signature = malloc(sig->length_signature);
    if (!pk || !sk || !signature)
        die("malloc failed");

    printf("parameter_set: %s\n", display_name);
    printf("iterations: keypair=%zu sign=%zu verify=%zu\n",
           n_keypair, n_sign, n_verify);
    printf("sizes_bytes: public_key=%zu secret_key=%zu signature=%zu\n",
           sig->length_public_key, sig->length_secret_key,
           sig->length_signature);
    if (OQS_SIG_keypair(sig, pk, sk) != OQS_SUCCESS)
        die("keypair failed");
    if (OQS_SIG_sign(sig, signature, &siglen, msg, MSG_LEN, sk) !=
        OQS_SUCCESS)
        die("sign failed");
    if (siglen != sig->length_signature)
        die("unexpected signature length");
    if (OQS_SIG_verify(sig, msg, MSG_LEN, signature, siglen, pk) !=
        OQS_SUCCESS)
        die("verify failed (round-trip)");
    printf("round_trip: OK\n");

    for (i = 0; i < n_keypair; i++) {
        t0 = bench_now_ns();
        if (OQS_SIG_keypair(sig, pk, sk) != OQS_SUCCESS)
            die("keypair failed in loop");
        t1[i] = bench_now_ns() - t0;
    }
    for (i = 0; i < n_sign; i++) {
        t0 = bench_now_ns();
        if (OQS_SIG_sign(sig, signature, &siglen, msg, MSG_LEN, sk) !=
            OQS_SUCCESS)
            die("sign failed in loop");
        t2[i] = bench_now_ns() - t0;
    }
    for (i = 0; i < n_verify; i++) {
        t0 = bench_now_ns();
        if (OQS_SIG_verify(sig, msg, MSG_LEN, signature, siglen, pk) !=
            OQS_SUCCESS)
            die("verify failed in loop");
        t3[i] = bench_now_ns() - t0;
    }

    bench_print_table_header();
    bench_print_row("keypair", t1, n_keypair);
    bench_print_row("sign", t2, n_sign);
    bench_print_row("verify", t3, n_verify);

    free(pk);
    free(sk);
    free(signature);
    OQS_SIG_free(sig);
}

int
main(void)
{
    OQS_init();
    printf("implementation: liboqs %s\n", OQS_VERSION_TEXT);
    printf("commit: %s\n", LIBOQS_COMMIT);
    printf("message_len: %d\n", MSG_LEN);

    bench_sig("ML-DSA-65", "ML-DSA-65", N_ML_KEYPAIR, N_ML_SIGN,
              N_ML_VERIFY);
    bench_sig("ML-DSA-87", "ML-DSA-87", N_ML_KEYPAIR, N_ML_SIGN,
              N_ML_VERIFY);
    bench_sig("SLH-DSA-SHAKE-128s", "SLH_DSA_PURE_SHAKE_128S",
              N_SLH_KEYPAIR, N_SLH_SIGN, N_SLH_VERIFY);
    bench_sig("SLH-DSA-SHAKE-256s", "SLH_DSA_PURE_SHAKE_256S",
              N_SLH_KEYPAIR, N_SLH_SIGN, N_SLH_VERIFY);

    printf("status: PASS\n");
    OQS_destroy();
    return 0;
}
