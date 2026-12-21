# M6 handoff

Keep `feature/complete-mall-operations` separate from main. Both
main and v0.5.0-m5 already pointed to 0faaa9e at entry. The
[lifecycle correction](NETWORK.md#independent-workstations) is
24c664c. The final guest implementation is d991cc2. Schema 2 launcher
controls are at 0ae1339 and the issued profile checks at dbe9a21.
The [M6 report](M6_REPORT.md) maps the other checkpoints and evidence.

## Reproduce the current work

1. Use the [M6 test commands](../ENVIRONMENT.md#m6-verification)
   and [test record](TEST_REPORT.md). Stop both interactive groups
   during snapshot tests. Use disposable images. Keep private,
   private-five, .demo-accounts and local handouts outside Git.
2. Before first launch of either existing profile, make a verified
   offline backup. Follow [the database procedure](DATABASE.md#m6-backup-and-migration-procedure).
   Keep each profile's keys, node IDs, volumes and audit prefix together.
3. Run the [demonstration](../README.md#start-m6) on a separate copy.
   The first mall launch seals the extended plan. Reopening a station
   uses its current identity. Do not provision again. See the
   [account procedure](NETWORK.md#development-passwords) for changes.
4. Review [operating limits](KNOWN_ISSUES.md) and use the GTK controls
   to check cursor alignment and fullscreen scaling on the intended
   desktop. These runs used dedicated Xvfb displays.

## Milestone boundary

No merge and no M7 work without explicit authorization. When M7 is
authorized, start with a one-hour instrumented six-VM soak on a
disposable copy. Compare pre/post audit, queue, memory and guest
scheduler counters. Keep the formal scheduler comparison, final
performance evaluation, security review, hardening, fault injection,
packaging, academic report, presentation and recorded demonstration
for that milestone. Maintain the simulation-only boundary.

Before any expansion beyond five workstations, revisit archival,
capacity alerts, offline key rotation and load limits. Longer
energy rollups and private export storage require their own design.
