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
workstation certificates. The default set has nodes 1–4.
The independent `make provision-five` set has nodes 1–6 under private-five/.
Keep its private handout separate from the default handout. To prepare a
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

The issuer generates independent 16-byte salts and uses either random
passwords or the ignored, mode 0600 `.demo-accounts` file. Each profile
has its own private accounts.txt operator handout. Keep it on the host.
Short, shared demonstration passwords are suitable only for isolated
simulation. Never reuse them elsewhere. The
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

## Server authority

The [matrix in section 12.4](PROJECT_SPEC.md#124-role-based-visibility-and-permissions)
is implemented in user/permissions.h. Permission replies contain a
bit mask. View is 1, change 2, own scope 4, restricted scope 8, export
16 and report 32. Manager and admin inventory access is conditional in
the proposal and defaults to off. Energy reporting conveys no command
authority. Tenant queries and commands require the shop ID from the
authenticated record. The server compares every request with the
record and ignores role claims. Permitted future module operations
return UNSUPPORTED. No equipment command is dispatched.

| Role | Scope and authority |
|---|---|
| System Administrator | System diagnostics, accounts, enrollment, audit and authorized operational categories |
| Mall Manager | Operations overview, limited registry visibility, PA, shops and incidents |
| Security Operator | CCTV, access, PA, security incidents and limited reports |
| Facilities Operator | Energy, lighting, door and PA visibility, facility incidents and reports |
| Tenant | Own overview, shop contact, inventory, meter and reports |

SET_ACCOUNT requires the administrator session, the word confirm in
name and password re-entry in secret. Target is the existing user ID,
value holds the role in the low byte and enabled in bit 8, and after is
the shop ID. An admin cannot edit their own account through this path.
A successful change invalidates sessions for the affected account.

## Development password rotation

For a sealed server, the offline operator starts a disposable copy of
the server disk and a maintenance client using the existing WS-02
certificate. The host supplies a staged MPW1 batch through the
server-only BOOTSTRAP interface in place of the ordinary bootstrap.
Each entry contains the account name, previous verifier, fresh salt
and new verifier. A normal boot supplies no such batch. The staged
client receives only the current administrator login through a
temporary, owner-only fixture. The client connects over pinned mTLS,
signs in and confirms its password for every APPLY_VERIFIER command.
A network request cannot supply a replacement verifier.

The server checks the name and previous verifier, requires an enabled
target, rejects reused account salts and commits an ACCOUNT record.
It preserves the existing role, shop, status and lockout state. Normal
successful administrator login updates the login time and clears any
previous failed attempts. The administrator rotates last, invalidating
the confirming session. Its follow-up request with that token must fail.
Only a verified batch with the complete prior record prefix, five
administrator changes and no enrollment edits can be published.
Authorization, enrollment and login policies also apply to maintenance.
The host remains trusted as described above.

## Administrative enrollment

The offline operator chooses the set of issued workstations before
first boot. Each WS has a fixed node number, ws-NN name, workstation
node role, unique key and leaf fingerprint. The original station table
is copied into MallDB only during bootstrap. New identities cannot join
by sending a HELLO. The server additionally checks the presented node
against the TLS pin and the enabled record. An administrator can revoke
or re-enable an existing provisioned identity through SET_ENROLLMENT.
This uses the same explicit confirmation and password re-entry as
SET_ACCOUNT. Target selects the station. Value 0 revokes, 1 enrolls.
Updates are durable before changing the live trust list. The server
drops revoked connections on the next service pass. An operator must
plan spare offline identities when provisioning this development set.
Online CA operations and arbitrary new key imports are unavailable.

Active account changes also clear subscriptions and send SESSION_END.
An affected station must sign in again to acquire its new role. An
admin attempting a malformed role or inconsistent tenant/shop mapping
receives a denial. See [audit constraints](DATABASE.md) for the
privileged rewrite and rollback limitations of this local design.

## M5 authorization

| Access | Admin | Manager | Security | Facilities | Tenant |
|---|---|---|---|---|---|
| Public plan and shops | yes | yes | yes | yes | yes |
| CCTV view | yes | yes | yes | no | no |
| Ordinary doors | command | view | command | view | no |
| Incidents | manage | manage | manage | controller loss only | no |

The public shop unit matches the account assignment. No other tenant
account information travels with it. All sessions use the same M4
certificate, token, replay and expiry checks. The device path accepts
only registered ordinary simulated doors with capability 1, a fresh
controller on the current connection, a closed leaf, an unchanged
version and no outstanding request. A role check precedes dispatch.
No real endpoints or protected operations exist. A denial appends
REFUSED. An uncertain request is never retried automatically.

Only the System Administrator can suspend or resume registered devices.
Suspension invalidates live availability and refuses reports. Resume
requires fresh telemetry before viewing or commanding the device.
The policy survives restart. Changing a catalog identity or physical
location remains an offline schema migration. No role can authorize
an unregistered or protected target. Viewing is audited at the start
of each camera subscription, including individual grid slots. M7 adds
[confirmed still export](DATABASE.md#m7-synthetic-still) for Administrator
and Security only. It uses the same synthetic palette as preview.

## Workstation relaunch

The launcher accepts station numbers on a local Unix datagram socket
inside the owner-only profile directory. Only an existing profile
member with a private identity and dedicated volume may restart.
The launcher's live node list prevents duplicate processes. The Core
certificate pin, enrollment and one-active-connection checks remain
authoritative. Restart does not transfer session tokens. The process
owner is trusted as before. No new MallProto messages or syscalls
are needed for relaunch.

### Shop and tenant boundaries in M6

Management and the assigned tenant may see the primary enabled account
ID on a shop listing. The other roles see the public listing. Tenant
updates preserve the hours and open flag. Account administration still
uses the existing authenticated administrative protocol. Changes revoke
the target's active sessions.

Inventory belongs to a unit. A current enabled tenant account assigned
to that unit is required for every query and mutation. The server selects
the unit's book before indexing any product. Even administrator and
manager accounts have no stock grant. Product and movement pages,
alert transitions, default event delivery and explicit synchronization
use the same unit restriction. Core tests the private event scope before
applying global subscription rules. Administrative audit responses
for private operations expose sequence and time with a generic label.
Denials retain actor, operation and result without a product target.
All inventory and audit media still need physical protection. The guest
filesystem is not an encrypted vault.

scripts/inventory_test.py creates an extra tenant for Unit 2 only on
fresh test media by repurposing the disabled sixth fixture before first
boot. It never loads either issued deployment. The normal user handouts
and the five interactive accounts are unchanged.

## Effective M6 role matrix

Core authorizes each operation against the active account. A disabled
account or revoked workstation loses its session. UI visibility is a
second layer. The offline enrollment issuer remains the only source of
station credentials. An administrator can change existing access after
re-entering their password. System counters are local to Core.

| Scope | Administrator | Manager | Security | Facilities | Tenant |
|---|---|---|---|---|---|
| Cameras | View | View | View | — | — |
| Ordinary doors | Command | View | Command | View | — |
| Energy | View | View | — | View | — |
| Lighting and UTC rules | Command | View | — | Command | — |
| Simulated PA | Command | Command | Command | View | — |
| Shop directory | Edit | Edit | View | View | Public and own contact |
| Inventory, stock alerts and movements | — | — | — | — | Own unit |
| Incident handling | Manage | Manage | Authorized security cases | View facility cases | — |
| Reports | Operations | Operations | Security | Facilities | Own unit |
| Accounts, enrollment and audit | Manage | Aggregate presence only | — | — | — |

The public map contains shop and location information. Detailed state,
events and reports have distinct scope checks. Security can inspect PA
but cannot query meters or lighting. Facilities can see ordinary door
availability without receiving CCTV or door command history. No shop
meters or conditional management stock grants are provisioned. A
camera subscription start records the viewer, device, station and UTC.
Core reserves /data/frame.ppm. The kernel rejects reads, writes and
unlink attempts by ordinary processes, even ones with CAP_FILES.
Video recording and private report files remain unsupported.
