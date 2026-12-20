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
Tab, enter its generated password, then press Enter. Use only synthetic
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
The six guests request 1,536 MiB of guest memory in total, plus host
overhead. Use private-five/accounts.txt for that profile only.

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
or click Log out to end a session. A network interruption clears access
and requires a new login after the server is reachable.

For a separately provisioned default directory, `WORKSTATIONS=N` still
selects the issuance and launch count. Increasing the launch count
does not issue keys or alter a sealed registry. Use the matching stop
target from another terminal in this checkout, Ctrl+C, or close a window.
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
accessible KVM, otherwise TCG. Each instance requests 256 MiB. Avoid
running multiple complete suites together, particularly on slow disks.
The launcher supports 1–12 active workstations within the server slot
limit. At issuance the registry can provision additional offline
identities up to 31 stations. The deterministic images contain no
node-specific keys. Keep the whole private directory paired with its
volumes. There is no automatic key rotation or destructive reset.
To use a separate development deployment, provision a new directory
and pass `--directory PATH` to scripts/network.py for both start and stop.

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
Future simulated gateways require a separate network and a Core-owned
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
