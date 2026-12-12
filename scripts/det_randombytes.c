/* det_randombytes.c - DETERMINISTIC test-only randomness for the harnesses.
 *
 * Implements the `randombytes(out, outlen)` interface used by the
 * pq-crystals / sphincsplus reference implementations, backed by a
 * fixed-seed SHA-256 counter DRBG (counter || seed, hashed,
 * concatenated).
 *
 * The seed is taken from the DET_SEED_HEX environment variable (64 hex
 * characters = 32 bytes) when set; otherwise the fixed default seed
 * 0x00..0x1f is used. Different seeds give different deterministic
 * streams, so distinct test keys can be generated deterministically
 * (e.g. rotation key A vs key B in the compromise drill). Each process
 * starts its counter at zero, so one keypair/sign per process
 * invocation is fully reproducible.
 *
 * WARNING: test-only. Seeds are fixed and public, so output is fully
 * predictable. Never use for production keys. Purpose: make the drill
 * and deterministic harnesses bit-for-bit reproducible, so their logs
 * are digest-verifiable.
 *
 * SPDX-License-Identifier: MIT
 */
#include <stdint.h>
#include <stdlib.h>
#include <string.h>
#include <openssl/sha.h>

static uint8_t det_seed[32] = {
    0x00, 0x01, 0x02, 0x03, 0x04, 0x05, 0x06, 0x07,
    0x08, 0x09, 0x0a, 0x0b, 0x0c, 0x0d, 0x0e, 0x0f,
    0x10, 0x11, 0x12, 0x13, 0x14, 0x15, 0x16, 0x17,
    0x18, 0x19, 0x1a, 0x1b, 0x1c, 0x1d, 0x1e, 0x1f,
};

static uint64_t det_counter = 0;
static int det_init_done = 0;

static int
hexval(char c)
{
    if (c >= '0' && c <= '9')
        return c - '0';
    if (c >= 'a' && c <= 'f')
        return c - 'a' + 10;
    if (c >= 'A' && c <= 'F')
        return c - 'A' + 10;
    return -1;
}

static void
det_init(void)
{
    const char *env = getenv("DET_SEED_HEX");
    size_t i;

    if (env != NULL && strlen(env) == 64) {
        int ok = 1;
        for (i = 0; i < 32; i++) {
            int hi = hexval(env[2 * i]);
            int lo = hexval(env[2 * i + 1]);
            if (hi < 0 || lo < 0) {
                ok = 0;
                break;
            }
            det_seed[i] = (uint8_t)((hi << 4) | lo);
        }
        (void)ok; /* malformed env falls back to the default seed */
    }
    det_init_done = 1;
}

void
randombytes(uint8_t *out, size_t outlen)
{
    uint8_t block[SHA256_DIGEST_LENGTH];
    uint8_t in[32 + 8];
    size_t done = 0;

    if (!det_init_done)
        det_init();
    memcpy(in, det_seed, 32);
    while (done < outlen) {
        size_t chunk = outlen - done;
        uint64_t c = det_counter++;
        int i;
        for (i = 0; i < 8; i++)
            in[32 + i] = (uint8_t)(c >> (8 * i));
        SHA256(in, sizeof(in), block);
        if (chunk > SHA256_DIGEST_LENGTH)
            chunk = SHA256_DIGEST_LENGTH;
        memcpy(out + done, block, chunk);
        done += chunk;
    }
}
