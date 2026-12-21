# MallOS M6 demonstration and verification

The branch is `feature/complete-mall-operations` from `0faaa9e`
(v0.5.0-m5). Core and MallShell execute in Ring 3 on the x86-64
MallOS kernel. A Python launcher supervises QEMU and a separate
simulator supplies fictional telemetry. All decisions, authorization,
storage, incident correlation, charts and operator screens run in the
guests. No physical equipment is involved.

## Start and stop

Install the [documented dependencies](../ENVIRONMENT.md). From the
repository root run `make -j8 images`. The bootable artifacts are
`build/server.img` and `build/workstation.img`. The launcher selects
KVM when available. Prefix a command with `ACCEL=tcg` for emulation
or `ACCEL=kvm` to require acceleration.

**Preserve existing deployments.** Stop the group and follow the
[backup and migration procedure](DATABASE.md#m6-backup-and-migration-procedure)
before first launch. Copy the whole private directory under its lock
and verify it. Try schema 2 on a second copy. Keep the original
generation offline. On an empty checkout only, `make provision` and
`make provision-five` issue the respective private profiles. Never
reprovision an existing group to restart a guest.

| Group | Graphical | Headless | Reopen one closed station | Stop group |
|---|---|---|---|---|
| Core plus three | `make mall` | `make mall-headless` | `make restart-workstation WS=2` (2–4) | `make stop` |
| Core plus five | `make mall-five` | `make mall-headless-five` | `make restart-workstation-five WS=6` (2–6) | `make stop-five` |

Leave the launch terminal running. Use the selected local handout in
private or private-five. Do not copy credentials into shell history or
screenshots. For a copied profile use MALL_DIR on the three-station
targets or FIVE_DIR on the five-station targets. **Simulator controls
always use MALL_DIR**. For example, `make energy-peak MALL_DIR=private-five`
targets meter 116 in the six-VM group. See the [full controls](NETWORK.md#m6-simulator-controls)
for warning, peak, offline, online, fail, timeout and reset-to-normal
actions, and [legacy scenarios](NETWORK.md#running-tideway-arcade)
for camera, door and whole-stream faults. The plain `make network`
and `make network-five` modes omit simulators.

### What changed when a window closes

The original GTK reproducer closed WS-02 with Alt+F4. The relay
treated socket EOF as an unexpected port closure, unwound its cleanup
stack and terminated all three surviving QEMU children. The launcher
also treated any child exit as group termination. See the
[reproduction log](PROJECT_LOG.md#m6-entry-from-0faaa9e).

At 24c664c, scripts/network.py introduced per-port removal, queue
disposal and child reaping for live groups. Core owns group lifetime.
A private station socket serializes requests against the provisioned
node list. Duplicate starts are refused. A restart preserves the disk
inode, certificate, IP and MAC, draws new entropy and starts at secure
login. The guest heartbeat moves a missing station to stale after four
guest seconds and offline after twelve. A link outage alone keeps the
windows open. Core closure and stop remove the selected group's
simulator, transient files, sockets and remaining children.

### Upgrade and recovery

The first mall launch verifies the old chain, seals the original 115
anchors if necessary, appends 24 area anchors and seals 139. It then
initializes 30 public shop listings and nine fictional product records
in three units. Committed records are reused on restart. The v2 plan
rejects a v1 manifest. Restore a complete matching generation on a new
copy if recovery is needed. Never patch the log or combine unrelated
identity and storage generations. Tests used disposable media exclusively.

## Demonstration scenarios

Run the five-station group with Administrator, Manager, Security,
Facilities and Tenant signed in separately. Use a disposable copy for
any demonstration that changes records. In the steps below add
`MALL_DIR=private-five` or the selected copy to each field control.

| Scenario | Operator exercise and observed check | Automated evidence in scripts/ |
|---|---|---|
| A | Close WS-02, observe offline status and surviving events, reopen it and sign in. Close every station, reopen one, then close Core. Check group cleanup. | lifecycle.py, profile_isolation.py |
| B | Check the four floors, 30 shops and all online devices. Open CCTV, Doors and the incident list. Inspect the map on each role. | mall_profiles.py, mall_gui.py, m6_gui.py dashboards and layers |
| C | Let ten-second samples arrive. Switch floor, zone, range and chart. Run `make energy-peak` then `make energy-normal`. Check one correlated incident and normal readings on authorized stations. | energy_test.py, m6_gui.py energy |
| D | On Facilities select light 117, set 42 percent, review and confirm. Check the endpoint result on Manager. Try cancel and a read-only role. | control_test.py, m6_gui.py controls |
| E | Use the UTC demo schedule. Check on and off actions and reboot. Each eligible edge is dispatched once. | control_test.py, mixed_test.py |
| F | Preview a template in PA zones and confirm an ordinary endpoint. Observe start, progress, completion and history. | control_test.py, m6_gui.py controls |
| G | On Tenant add an article with 10 units, edit the threshold to 4, remove 6 and add 5. Check low and replenished status and the second authorized session. | inventory_test.py, m6_gui.py inventory |
| H | Run the dedicated two-tenant fixture. Another principal cannot read stock, fetch movements, modify records, subscribe globally or receive private events. | inventory_test.py |
| I | On Manager filter activity, incidents, availability and power. Compare private movement, summary and low-stock reports with Tenant's own book. | activity_test.py, m6_gui.py reports and inventory, tests/reports.c |
| J | Run `make meter-offline`, `make light-offline` and `make pa-offline`. Wait for late and offline, then use the corresponding online controls. A recovered condition still needs operator disposition. | mall_launch_test.py, mixed_test.py |
| K | Keep a feed open while another role monitors power, a third controls lights, a fourth announces and the tenant updates stock. Check event scope and Core counters. | mixed_test.py |
| L | Stop and reopen the same copied deployment. Sign back in. Verify energy, incident, timer, announcement journal, private stock and the audit prefix. | mixed_test.py, area_test.py and module replay tests |

## Acceptance matrix

| Proposal MVD | Verified behaviour and test |
|---|---|
| 1. Boot and 2. Native GUI | FR-01. Limine and OVMF boot the same kernel into Core diagnostics or workstation login. The service console is local. MallShell uses the framebuffer, PS/2 and absolute pointer. Boot, GUI and pointer suites cover controls and rendering. |
| 3. Multiple VMs | FR-19. Both sizes have distinct node identities and separate volumes. Launcher, presence, registry and lifecycle tests cover independent operation. |
| 4. Authentication and roles | FR-02–04, FR-24. Five native dashboards, role checks, expiry, lockout, logout, account revocation and fresh sessions. See the [permission matrix](SECURITY.md#effective-m6-role-matrix). |
| 5. Network | FR-02, FR-11. Mutual TLS, pinning, unenrolled peer denial, two separate NICs, wrong-interface refusals, authenticated telemetry and protected fixtures. |
| 6. Floor plan | FR-05, FR-17. Four floors, zone selection, shops, seven layer choices beyond the overview, pan, zoom, fault hit testing and linked navigation. |
| 7. Security | FR-06–11, FR-22. Synthetic feeds and view audits, signal and door faults, command acknowledgements, case assignment, resolution, admin audit and replay. No footage export path exists. |
| 8. Power | FR-12. Eight disjoint common-area meters, stored samples and alerts. FR-13 daily and monthly rollups are an unimplemented Should requirement. |
| 9. Lighting and PA | FR-14–16. Confirmed ordinary controls, persistent UTC rules, manual override, previewed fictional announcements and audited endpoint outcomes. |
| 10. Directory and inventory | FR-17–18. Searchable listings, authorized edits, per-unit prices in paisa, versioned stock and private alerts. |
| 11. Resilience | FR-19–22. Heartbeats, redacted replay, bounded event history, fresh snapshots on rollover, restart and interrupted storage recovery. |
| 12. OS foundations | FR-23. Core diagnostics and serial snapshots show real resource, scheduler and device counters. See concept checks below. |

| Original OS concepts | Runtime evidence |
|---|---|
| 1 boot, 2 kernel initialization | Both roles, invalid role, damaged initrd and startup markers |
| 3 processes, 4 threads, 5 scheduling | Process ownership, limits, thread stack and register preservation, preemptive MLFQ, idle and boost stress |
| 6 memory, 7 interrupts | Frame exhaustion and reuse, controlled page faults, heap coalescing, vector counts, IST breakpoint and IRQ0 |
| 8 I/O, 9 filesystem | Input, framebuffer, PCI and VirtIO, VFS, USTAR, capacity, WAL replay, corruption and injected read failure |
| 10 networking | Ethernet, ARP, ICMP, UDP, TCP loss and retransmit, protected sockets, TLS, two-NIC isolation |
| 11 IPC, 12 synchronization | 1024 delivered messages, process cleanup, lock/wait counters and boot synchronization checks |
| 13 protection | Ring 3 fault containment, syscall validation, private mappings, capability denial, role and tenant tests |

## How the measurements and controls work

- Each of the eight ordinary areas is a separate load. Core integrates
  the previous validated W reading over the elapsed source milliseconds.
  A new epoch, bad sample or gap over 2000 ms breaks the interval.
  Divide watt-ms by 3,600,000,000 for kWh. Power displays use kW.
  The selectable chart uses 360 persisted ten-second buckets, about
  one hour at nominal tick rate. Missing samples break plotted lines.
  Three consistent readings establish warning, abnormal or recovery
  state. Defaults are 8500 W and 12000 W. A new fault on an open
  case updates the same incident.
- Every eligible light supports off and levels 1–100. Each light has
  one enabled or disabled weekly UTC rule. Manual override holds until
  resume or edit. The server checks authorization again at dispatch.
  A journaled edge prevents duplicate execution. Missed downtime
  actions are skipped. PA accepts five fictional templates on one
  eligible endpoint at a time. It shows playback without audio.
- Each shop has 64 lifetime product slots. Prices use integer PKR
  paisa. Core serializes expected-version checks and one journal append.
  A conflict requires a refresh. Low means positive stock at or below
  threshold. Zero means empty. Only an empty product can be archived.
  The SKU stays reserved. An administrator sees a redacted audit entry
  for a private change. No other unit receives the event.
- The reporting UI uses a 256-transition operational index, the energy
  ring and 64 private movements per unit. The append-only audit history
  remains separate. See [data formats and limits](DATABASE.md),
  [MallProto](MALLPROTO.md), [architecture](ARCHITECTURE.md),
  [system calls](SYSCALLS.md) and [trust boundaries](SECURITY.md).

## Evidence from actual QEMU displays

Each link opens a guest framebuffer capture from a disposable deployment.
The GTK tests use Xvfb and Openbox. The five role captures use temporary
test identities.

| Subject | Captures |
|---|---|
| Dashboards | [Administrator](evidence/m6/m6-dashboard-admin.png), [Manager](evidence/m6/m6-dashboard-manager.png), [Security](evidence/m6/m6-dashboard-security.png), [Facilities](evidence/m6/m6-dashboard-facilities.png), [Tenant](evidence/m6/m6-dashboard-tenant.png) |
| Administration | [Accounts](evidence/m6/m6-accounts.png), [Workstations](evidence/m6/m6-stations.png), [Audit](evidence/m6/m6-audit.png) |
| Energy | [Live](evidence/m6/m6-energy.png), [History](evidence/m6/m6-history.png), [Floor](evidence/m6/m6-energy-floor.png), [Abnormal](evidence/m6/m6-abnormal.png), [Offline](evidence/m6/m6-energy-offline.png) |
| Lighting | [Zones](evidence/m6/m6-lighting.png), [Brightness](evidence/m6/m6-brightness.png), [Schedule](evidence/m6/m6-schedule.png) |
| PA | [Eligible zones](evidence/m6/m6-pa.png), [Playback](evidence/m6/m6-announcement.png), [History](evidence/m6/m6-pa-history.png) |
| Shops | [Directory](evidence/m6/m6-directory.png), [Contact edit](evidence/m6/m6-directory-edited.png), [Inventory](evidence/m6/m6-inventory.png), [New item](evidence/m6/m6-inventory-add.png) |
| Stock | [Adjustment](evidence/m6/m6-stock-adjust.png), [Low](evidence/m6/m6-low-stock.png), [Replenished](evidence/m6/m6-replenished.png) |
| Reports | [Operations](evidence/m6/m6-operations.png), [Incidents](evidence/m6/m6-incidents-report.png), [Power](evidence/m6/m6-power-report.png), [Stock](evidence/m6/m6-stock-report.png), [Movement](evidence/m6/m6-movement-report.png), [Shortages](evidence/m6/m6-shortages-report.png), [Availability](evidence/m6/m6-availability.png), [Stations](evidence/m6/m6-stations-report.png) |
| Maps | [Layers](evidence/m6/m6-map.png), [Zoom](evidence/m6/m6-map-zoom.png), [Open incidents](evidence/m6/m6-map-incidents.png) |
| Health | [Core](evidence/m6/m6-core.png), [Station offline](evidence/m6/lifecycle-5-offline.png), [Recovered](evidence/m6/lifecycle-5-recovered.png), [Link down](evidence/m6/lifecycle-5-link-down.png), [Link restored](evidence/m6/lifecycle-5-link-restored.png) |

## Performance and limits

The overloaded five-login test originally produced 52 false late
reports. Reading up to four 4096-byte batches per sweep and servicing
the gateway between password verifications removed those transitions.
A separate reboot batch produced 53 false late transitions on KVM.
A single pre-batch monotonic cutoff removed those too. Field deadlines
remain two and six guest seconds. A genuine disconnection still causes
late then offline status. Under load, elapsed host time can be longer.
See [gateway measurements](TEST_REPORT.md#m6-energy-and-telemetry)
and [replay evidence](TEST_REPORT.md#m6-gateway-timeout-sweep).

In [six-VM testing](TEST_REPORT.md#six-vm-load-and-recovery), with
five active sessions and 250 ms telemetry, QEMU used 1.42 CPU cores
on TCG and 1.48 on KVM over 49.20 and 47.95 seconds respectively.
Summed process RSS grew by 2 MiB in each sample. All three cut
endpoints returned to healthy status within 0.32 host seconds of
re-enabling reports. All 76 endpoints were online with no pending
command at the end. No VM memory or CPU limits were raised.

[Operating limits](KNOWN_ISSUES.md) include short chart retention,
bounded recent reports, synchronous disk flushes and sensitivity to
host load. No real devices, emergency commands, external Modbus,
speaker output, payments or physical-hardware validation are included.
Report export would require a safe per-user storage grant on shared
workstations. No CSV feature is exposed. The graphical tests did not
drive a physical desktop or WSLg compositor.

The one-hour soak, formal scheduler comparison, full performance and
security reviews, extended fault injection, release packaging, final
documentation, academic report, presentation and recorded demonstration
remain outside this milestone. M7 requires authorization.

## Reproduce the verification

Use [the test environment](../ENVIRONMENT.md#m6-verification) on a
host with QEMU, OVMF, the pinned build inputs, Xvfb, Openbox and
xdotool. Keep deployed profiles stopped during copying. Select tcg
first, then kvm on a host with access to /dev/kvm.

```sh
export ACCEL=tcg
make -j8 images
make regression
make stress
make -j8 images
make account-test pointer-test
python3 scripts/launchtest.py --gtk
make m5-integration
make m6-integration
make reproducible
```

These commands group the individual checks run throughout implementation.
The [test record](TEST_REPORT.md) distinguishes subsystem checks from
the final guest-image regression. It includes interrupted runs and
their reruns, storage and protocol negative cases, native input,
host resource sampling and reproducible image hashes. See the
[project log](PROJECT_LOG.md) for checkpoint history.

| Verified checkpoint | Change |
|---|---|
| 0faaa9e | M5 base on main |
| 24c664c | Independent workstation lifecycle |
| 0e6c050, 374736b, ae94157 | Catalog migration, power and controllers |
| 56f20b6, cc5f6f6, e03000c | Directory, inventory and scoped activity |
| 0d06e0b, 8b88e4e, 5e9a22d, bcb1c30, 1441b73 | Native views, reports, map layers and input |
| 1182c7d, c7cd67b | Gateway clock correction and administrative dashboards |
| d991cc2 | Final guest code, diagnostics and mixed recovery |
| 0ae1339 | Standard mall launchers and simulator commands |
| dbe9a21 | Extended profile load, lifecycle captures and shutdown diagnostics |

### Final image checks

Both TCG and KVM passed the M1–M5 regression components, scheduler
stress, lifecycle, deployment isolation, five-role issued-profile
checks, account and pointer tests, native M6 scenes, extended sync,
mixed operation and reboot. An extended camera fault reached all
three authorized caches 26–186 ms after Core publication across four
observations. Including the simulator, the same runs took 520–950 ms.
See [screen timings](TEST_REPORT.md#native-screens-on-the-final-images)
and [image digests](TEST_REPORT.md#regression-on-the-final-guest-images).
The current build and two clean independent builds agreed byte for
byte. The final documentation checkpoint can be identified with
`git log -1 --oneline -- docs/M6_REPORT.md`.

### Reading the proposal targets

The [regression results](TEST_REPORT.md) cover NFR-01 and NFR-02
with normal boot, input and cache timings. These are observed values,
not guaranteed deadlines. For NFR-03 the failure and reconnect tests
are complete and the one-hour soak is reserved for M7. The M5 policy
for NFR-04 reports stale within two nominal one-second device intervals
or two two-second station heartbeats. Offline follows at six intervals.
The 250 ms simulator stress mode increases sample frequency without
shortening those fixed deadlines. Host stalls can delay both states.

NFR-05 and NFR-06 use pinned mutual TLS, guest password verifiers,
authorization, redaction and ordinary simulated targets. The private
development handouts remain plaintext host secrets. NFR-07 and NFR-08
are exercised with native controls and five stations on 76 devices.
NFR-09 to NFR-12 are covered by the documented interfaces, isolated
feature branch, QEMU UEFI target, serial and console counters, and
MallFS failure and replay tests. No merge or physical deployment is
part of this work.
