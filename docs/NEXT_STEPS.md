# M5 recovery and verification

Work on feature/mall-operations. The starting checkpoint is c26ff53.
The issued groups are private and private-five. Never run tests on
the original volumes or log private account data.

Current gate is baseline verification. Next verify the MallDB upgrade
against a sealed v1 history with reference validation, idempotence,
interrupted migration, corruption and reboot checks.

Outstanding acceptance gates in dependency order

1. Two isolated interfaces, positive and prohibited network paths.
2. Core adapters, authenticated telemetry, fault handling and simulator
   controls for at least 50 simulated devices per NFR-08.
3. Persistent state, synthetic feeds, ordinary lock and unlock with
   confirmation, timeout, failure and deduplication, incident history.
4. Scoped MallProto operations, direct denial tests, live fan-out and
   reconnect with replay. Preserve table 12.2 and audit all views.
5. Native overview, map, CCTV, doors, incidents, shops, Core metrics.
6. Scenarios A through I on disposable media, 4 and 6 VM demonstrations,
   Xvfb window and fullscreen, scheduler stress, regression on TCG
   and accessible KVM, reproducibility, latency and resource evidence.
7. Publish test evidence and instructions, record limitations and verify
   a clean Git checkpoint. No merge or M6. Keep the final project soak.

## Historical handoff after M4

Keep feature/network-authentication separate from main. M5 is outside
the current authorization. Retain the M1, M2, M3 and M4 checkpoints and
use the M4 [verification guide](TEST_REPORT.md) before dependent work.

For a live five-role demonstration use `make network-five` after
one-time `make provision-five`. Keep the smaller default on its own
media. Use `make update-accounts` for [local password changes](NETWORK.md#development-passwords).
Keep operator handouts private. Verify account changes with
`make account-test` on TCG and accessible KVM. After input or launcher changes run both [desktop tests](../ENVIRONMENT.md#graphical-input-tests)
on TCG and accessible KVM alongside the headless regression. Before
claiming coverage on other hosts, repeat the edge and drag checks in
their native compositor, especially with mixed monitor scaling.

The first proposed M5 task is to define the simulated device gateway
contract and restricted second network. Specify device identity, allowed
telemetry, routing, fault states, Core-only command authorization and
audit before adding a simulator. Keep workstation sockets confined to
Core. Future CCTV, doors, lighting, energy, inventory, incidents, PA and
shop modules currently have permission categories only. Never add
control paths to protected life-safety systems or real equipment.

Retain the project-wide one-hour multi-VM reliability soak, scheduler
comparison and performance measurements for final project testing.
Before larger simulated deployments, plan log archival, offline key
rotation, capacity alerts, and load tests beyond the verified five
interactive workstations.
