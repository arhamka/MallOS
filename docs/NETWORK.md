# Isolated MallOS LAN

## Run the demonstration

Run the following in the repository root. The first provision creates
a new mode 0700 private directory. Subsequent boots reuse it.

```sh
make -j8
make provision
make network
```

This opens one server and three workstation windows. A graphical host
session and QEMU GTK support are required. The launcher waits for the
server listener and the secure handshake on every station. At the login
screen, type a name from the local private/accounts.txt handout, press
Tab, enter its password, then press Enter. Use only synthetic
accounts. The first five rows are enabled. The sixth is disabled.
Keep the handout and CA key private. No window needs the CA key.

### Choose a group

| Profile | Issue once | Launch | Windowless | Stop | Credentials and volumes |
|---|---|---|---|---|---|
| Core plus three workstations (default) | `make provision` | `make network` | `make headless` | `make stop` | `private/` |
| Core plus five workstations | `make provision-five` | `make network-five` | `make headless-five` | `make stop-five` | `private-five/` |

The five-role integration test always created its own temporary set.
The original three-station default was chosen for a lighter launch.
Each profile uses its own authority, handout, registration records and
per-node volumes. To keep an existing three-station deployment intact,
run `make provision-five` in the same checkout. Leave private/ alone.
The six guests request 832 MiB of guest RAM on KVM or 992 MiB on
TCG, plus host overhead. Use private-five/accounts.txt for that profile only.

| Node | IPv4 | Example account |
|---|---|---|
| Core | 10.77.0.1 | Local diagnostics |
| WS-02 | 10.77.0.2 | admin |
| WS-03 | 10.77.0.3 | manager |
| WS-04 | 10.77.0.4 | security |
| WS-05 | 10.77.0.5 | facilities |
| WS-06 | 10.77.0.6 | tenant |

These are demonstration assignments. Authentication determines the role.
Sign in as admin first to see the four subsequent sign-ins. Press Escape
or click Log out to end a session from the main view. A brief Core
delay blocks writes until a fresh probe and synchronization succeed.
A lost TLS connection requires a new login.

For a separately provisioned default directory, `WORKSTATIONS=N` still
selects the issuance and launch count. Increasing the launch count
does not issue keys or alter a sealed registry. Use the matching stop
target from another terminal in this checkout, Ctrl+C, or close the Core window.
The launcher holds an exclusive directory lock, watches a private stop
request, closes the socket pairs
and reaps the VMs. The stop command waits for lock release. There is no
remote control port. Clean shutdown here means stopping the QEMU group.
The guest filesystem uses synchronous journal commits to recover writes
that were in progress.

| Command | Operation |
|---|---|
| `make headless` | Same group without windows until stopped |
| `make standalone-core` | Provisioned Core Server alone with network and display |
| `make standalone-station` | Provisioned WS-02 alone for unavailable-server testing |
| `make run-server`, `make run-workstation` | Original standalone boots with no NIC and separate legacy media |
| `make launch-test` | Two starts per profile with retained test disks and shutdown checks |
| `make gui` | Headless framebuffer test with five authenticated users and a separate unregistered node |
| `make pointer-test` | GTK mouse accuracy, drag, focus, login, logout, fullscreen and PS/2 fallback on Xvfb |
| `ACCEL=tcg python3 scripts/launchtest.py --gtk` | Launch six actual GTK windows on Xvfb, sign in all five roles and stop the temporary profile |

Set ACCEL=tcg or ACCEL=kvm on a launch or test command. Auto uses
accessible KVM, otherwise TCG. Core requests 192 MiB and each
workstation requests 128 MiB on KVM or 160 MiB on TCG. Avoid
running multiple complete suites together, particularly on slow disks.
The launcher supports 1–12 active workstations within the server slot
limit. At issuance the registry can provision additional offline
identities up to 31 stations. The deterministic images contain no
node-specific keys. Keep the whole private directory paired with its
volumes. There is no automatic key rotation or destructive reset.
To use a separate development deployment, provision a new directory
and pass `--directory PATH` to scripts/network.py for both start and stop.

## Development passwords

