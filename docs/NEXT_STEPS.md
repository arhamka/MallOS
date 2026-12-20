# M5 handoff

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
