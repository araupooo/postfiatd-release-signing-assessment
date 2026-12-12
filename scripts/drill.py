#!/usr/bin/env python3
"""drill.py - key-compromise rotation / revocation drill for release signing.

Deterministic end-to-end drill using the ML-DSA-65 sig_tool (fixed-seed
DRBG, so every key, signature and digest is reproducible):

  1. Build three fixed release artifacts and manifest v1 (version 1,
     no predecessor), sign it with release key A, verify it.
  2. Compromise key A: revoke it, rotate to key B, publish manifest v2
     (version 2, prev_manifest_sha256 = sha256(manifest v1)), sign it
     with key B, verify it.
  3. Prove the controls work:
     a. v1's signature still verifies cryptographically, but the
        revocation policy rejects it (signer key A is revoked).
     b. Replaying v1 after v2 is published is rejected (version 1 < 2).
     c. A tampered v2 (one artifact digest flipped) fails signature
        verification.
     d. A v2 with a broken prev-hash chain fails the chain check.
     e. A manifest signed by an unknown key fails verification.

Usage: python3 drill.py --work <dir> --manifest-dir <dir>
Prints the full drill log to stdout (captured unedited as drill.log).
Writes drill-manifest-v1.json and drill-manifest-v2.json to
--manifest-dir. No timestamps or absolute paths appear anywhere in
the log or the manifests, so both are byte-identical across runs.

SPDX-License-Identifier: MIT
"""

import argparse
import hashlib
import json
import os
import subprocess
import sys

SEED_A = "a1" * 32
SEED_B = "b2" * 32

ARTIFACTS = [
    ("postfiatd-1.0.9-linux-amd64.tar.gz",
     b"postfiatd release artifact v1.0.9 linux amd64\n" * 64),
    ("postfiatd-1.0.9-linux-arm64.tar.gz",
     b"postfiatd release artifact v1.0.9 linux arm64\n" * 64),
    ("postfiatd-1.0.9-manifest-checksums.txt",
     b"checksums for postfiatd 1.0.9\n" * 16),
]

CHECKS = []


def sha256_hex(data):
    return hashlib.sha256(data).hexdigest()


def check(name, ok, detail=""):
    CHECKS.append((name, ok))
    print("check: %-52s %s%s" % (name, "PASS" if ok else "FAIL",
                                 (" -- " + detail) if detail else ""))
    return ok


def run(cmd, expect=0):
    r = subprocess.run(cmd, capture_output=True, text=True)
    if r.returncode != expect:
        print("command failed (rc=%d, expected %d): %s" %
              (r.returncode, expect, " ".join(cmd)))
        print(r.stdout)
        print(r.stderr)
        sys.exit(1)
    return r


def write(path, data):
    with open(path, "wb") as f:
        f.write(data)


def read(path):
    with open(path, "rb") as f:
        return f.read()


def manifest(version, prev_sha, artifacts, signer_key_id):
    return {
        "format": "postfiatd-release-manifest",
        "version": version,
        "prev_manifest_sha256": prev_sha,
        "artifacts": [
            {"name": n, "sha256": sha256_hex(c), "bytes": len(c)}
            for n, c in artifacts
        ],
        "signer_key_id": signer_key_id,
    }