The four-guest and six-guest Make targets read `.demo-accounts` in
the repository root if present. Keep it owner-only (mode 0600). Each
line contains one username, a space and its password. Include exactly
one line each for admin, manager, security, facilities and tenant. Use
1–63 printable ASCII characters without whitespace for each password.
Use a local editor and keep all development secrets out of commands,
logs, documentation and Git. The disabled test account is managed
separately. Without this file, fresh profiles receive random passwords.

Use `make provision` and `make provision-five` only for new profiles.
To update both existing profiles, stop any running groups with their
matching stop targets and run `make update-accounts`. This requires
the current handouts, an enabled administrator, WS-02 enrolled on
initialized profiles and working guest images. The updater locks both
profiles before preparing any change. Repeating the same request
checks the current verifiers and leaves the profiles unchanged.

For a single stopped profile, build `make -j8 all build/check.img`
and run `python3 scripts/update_accounts.py --credentials .demo-accounts private`,
substituting the appropriate directory. A fresh profile with no volume
only needs the bootstrap and local handout updated. On an initialized
profile the updater boots a temporary server copy with an authenticated
maintenance client. See [password rotation](SECURITY.md#development-password-rotation).
Keep enough free space for a server volume copy per initialized profile.
If publication is interrupted, leave the private staging directory
intact and rerun the update with the same input. The network launcher
blocks while `.pending-accounts` exists. Resolve a pending MallFS journal
through normal guest recovery first. Never edit the server disk directly.

Run `make account-test ACCEL=tcg` or `make account-test ACCEL=kvm`
with the [graphical test dependencies](../ENVIRONMENT.md#graphical-input-tests).
To check disposable copies of both existing deployments, run
`ACCEL=tcg python3 scripts/accounttest.py --credentials .demo-accounts --profiles private private-five`
after stopping the groups. The test applies the input to the copies,
checks failed and successful sign-ins and verifies the audit records.

## Pointer and display

Workstation windows use GTK with an integrated absolute pointer and
the menu bar hidden. The guest receives the position within the
displayed framebuffer. The host
pointer disappears over the guest, and the first click can activate a
control. Move the pointer into the window after boot. Use Ctrl+Alt+F to
enter or exit fullscreen. The guest stays at 1280 × 720. Its bright
arrow tip marks the selected pixel even where the arrow turns inward
at the right and bottom edges. A press and release must land on the
same enabled button. Drag across text and type to replace the selection.

Use `POINTER=ps2` with either network target or `make run-workstation`
to exercise the original relative path. The first click grabs input,
and Ctrl+Alt+G toggles the grab. In this mode judge position by the
guest tip after capture. Relative motion has no shared host origin.
A missing VMPort device also leaves PS/2 enabled. Headless tests retain
relative input. See [test dependencies](../ENVIRONMENT.md#graphical-input-tests).

## Topology and authority

Node 1 listens as core.internal at 10.77.0.1 TCP 8443. Node N uses
10.77.0.N/24 and MAC 52:54:00:4d:34:NN where NN is the hexadecimal
node ID. The kernel network port is PCI slot 6. A dedicated QEMU
socketpair per guest carries Ethernet frames to the local Python
relay. It forwards station traffic to the Core port and Core traffic
to station ports. Station ports cannot send to one another. Downstream
frames can be observed by other guests. Confidentiality and peer
identity therefore depend on mutual TLS. No TAP, bridge, UDP tunnel,
host IP listener, gateway, NAT, DHCP, forwarding or real device exists.
The kernel allows only outbound TCP connects to the core address.
Only the server holds listener rights in the networked demonstration.
Simulated gateways use a separate network and a Core-owned
authorization boundary. No workstation device endpoints or life-safety
commands are supported.

Each node has independent private/N.raw MallFS v2 media, a temporary
copy of OVMF variables, fresh entropy, private monitor pipes and serial
output. Only the selected .node bundle enters each guest. Only the
server receives the hashed account bootstrap. Test-only credentials
are limited to the check image on disposable runs. Keyboard monitor
output is discarded. Find serial and reset reports in build/ACCEL
after shutdown, with live- prefixes for the interactive launcher.

See [identity and trust](SECURITY.md), [protocol](MALLPROTO.md),
[storage](DATABASE.md) and [guest architecture](ARCHITECTURE.md).

## M5 isolated device segment

The optional Core NIC at PCI slot 7 uses 52:54:00:4d:35:01 and
10.78.0.1/24. The workstation relay is unchanged. Each NIC owns
independent VirtIO rings, carrier state and a lwIP netif. The input
path checks the source subnet and exact local destination before
IPv4 or ARP delivery. No default route or forwarding. TCP 8443 binds
only the first address. TCP 9000 binds only the second. QEMU restricted
user networking exposes this one simulated service on an ephemeral
127.0.0.1 port to the trusted local simulator. The isolation test
temporarily requests a second forward to the wrong interface.

### Field protocol v1

Core sends 32 random challenge bytes after accept. The simulator
multiplexes independent device sequences on one TCP connection.
Each packet contains eight little-endian u32 fields (version, anchor
ID, serial, bits, command sequence, result, image length, direction),
192 image bytes and HMAC-SHA256. The MAC covers challenge followed
by the first 224 packet bytes. Each key is HMAC-SHA256 of the
little-endian anchor ID under the ephemeral firmware key. The host
simulator is trusted for all its devices. This segment has integrity
checks and no confidentiality. No credentials are sent. Direction
0 is a report. Direction 1 requests lock (1) or unlock (0). Result
0 reports state, 1 confirms and 2 rejects. Lossless test patterns
use two indexed pixels per byte at 24 by 16. Missing images require
zero padding. Cameras report 1 for lost signal. Door bits 1, 2, 4
and 8 denote open, locked, forced and held. Extend the adapter table
in user/gateway.c with a kind and validator, update catalog checks
and define its fault, payload and role policy before enabling it.

### Running Tideway Arcade

Preserve the issued profiles. Back them up before migration. Do not reprovision. On a new
checkout follow the provisioning section once per group. Stop the
corresponding legacy group before starting. The mall launcher acquires
the same lock. The first launch appends the versioned fictional plan
and seals it. Subsequent runs require identical configuration. Use an
independent copy if retaining a database readable by the old M4 binary.
Older binaries cannot decode the new action types.

| Action | Three stations | Five stations |
|---|---|---|
| Launch with simulators | `make mall` | `make mall-five` |
| Without windows | `make mall-headless` | `make mall-headless-five` |
| Stop entire group | `make stop` | `make stop-five` |

The operator can use the following commands from another terminal.
Append `MALL_DIR=private-five` to each control for the larger profile.
Use `DEVICE=ID` to address a different compatible anchor in the plan.
The default camera is #10 and the default staff door is #11.

| Command | Simulator operation |
|---|---|
| `make camera-loss`, `make camera-restore` | Remove or restore the synthetic signal |
| `make door-forced`, `make door-held` | Report an open leaf with the selected fault |
| `make door-normal` | Clear fault and close the simulated leaf |
| `make device-offline`, `make device-online` | Suspend or resume this device's reports |
| `make door-fail`, `make door-timeout` | Reject or ignore requests until door-normal |
| `make stop-simulators`, `make simulators` | Disconnect or restart all simulated endpoints |

These local commands reach only the simulator through a private Unix
socket. The simulator process environment is trusted. The default
heartbeat is one second. Set INTERVAL from 0.25 to 1 on launch for
additional samples. Freshness thresholds are two and six guest seconds.
A restart creates new simulator state and sends fresh reports.
A new group uses a new ephemeral key. The network launcher cleans up
the simulator, temporary files and QEMU guests when stopped.


### Independent workstations

Start the group as usual. Leave the launch terminal open. Close an
individual workstation through the window manager. The launcher
reaps that child and detaches only its Ethernet port. Core continues
to serve even with zero workstations. With the two-second heartbeat
interval, after four guest seconds without a heartbeat Core marks the
station stale and excludes it from the online count. After twelve
guest seconds it goes offline and Core invalidates its session. No
automatic VM restart occurs.

| Group | Reopen a closed workstation | Allowed WS values |
|---|---|---|
| Three | `make restart-workstation WS=2` | 2 through 4 |
| Five | `make restart-workstation-five WS=6` | 2 through 6 |

Use the same MALL_DIR (three) or FIVE_DIR (five) override on start,
restart and stop. This also works with network and headless launches.
The command starts a closed node and refuses a live duplicate. It
reports process launch. Wait for secure login before entering a
credential. If Core still has the previous session, allow the old
heartbeat lease to expire. MallShell retries its connection. The new
guest uses the same identity, MAC, IP and disk and fresh entropy.
Sign in again for a scoped snapshot. Never reissue the group to reopen
a workstation.

The directory owner controls a private Unix datagram socket named
.stations. Requests carry just the provisioned node number. No shell
commands, emulator commands, arbitrary disk paths or network listeners
are exposed. Stop requests, Ctrl+C or Core window closure shut down
only this launcher and its children. A network link outage while Core
is running leaves the windows open. Standalone modes retain single-VM
lifetime. QEMU monitor quit requests allow two seconds before bounded
terminate and kill fallback. MallFS recovery still applies on reboot.

## M6 simulator controls

Run `make mall` or `make mall-five` first. Both provide the v2 plan,
one authenticated field stream and all 76 endpoints. For the larger
profile append `MALL_DIR=private-five` to each simulator command,
for example `make energy-peak MALL_DIR=private-five DEVICE=122`.
The launch, station restart and stop targets for five stations use
FIVE_DIR. Host controls change simulator behaviour only. No command
edits guest storage, signs in a user or bypasses guest authorization.

| Endpoint | Example controls |
|---|---|
| Meter 116 | `make energy-normal`, `make energy-warning`, `make energy-peak` |
| Meter link | `make meter-offline`, `make meter-online` |
| Lighting 117 | `make light-offline`, `make light-online`, `make light-fail`, `make light-timeout`, `make light-normal` |
| PA 118 | `make pa-offline`, `make pa-online`, `make pa-fail`, `make pa-timeout`, `make pa-normal` |

DEVICE overrides the example ID. Add three per area up to 137, 138
and 139 respectively. Invalid command and device combinations fail.
Offline pauses reporting. Online resumes it. A normal command clears
the scenario mode. Set fail or timeout before confirming a guest
command to see rejection or an uncertain result. Use normal to resume
ordinary commands. Stopping all simulators may also trigger incidents.

The meter payload carries source epoch and elapsed milliseconds as
two little-endian u32 values. The bits field holds unsigned W. Base
loads start at 4000 W and rise by 420 W per area, with a varying
0–749 W term. Warning uses 9400 W and peak defaults to 16500 W.
The Simulator constructor accepts peak in W and an optional deterministic
250 ms profile. Test-only scenarios include invalid, duplicate,
backwards and reset. See [energy storage](DATABASE.md#energy-history).
Lighting uses 0 for off or 1–100 percent. PA uses template IDs 1–5,
adds 8 to the ID during progress after two seconds, then reports
zero after five seconds. Only ordinary registered test endpoints
receive commands. The Field v1 authenticated adapter is the sole
transport. Modbus TCP has no provisioned peer or equivalent device
authentication in this deployment. There is no external bridge.

## M7 simulation and measurement

The 2D map, 3D twin and detailed workspaces use the existing station
connection. Neither projection adds a port. Menu choices change local
filters and cannot expand Core's authorized plan or event stream.
Use `make MALL_DIR=private-five camera-loss DEVICE=41` to affect the
ground-floor demonstration camera and substitute `camera-restore` to
restore it. The camera at ID 10 is the default in the CCTV list.
The control socket belongs to the selected local deployment.

The simulator implementation is scripts/simulator.py. scripts/scenario.py
limits injected changes to matching fictional endpoint types.
`make stop-simulators` and `make simulators` affect only the selected
profile's generators. Wait for fresh reports before issuing another
command. The one-hour driver uses separate temporary identities, a
half-second simulator interval and extended test session lifetimes.
Production defaults and the issued deployments remain unchanged.
