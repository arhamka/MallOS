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
fits the 192 MiB Core VM and follows the [OWASP parameter guidance](https://cheatsheetseries.owasp.org/cheatsheets/Password_Storage_Cheat_Sheet.html).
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
absolute limits are 300 and 1800 seconds. Plain heartbeats do not renew user
activity. The shell reports recent user input with USER_ACTIVE on an
authenticated probe. Core checks expiry before processing the flag.
A peer cannot extend the absolute limit. No session is restored on reboot.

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

## M7 review of the final guest

**Threat model.** A workstation can submit an unauthorized or stale
request, including one that its own interface would hide. A field peer
can disconnect or send bad messages. Guest programs can pass invalid
handles, addresses and sizes. The operator, host kernel, QEMU, issuance
directory and development CA remain trusted. The simple demonstration
passwords are unsuitable for production. Use only fictional identities
and data in this isolated teaching environment.

### Where the checks happen

| Boundary | Enforced rule and negative exercise |
|---|---|
| Station to Core | In user/core.c the HELLO target must equal the authenticated TLS peer, exist in the enabled station table and have no duplicate active connection. Revocation survives restart. Run tls, registry and presence. |
| Account to session | scripts/provision.py draws a fresh 16-byte salt per account. scripts/accounttest.py verifies distinct salts across two issuances and independently recomputes the password hashes. auth, sessions and registry check lockout, disabled accounts, idle and absolute deadlines, changed accounts, cleanup, reconnect and old tokens. |
| Action to role | The session selects the user record in Core. user/permissions.h governs reads, changes, reports and export. Run roles, events, operations-test, inventory_test.py and activity_test.py. Cross-unit mutations, private subscriptions, alternate role claims, denied report queries and revoked grants must fail. |
| Camera to persistent storage | Subscription is audited. A separate export grant and current synthetic pixels are required. The kernel reserves the destination for Core. operations_test.py checks actors, denial, the committed digest and every decoded pixel. The export records authorization before replacement, so an interrupted write need not match the newest grant. |
| Station LAN to field | scripts/isolation.py tests both wrong-interface directions and a valid heartbeat. Only Core has the two interfaces. scripts/gateway_test.py submits unregistered identities, malformed lengths, bad authentication and replayed telemetry. No workstation can address the simulator through MallProto as a general relay. |
| Device to action | user/mall.c validates catalog entries. user/gateway.c checks registration, exact operable flags, kind, grant, freshness, value, version, pending state and applicable interlocks. Tests submit protected, repeated, stale and invalid operations. Neither a map pick nor an incident acknowledgement is a device command. |
| Ring 3 to kernel | kernel/user.c and syscall.c validate ranges and capabilities. VFS, IPC and socket handles belong to their owning process. Boot probes exercise invalid pointers, missing capabilities, foreign handles, exhausted resources and controlled faults. The scheduler saves floating-point state across switches. |
| Disk to runtime | MallFS checks storage bounds and journal integrity. MallDB checks the ordered record chain before replay. Run recovery, storage, database, audit and the migration cases. An attacker with host write access could replace the entire volume and its trust material. There is no remote witness or rollback protection. |

### Graphics and input review

The scene uses the server-filtered plan. user/client.c rejects unknown
place kinds and unterminated names. user/twin.h checks rectangle bounds,
parent order, floor count and solid capacity. It resets the scene on
navigation and rebuilds it for a new session. The marker pass checks
visibility before matching, colouring or subscribing. The layer shortcut
and dropdown use the same allowlist. Only popup rows participate in
input while the menu is open. The cross-role test selects an actual
camera, signs out and tries its old coordinate as a tenant.

The rasterizer accepts bounded integer points, validates the viewport
and buffer capacity, clips before perspective division, rejects back
faces and clamps pixel ranges. Edge products use 64-bit integers. Large
interpolation products take a floating-point path. Depth and ID share
a sample so the closest drawn fragment supplies the ID. Host ASan and
UBSan cover the shared math. The real Ring 3 drawing probe covers bad
geometry and allocation failure. The caller owns the surface and must
provide the declared storage.

The scene allocation is a fixed, page-rounded region. The two pointers
are published only after the final contiguous page succeeds. A partial
failure disables further attempts and retains the already acquired pages
until process exit. The 2D surface remains usable. No per-frame scene
free or reallocation occurs. Repeated session tests check the retained
allocation, descriptors, sockets and resource counters. This design
does not guarantee erasure of all prior pixels from guest RAM. The
host can inspect credentials, memory and framebuffer contents. Capture
only public demonstration views after authentication.

The [test record](TEST_REPORT.md) lists executions. These checks cover
the stated examples and service boundaries. They do not certify this
system for production, real surveillance, physical actuation or safety use.

## M7.1 session and launcher boundary

MallShell reports keyboard and button activity over its authenticated
connection. A bare heartbeat cannot renew idle time. The guest trusts
its enrolled peer to report activity honestly, and Core still enforces
absolute expiry. During a gap, cached navigation remains available.
MallShell cancels pending confirmation gestures, suppresses privileged
requests and waits for a fresh correlated heartbeat and state refresh.
New TLS connections require a new user login. The paired field write
keeps the durable pre-dispatch record separate and verifies that the
confirmation refers to exactly the same request and state.

The Windows controller is trusted local operator software. Its ini
selects code under the configured Ubuntu home, so protect both files
and the project from untrusted writes. The controller checks image
hashes against a local manifest and verifies profile ownership and
completeness. Local hashes cannot defend against a malicious host that
can replace the manifest. Use independently retained artifact digests.
Rebuild and first provisioning are explicit operations. Operational
launches use the existing profile and its exclusive lock.