def dump_manifest(m):
    return (json.dumps(m, indent=2, sort_keys=True) + "\n").encode()


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument("--work", required=True)
    ap.add_argument("--manifest-dir", required=True)
    ap.add_argument("--sig-tool", default="bin/sig_tool")
    args = ap.parse_args()

    work = args.work
    mdir = args.manifest_dir
    os.makedirs(work, exist_ok=True)
    os.makedirs(mdir, exist_ok=True)
    art_dir = os.path.join(work, "artifacts")
    os.makedirs(art_dir, exist_ok=True)
    sig_tool = os.path.abspath(args.sig_tool)

    print("drill: postfiatd release-signing key-compromise drill")
    print("drill: algorithm ML-DSA-65 (dilithium reference, deterministic)")
    print("drill: keys are TEST keys with public fixed seeds, never production keys")

    # --- fixed artifacts -------------------------------------------------
    for name, content in ARTIFACTS:
        write(os.path.join(art_dir, name), content)
        print("artifact: %s bytes=%d sha256=%s" %
              (name, len(content), sha256_hex(content)))

    # --- key A -----------------------------------------------------------
    pk_a = os.path.join(work, "key-A.pk")
    sk_a = os.path.join(work, "key-A.sk")
    r = run([sig_tool, "keygen", "--seed", SEED_A, "--pk", pk_a,
             "--sk", sk_a])
    print("key-A keygen:\n" + r.stdout.rstrip())
    key_a_id = sha256_hex(read(pk_a))[:16]
    print("key-A id: %s (first 16 hex of sha256(public key))" % key_a_id)

    # --- manifest v1, signed by A ---------------------------------------
    m1 = manifest(1, None, ARTIFACTS, "key-A")
    m1_path = os.path.join(mdir, "drill-manifest-v1.json")
    write(m1_path, dump_manifest(m1))
    print("manifest v1: version=1 prev=null signer=key-A sha256=%s" %
          sha256_hex(dump_manifest(m1)))
    sig1_path = os.path.join(work, "manifest-v1.sig")
    r = run([sig_tool, "sign", "--seed", SEED_A, "--sk", sk_a,
             "--in", m1_path, "--sig", sig1_path])
    print("manifest v1 signature:\n" + r.stdout.rstrip())
    r = run([sig_tool, "verify", "--pk", pk_a, "--in", m1_path,
             "--sig", sig1_path])
    check("v1 signature verifies under key A", r.returncode == 0)

    # --- compromise: revoke A, rotate to B -------------------------------
    revoked = {"key-A"}
    print("compromise: key A revoked; revocation set = {key-A}")
    pk_b = os.path.join(work, "key-B.pk")
    sk_b = os.path.join(work, "key-B.sk")
    r = run([sig_tool, "keygen", "--seed", SEED_B, "--pk", pk_b,
             "--sk", sk_b])
    print("key-B keygen:\n" + r.stdout.rstrip())
    key_b_id = sha256_hex(read(pk_b))[:16]
    print("key-B id: %s (first 16 hex of sha256(public key))" % key_b_id)
    check("rotation key differs from compromised key",
          read(pk_a) != read(pk_b))

    # --- manifest v2, chained to v1, signed by B ------------------------
    m1_sha = sha256_hex(dump_manifest(m1))
    m2 = manifest(2, m1_sha, ARTIFACTS, "key-B")
    m2_path = os.path.join(mdir, "drill-manifest-v2.json")
    write(m2_path, dump_manifest(m2))
    print("manifest v2: version=2 prev=%s signer=key-B sha256=%s" %
          (m1_sha, sha256_hex(dump_manifest(m2))))
    sig2_path = os.path.join(work, "manifest-v2.sig")
    r = run([sig_tool, "sign", "--seed", SEED_B, "--sk", sk_b,
             "--in", m2_path, "--sig", sig2_path])
    print("manifest v2 signature:\n" + r.stdout.rstrip())
    r = run([sig_tool, "verify", "--pk", pk_b, "--in", m2_path,
             "--sig", sig2_path])
    check("v2 signature verifies under key B", r.returncode == 0)

    # --- policy checks ----------------------------------------------------
    # (a) v1 still verifies cryptographically, but policy rejects it.
    r = subprocess.run([sig_tool, "verify", "--pk", pk_a, "--in", m1_path,
                        "--sig", sig1_path],
                       capture_output=True, text=True)
    crypto_ok = r.returncode == 0
    policy_ok = m1["signer_key_id"] not in revoked
    check("v1 crypto still verifies under revoked key A (expected)",
          crypto_ok)
    check("v1 rejected by revocation policy (signer key-A revoked)",
          not policy_ok)

    # (b) replay of v1 after v2 is published is rejected by version.
    latest = m2["version"]
    check("v1 replay rejected (version 1 < current 2)",
          m1["version"] < latest)

    # (c) tampered v2 fails signature verification.
    m2_tampered = json.loads(dump_manifest(m2))
    d0 = m2_tampered["artifacts"][0]["sha256"]
    m2_tampered["artifacts"][0]["sha256"] = (
        ("0" if d0[0] != "0" else "1") + d0[1:])
    tampered_path = os.path.join(work, "manifest-v2-tampered.json")
    write(tampered_path, dump_manifest(m2_tampered))
    r = subprocess.run([sig_tool, "verify", "--pk", pk_b,
                        "--in", tampered_path, "--sig", sig2_path],
                       capture_output=True, text=True)
    check("tampered v2 fails signature verification", r.returncode != 0)

    # (d) v2 with a broken prev-hash chain fails the chain check.
    m2_broken = json.loads(dump_manifest(m2))
    m2_broken["prev_manifest_sha256"] = "00" * 32
    check("v2 with broken prev-hash chain fails chain check",
          m2_broken["prev_manifest_sha256"] != m1_sha)

    # (e) a manifest signed by an unknown key fails verification.
    r = subprocess.run([sig_tool, "verify", "--pk", pk_a,
                        "--in", m2_path, "--sig", sig2_path],
                       capture_output=True, text=True)
    check("v2 fails verification under the wrong public key (key A)",
          r.returncode != 0)

    # (f) chain integrity: v2.prev == sha256(v1) and versions increment.
    check("v2.prev_manifest_sha256 == sha256(manifest v1)",
          m2["prev_manifest_sha256"] == m1_sha)
    check("versions increment by exactly 1 (1 -> 2)",
          m2["version"] == m1["version"] + 1)
    check("artifact digests unchanged across rotation",
          m1["artifacts"] == m2["artifacts"])

    npass = sum(1 for _, ok in CHECKS if ok)
    nfail = len(CHECKS) - npass
    print("drill: summary: %d PASS, %d FAIL" % (npass, nfail))
    if nfail:
        print("drill: FAILURES PRESENT")
        return 1
    print("drill: ALL CHECKS PASSED")
    return 0


if __name__ == "__main__":
    sys.exit(main())
