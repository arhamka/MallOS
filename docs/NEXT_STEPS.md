# M7 recovery record

Work on feature/final-release, from verified M6 at 972703a. The
original M6 branch, main and v0.6.0-m6 all resolved to that revision.
The user reports passing the 30 manual checks. Retain the supplied M7
request as the acceptance checklist. No merge, release tag or publication.

## Baseline passed on KVM and TCG

Built images and captured [login](evidence/m7/before/display-login.png),
[overview](evidence/m7/before/display-page-0.png) and
[map](evidence/m7/before/display-page-1.png) on KVM. The paired
display test passed on both accelerators. Completed all verification
commands in ENVIRONMENT.md before changing guest code. Local logs in
build/m7-base-{kvm,tcg}/ are ignored. Verify exit status before
counting a suite. Keep the graphical workload on its own desktop.

Typography, icon, surface, boot, login, shell and initial operational
view passes are recorded in PROJECT_LOG.md. Full visual acceptance,
final performance review and broader role checks remain. Both accelerators passed the initial 3D, profile preference and orbit tests. Follow
with the final review of the concept matrix,
resource stress, failure tests,
security review, both regression suites and continuous six-guest soak.
Rebuild independently and package only after those pass. Capture final
evidence and complete the academic report, presentation, demo,
recording, viva and final acceptance matrix. The scheduler comparison passed on KVM and TCG. See SCHEDULER.md.

## Preserved M6 handoff

The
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

Before any expansion beyond five workstations, revisit archival,
capacity alerts, offline key rotation and load limits. Longer
energy rollups and private export storage require their own design.




## Current task

Validate reliability instrumentation, review failure and security coverage and run full regression. See the latest local checkpoint with `git log -1 --oneline`.

The KVM restart rehearsal and negative trace cases now pass. Full
regression and both uninterrupted runs are still pending. Run
`bash scripts/verify_m7.sh` with ACCEL selected and private X11 tools
on PATH. Keep separate build trees when running concurrently because
stress changes the kernel. Run `python3 scripts/reliability.py` only
after regression. Require both the duration and final audit PASS.

After 87f00ec the scoped layer selector, hints, HD and shell checks
passed on both accelerators. Next run the preserved M7 driver with
the added restart oracle, identity checks and stress restoration guard.

The post-login recording is verified at build/recording/MallOS.mp4.
Both full regression runs started at 11:42 UTC on 28 December with
guest b4be6f2. Follow build/m7-final-{kvm,tcg}.log and check exit status.
The TCG driver uses a disposable source tree with snapshots and copies
stage logs back at shutdown. Do not rebuild in place during the run.

The base regression through the M5 gateway and operation checks
passed on KVM and TCG. Preserve build/m7-resume/boot-normal.png and
the final logs. Continue M5 launcher and M6 integration, renderer,
scheduler, graphical, resource and reproducibility checks before the
two-hour-equivalent pair of independent one-hour runs. Never add short
intervals together to meet the duration.

KVM and TCG have passed through M6, raster and scheduler. The archived
scheduler trials match. Both real WSLg checks succeeded. Finish checking
the GUI and reproducibility stages, then run the two independent hour
exercises. The drafts in scripts/academic.py and scripts/release.py
need final evidence and end-to-end verification.

Both 22-stage suites passed. The real one-hour exercises were launched
at 12:31 UTC on 28 December 2026. Check build/m7-hour-kvm.log and
build/m7-hour-tcg.log. Do not disturb live guests or rebuild images.
Each log's first line names its JSONL evidence. Require the final
PASS and replay for each. Never concatenate partial runs. Afterward
verify reproducibility again and finish the release and academic set.

Both full hours, independent replay and post-soak clean builds passed.
The two JSONL traces and measurements are in docs/RELIABILITY.md.
The next task is packaging, evidence capture, academic delivery and
the final acceptance audit. There is no pending guest code change.

After 826c6d0 the clean source archive rebuilt byte-identically.
Repackage from the final committed tree once the evidence, report,
deck and guides are verified. Keep local outputs ignored under build.

Local archive verification passed. Runtime gallery and evidence index
are assembled. Finish editable academic artifacts, guides and the
final local package, then verify its hashes, commit and clean status.

The report and 20-slide presentation build and reopen from local sources.
Complete guide validation and the final archive from a clean checkpoint.

The live route, scenario choices and viva are ready. Finalize the
recovery summary and compare both local packages to the committed
source and verified guest hashes.
