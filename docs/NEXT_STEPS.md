# M6 handoff

Work only on feature/complete-mall-operations from 0faaa9e. M5 was
already on main. Keep both private profiles stopped during copy tests.
Use the commands in ENVIRONMENT.md with the local Xvfb environment
where needed. See PROJECT_LOG.md for the GTK reproduction and
DATABASE.md for the offline backup procedure.

1. Verified the issued profiles with existing open incidents. Tested both
   zero and nonzero incident prefixes. Never change an issued disk to
   obtain a clean test fixture.
2. Verified independent workstation lifecycle, including GTK closure, restart, duplicate
   rejection, unaffected peers, Core-only group shutdown, network loss
   and recovery at both sizes under TCG and KVM. See TEST_REPORT.md.
3. Verified catalog migration at 0e6c050 after 24c664c. Verified the gateway,
   energy acquisition and history at 374736b. Verified service commands,
   UTC schedules and simulated PA at ae94157. Verified shop directory
   service at 56f20b6. Verified
   atomic private inventory, scoped protocol and events at cc5f6f6. Verified
   operational history at e03000c and native energy at 0d06e0b. Verified
   native lighting and PA at 8b88e4e and the
   directory and inventory forms at 5e9a22d. Verified reports at bcb1c30 and map layers. Verified role dashboards and administration. Verified diagnostics, mixed workload and reboot at d991cc2. Verified extended launcher controls.
4. Verified post-launcher lifecycle and load on both accelerators. Finish GTK and account reruns
   and complete security, load, recovery and regression checks before
   accepting any M6 milestone claim. No merge or M7 work.

# Historical M5 handoff

The active branch is feature/mall-operations. Its base is the verified
M4 checkpoint c26ff53, also the tip of main and feature/network-authentication
at M5 entry. Keep this feature branch separate. No merge or M6 work
is authorized. Preserve M1 through M4 and the verified M5 guest code
at ee7984a. The synchronization reader correction is at 2b6e30e.

## Reproduce the demonstration

1. Follow [the M5 verification sequence](../ENVIRONMENT.md#m5-verification)
   after changes. Use disposable volumes and copies of issued profiles.
   Keep private, private-five and .demo-accounts out of version control.
2. To demonstrate on a provisioned group follow the
   [operator guide](../README.md#start-m5). Keep a pre-M5 backup for
   compatibility with old binaries. The first launch seals the layout.
   Existing account updates still use the [authenticated procedure](NETWORK.md#development-passwords).
3. Review the [runtime evidence](TEST_REPORT.md#m5-verification-on-ee7984a)
   and [operating limits](KNOWN_ISSUES.md#m5-operating-limits).
   On another desktop, recheck native scaling and the cursor at the
   screen edges before claiming the same pointer precision.

## Deferred work

When M6 is authorized, start with a versioned meter record linked to
an existing zone, a read-only simulator adapter, scoped measurements
and a retention test on a disposable copy of an M5 database.
Energy history and alerts, lighting, PA, tenant inventory and reports
are future modules. Keep life-safety infrastructure and real equipment
outside the simulation. Plan offline key rotation, archival, capacity
alerts and load tests before expanding beyond five workstations.

The one-hour continuous multi-VM reliability soak, scheduler comparison
and final performance measurements remain part of final project testing.
