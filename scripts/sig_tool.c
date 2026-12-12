/* sig_tool.c - deterministic release-signing CLI for the compromise drill.
 *
 * Built against the pq-crystals dilithium reference (ML-DSA-65,
 * -DDILITHIUM_MODE=3) with det_randombytes.c in place of the reference
 * randombytes.c, so every operation is deterministic given its --seed:
 * each process starts the fixed-seed SHA-256 counter DRBG at zero.
 *
 *   sig_tool keygen --seed <64 hex> --pk <file> --sk <file>
 *   sig_tool sign   --seed <64 hex> --sk <file> --in <file> --sig <file>
 *   sig_tool verify --pk <file> --in <file> --sig <file>
 *
 * Keygen and signing are deterministic for a fixed seed; verification
 * draws no randomness. The --seed is a test-only public seed (never a
 * production key). Prints full SHA-256 digests of every artifact it
 * writes or checks, so drill logs are digest-verifiable.
 *
 * SPDX-License-Identifier: MIT
 */
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <openssl/sha.h>

#include "sign.h"

#if DILITHIUM_MODE != 3
#error "sig_tool is built for ML-DSA-65 (DILITHIUM_MODE=3)"
#endif

static void
print_sha256(const char *label, const uint8_t *buf, size_t len)
{
    uint8_t digest[SHA256_DIGEST_LENGTH];
    size_t i;
    SHA256(buf, len, digest);
    printf("%s sha256 = ", label);
    for (i = 0; i < SHA256_DIGEST_LENGTH; i++)
        printf("%02x", digest[i]);
    printf("\n");
}

static uint8_t *
read_file(const char *path, size_t *len_out)
{
    FILE *f = fopen(path, "rb");
    uint8_t *buf;
    size_t len, n;

    if (f == NULL) {
        fprintf(stderr, "FATAL: cannot open %s\n", path);
        exit(1);
    }
    fseek(f, 0, SEEK_END);
    len = (size_t)ftell(f);
    fseek(f, 0, SEEK_SET);
    buf = malloc(len > 0 ? len : 1);
    if (buf == NULL) {
        fprintf(stderr, "FATAL: malloc failed\n");
        exit(1);
    }
    n = fread(buf, 1, len, f);
    fclose(f);
    if (n != len) {
        fprintf(stderr, "FATAL: short read on %s\n", path);
        exit(1);
    }
    *len_out = len;
    return buf;
}

static void
write_file(const char *path, const uint8_t *buf, size_t len)
{
    FILE *f = fopen(path, "wb");
    if (f == NULL) {
        fprintf(stderr, "FATAL: cannot open %s for writing\n", path);
        exit(1);
    }
    if (len > 0 && fwrite(buf, 1, len, f) != len) {
        fprintf(stderr, "FATAL: short write on %s\n", path);
        exit(1);
    }
    fclose(f);
}

static const char *
opt(int argc, char **argv, const char *name)
{
    int i;
    for (i = 2; i + 1 < argc; i++) {
        if (strcmp(argv[i], name) == 0)
            return argv[i + 1];
    }
    fprintf(stderr, "FATAL: missing option %s\n", name);
    exit(1);
}

