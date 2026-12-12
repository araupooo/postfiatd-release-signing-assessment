/* kat_slh.c - NIST known-answer test generator for SLH-DSA via liboqs.
 *
 * Upstream liboqs 0.16.0's tests/kat_sig CANNOT produce SLH-DSA KATs:
 * its combine_message_signature() has no SLH-DSA branch (verified
 * 2026-12-12 by grep: no SLH/SPHINCS case in the function; the else
 * branch returns OQS_ERROR), so kat_sig fails with
 * "combine_message_signature failed!" for every SLH-DSA algorithm.
 * This harness replicates kat_sig's sig_kat() procedure exactly, with
 * the one missing piece supplied: the NIST KAT signed-message layout
 * sm = signature || msg (the same layout kat_sig uses for ML-DSA).
 *
 * Procedure (identical to kat_sig's sig_kat, tests/kat_sig.c):
 *   - switch OQS_randombytes to the NIST AES-256-CTR DRBG, seeded with
 *     entropy input 0..47;
 *   - per count: draw a 48-byte seed, draw a 33*(count+1)-byte message,
 *     save the DRBG state, re-seed with the drawn seed, keypair, sign,
 *     verify (round-trip), restore the DRBG state;
 *   - print count / seed / mlen / msg / pk / sk / smlen / sm, one
 *     blank line between counts, exactly as kat_sig prints them.
 * With --all, 100 counts are produced (kat_sig's max_kats for non-
 * McEliece algorithms); without it, a single count=0 block.
 *
 * The output is byte-comparable with the sphincsplus reference
 * PQCgenKAT .rsp count=0 block (same DRBG, same message schedule),
 * which is the cross-implementation verification kat_check.sh performs.
 * Only public liboqs API is used (oqs/oqs.h, oqs/rand.h,
 * oqs/rand_nist.h); no upstream test sources are copied.
 *
 * Usage: kat_slh <liboqs-alg-name> [--all]
 *   e.g. kat_slh SLH_DSA_PURE_SHAKE_128S --all
 *
 * SPDX-License-Identifier: MIT
 */
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include <oqs/oqs.h>
#include <oqs/rand.h>
#include <oqs/rand_nist.h>

static void
fprint_bstr(FILE *fp, const char *label, const uint8_t *bytes, size_t len)
{
    size_t i;
    fprintf(fp, "%s", label);
    for (i = 0; i < len; i++) {
        fprintf(fp, "%02X", bytes[i]);
    }
    if (len == 0) {
        fprintf(fp, "00");
    }
    fprintf(fp, "\n");
}

int
main(int argc, char **argv)
{
    const char *method_name;
    int all = 0;
    size_t max_count;
    OQS_SIG *sig = NULL;
    OQS_NIST_DRBG_struct saved_state;
    uint8_t entropy_input[48];
    uint8_t seed[48];
    uint8_t *msg = NULL;
    uint8_t *public_key = NULL;
    uint8_t *secret_key = NULL;
    uint8_t *signature = NULL;
    uint8_t *signed_msg = NULL;
    size_t msg_len = 0;
    size_t signature_len = 0;
    size_t signed_msg_len = 0;
    size_t count;
    size_t i;
    int ret = 1;

    if (argc < 2 || argc > 3 || (argc == 3 && strcmp(argv[2], "--all") != 0)) {
        fprintf(stderr, "Usage: kat_slh <liboqs-alg-name> [--all]\n");
        return 1;
    }
    method_name = argv[1];
    all = (argc == 3);
    max_count = all ? 100 : 1;

    OQS_init();

    sig = OQS_SIG_new(method_name);
    if (sig == NULL) {
        fprintf(stderr, "[kat_slh] %s was not enabled at compile-time.\n",
                method_name);
        goto cleanup;
    }

    /* Switch the global randombytes to the NIST KAT DRBG. */
    OQS_randombytes_custom_algorithm(&OQS_randombytes_nist_kat);
    for (i = 0; i < 48; i++) {
        entropy_input[i] = (uint8_t)i;
    }
    OQS_randombytes_nist_kat_init_256bit(entropy_input, NULL);

    public_key = malloc(sig->length_public_key);
    secret_key = malloc(sig->length_secret_key);
    signature = malloc(sig->length_signature);
    msg = malloc(33 * max_count);
    if (public_key == NULL || secret_key == NULL || signature == NULL ||
        msg == NULL) {
        fprintf(stderr, "[kat_slh] %s ERROR: malloc failed!\n", method_name);
        goto cleanup;
    }

    for (count = 0; count < max_count; ++count) {
        fprintf(stdout, "count = %zu\n", count);
        OQS_randombytes(seed, 48);
        fprint_bstr(stdout, "seed = ", seed, 48);

        msg_len = 33 * (count + 1);
        fprintf(stdout, "mlen = %zu\n", msg_len);

        OQS_randombytes(msg, msg_len);
        fprint_bstr(stdout, "msg = ", msg, msg_len);

        OQS_randombytes_nist_kat_get_state(&saved_state);
        OQS_randombytes_nist_kat_init_256bit(seed, NULL);

        if (OQS_SIG_keypair(sig, public_key, secret_key) != OQS_SUCCESS) {
            fprintf(stderr, "[kat_slh] %s ERROR: OQS_SIG_keypair failed!\n",
                    method_name);
            goto cleanup;
        }
        fprint_bstr(stdout, "pk = ", public_key, sig->length_public_key);
        fprint_bstr(stdout, "sk = ", secret_key, sig->length_secret_key);

        if (OQS_SIG_sign(sig, signature, &signature_len, msg, msg_len,
                         secret_key) != OQS_SUCCESS) {
            fprintf(stderr, "[kat_slh] %s ERROR: OQS_SIG_sign failed!\n",
                    method_name);
            goto cleanup;
        }
        /* NIST KAT signed-message layout: sm = signature || msg. */
        signed_msg_len = signature_len + msg_len;
        signed_msg = malloc(signed_msg_len);
        if (signed_msg == NULL) {
            fprintf(stderr, "[kat_slh] %s ERROR: malloc failed!\n",
                    method_name);
            goto cleanup;
        }
        memcpy(signed_msg, signature, signature_len);
        memcpy(signed_msg + signature_len, msg, msg_len);
        fprintf(stdout, "smlen = %zu\n", signed_msg_len);
        fprint_bstr(stdout, "sm = ", signed_msg, signed_msg_len);
        free(signed_msg);
        signed_msg = NULL;

        if (count != max_count - 1) {
            fprintf(stdout, "\n");
        }

        if (OQS_SIG_verify(sig, msg, msg_len, signature, signature_len,
                           public_key) != OQS_SUCCESS) {
            fprintf(stderr, "[kat_slh] %s ERROR: OQS_SIG_verify failed!\n",
                    method_name);
            goto cleanup;
        }

        OQS_randombytes_nist_kat_set_state(&saved_state);
    }

    ret = 0;

cleanup:
    free(public_key);
    free(secret_key);
    free(signature);
    free(msg);
    free(signed_msg);
    OQS_SIG_free(sig);
    OQS_destroy();
    return ret;
}
