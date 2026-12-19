# Development trust boundary

MallOS runs in an isolated simulation. The host OS, QEMU, guest firmware,
kernel, approved user images, boot media and offline provisioning
operator are trusted. There is no measured boot, hardware-backed key
storage or independent review. A privileged host can read guest RAM,
firmware files and disks. Use only synthetic data. Never attach the LAN
to equipment. Workstation traffic can reach only the Core Server.
No life-safety controls are provided.

## Provisioning and identity

Run `make provision` once in a checkout with no private directory.
The [offline tool](../scripts/provision.py) uses Python cryptography
to issue a development EC P-256 CA, core.internal and independent
workstation certificates. The default set has nodes 1–4. To prepare a
separate test environment, run
`python3 scripts/provision.py /path/to/new-directory --workstations 4`.
The tool refuses to replace an existing directory. Keep the CA key
offline. Keep all generated material outside version control. The
certificates expire after 90 days. Generate a separate set for a new
test deployment, keeping the old state for recovery. Pin rotation is
a coordinated offline operation.

The launcher supplies just the selected numbered .node file via
opt/mallos/node. MC01 contains an ID, the CA distinguished name and
uncompressed public point, a private scalar, a DER leaf certificate
and 32 SHA-256 fingerprint slots. Only node 1 gets the workstation
pin list. The workstation receives the server pin. A workstation has
no authority to enroll by claiming a name or address. Offline issuer
and runtime registry permission must both be considered when admitting
a new identity. Secrets are absent from the deterministic boot disks.

## Encrypted transport

The [guest TLS adapter](../user/tls.c) uses BearSSL TLS 1.2 restricted
to ECDHE-ECDSA with AES-128-GCM and SHA-256. No plaintext fallback or
renegotiation. Both peers use the X.509 minimal validator with explicit
guest UTC, a private CA anchor and a wrapper which additionally hashes
the leaf DER and requires exactly one allowed pin. Clients require
core.internal. A session cannot send application bytes until the engine
permits them and the validator has mapped the peer. TLS protects payload
confidentiality and integrity, with visible traffic lengths, times,
network addresses and TLS 1.2 certificate identities. Peer resources
are bounded. The adapter sends close_notify on orderly shutdown and
clears the connection state on release. See ARCHITECTURE.md for entropy
and clock assumptions. Code and licenses are pinned under vendor/crypto.

The issuer generates unique 16-byte salts and synthetic development
passwords. Only private/accounts.txt contains the initial passwords.
It is a mode 0600 operator handout. Do not attach it to a VM. The
server-only accounts.bin holds hashes computed using Argon2id with
19 MiB (19,456 KiB), two passes, one lane and a 32-byte output. This
fits a 256 MiB VM and follows the [OWASP parameter guidance](https://cheatsheetseries.owasp.org/cheatsheets/Password_Storage_Cheat_Sheet.html).
The initial names are admin, manager, security, facilities, tenant and
disabled. See [the database format](DATABASE.md).

The guest computes the same hash with Monocypher, compares 32 bytes in
constant time, and uses a dummy salt on unknown names. Usernames are
lowercase alphanumeric with underscore and hyphen, 1–31 characters.
A third failed attempt starts a persistent 30-second lockout. Disabled
accounts cannot authenticate. The user record and audit result advance
in one append. The memory-hard operation is serialized on the server
and can delay other clients. A connection has at most one user session.
The server generates a new 256-bit token for each successful login and
checks it against that connection's in-memory session. Normal idle and
absolute limits are 300 and 1800 seconds. Heartbeats do not renew user
activity. No session is restored on reboot.