int
main(int argc, char **argv)
{
    const char *cmd;
    uint8_t pk[CRYPTO_PUBLICKEYBYTES];
    uint8_t sk[CRYPTO_SECRETKEYBYTES];
    uint8_t sig[CRYPTO_BYTES];

    if (argc < 2) {
        fprintf(stderr, "usage: sig_tool {keygen|sign|verify} [options]\n");
        return 2;
    }
    cmd = argv[1];
    printf("tool: sig_tool (ML-DSA-65, dilithium reference, deterministic)\n");
    printf("commit: %s\n", DILITHIUM_COMMIT);

    if (strcmp(cmd, "keygen") == 0) {
        const char *seed = opt(argc, argv, "--seed");
        const char *pk_path = opt(argc, argv, "--pk");
        const char *sk_path = opt(argc, argv, "--sk");
        if (strlen(seed) != 64) {
            fprintf(stderr, "FATAL: --seed must be 64 hex characters\n");
            return 1;
        }
        setenv("DET_SEED_HEX", seed, 1);
        if (crypto_sign_keypair(pk, sk) != 0) {
            fprintf(stderr, "FATAL: keypair failed\n");
            return 1;
        }
        write_file(pk_path, pk, CRYPTO_PUBLICKEYBYTES);
        write_file(sk_path, sk, CRYPTO_SECRETKEYBYTES);
        printf("keygen: OK\n");
        printf("sizes_bytes: public_key=%d secret_key=%d\n",
               CRYPTO_PUBLICKEYBYTES, CRYPTO_SECRETKEYBYTES);
        print_sha256("public_key", pk, CRYPTO_PUBLICKEYBYTES);
        print_sha256("secret_key", sk, CRYPTO_SECRETKEYBYTES);
        return 0;
    }

    if (strcmp(cmd, "sign") == 0) {
        const char *seed = opt(argc, argv, "--seed");
        const char *sk_path = opt(argc, argv, "--sk");
        const char *in_path = opt(argc, argv, "--in");
        const char *sig_path = opt(argc, argv, "--sig");
        size_t sk_len, msg_len, siglen = 0;
        uint8_t *sk_buf, *msg;
        if (strlen(seed) != 64) {
            fprintf(stderr, "FATAL: --seed must be 64 hex characters\n");
            return 1;
        }
        setenv("DET_SEED_HEX", seed, 1);
        sk_buf = read_file(sk_path, &sk_len);
        if (sk_len != CRYPTO_SECRETKEYBYTES) {
            fprintf(stderr, "FATAL: secret key wrong length %zu\n", sk_len);
            return 1;
        }
        memcpy(sk, sk_buf, CRYPTO_SECRETKEYBYTES);
        free(sk_buf);
        msg = read_file(in_path, &msg_len);
        if (crypto_sign_signature(sig, &siglen, msg, msg_len, NULL, 0,
                                  sk) != 0) {
            fprintf(stderr, "FATAL: sign failed\n");
            return 1;
        }
        free(msg);
        if (siglen != CRYPTO_BYTES) {
            fprintf(stderr, "FATAL: unexpected signature length %zu\n",
                    siglen);
            return 1;
        }
        write_file(sig_path, sig, siglen);
        printf("sign: OK\n");
        printf("signature_bytes: %zu\n", siglen);
        print_sha256("signature", sig, siglen);
        return 0;
    }

    if (strcmp(cmd, "verify") == 0) {
        const char *pk_path = opt(argc, argv, "--pk");
        const char *in_path = opt(argc, argv, "--in");
        const char *sig_path = opt(argc, argv, "--sig");
        size_t pk_len, msg_len, sig_len;
        uint8_t *pk_buf, *msg, *sig_buf;
        int rc;
        pk_buf = read_file(pk_path, &pk_len);
        if (pk_len != CRYPTO_PUBLICKEYBYTES) {
            fprintf(stderr, "FATAL: public key wrong length %zu\n", pk_len);
            return 1;
        }
        memcpy(pk, pk_buf, CRYPTO_PUBLICKEYBYTES);
        free(pk_buf);
        msg = read_file(in_path, &msg_len);
        sig_buf = read_file(sig_path, &sig_len);
        if (sig_len != CRYPTO_BYTES) {
            fprintf(stderr, "FATAL: signature wrong length %zu\n", sig_len);
            return 1;
        }
        memcpy(sig, sig_buf, CRYPTO_BYTES);
        free(sig_buf);
        rc = crypto_sign_verify(sig, sig_len, msg, msg_len, NULL, 0, pk);
        free(msg);
        print_sha256("signature", sig, sig_len);
        if (rc != 0) {
            printf("verify: FAIL\n");
            return 1;
        }
        printf("verify: OK\n");
        return 0;
    }

    fprintf(stderr, "FATAL: unknown command %s\n", cmd);
    return 2;
}
