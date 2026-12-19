The project pins the original archives downloaded via HTTPS from
[BearSSL 0.6](https://bearssl.org/bearssl-0.6.tar.gz) (MIT) and
[Monocypher 4.0.2](https://monocypher.org/download/monocypher-4.0.2.tar.gz)
(BSD 2-Clause or CC0). The SHA256SUMS file checks the bytes used in
the build. These are local integrity pins. No external signature
verification is claimed. See the adjacent license files. scripts/crypto.py
builds portable integer code without OS random sources, system time or
x86-specific SIMD. The guest supplies seed material and UTC explicitly.
The SHA-256 and first Argon2id fixtures in user/cryptoprobe.c come from
test/test_crypto.c and tests/vectors.h in these releases.
