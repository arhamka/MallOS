The project pins source subsets of the upstream releases downloaded via HTTPS from
[BearSSL 0.6](https://bearssl.org/bearssl-0.6.tar.gz) (MIT) and
[Monocypher 4.0.2](https://monocypher.org/download/monocypher-4.0.2.tar.gz)
(BSD 2-Clause or CC0). The SHA256SUMS file checks the bytes used in
the build. Example keys, upstream tests and tools are omitted. The
fixture paths below refer to the full upstream releases. These are local integrity pins. No external signature
verification is claimed. See the adjacent license files. scripts/crypto.py
builds portable integer code without OS random sources, system time or
x86-specific SIMD. The guest supplies seed material and UTC explicitly.
The SHA-256 and first Argon2id fixtures in user/cryptoprobe.c come from
test/test_crypto.c and tests/vectors.h in these releases.
