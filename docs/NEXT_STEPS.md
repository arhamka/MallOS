# Graphite v1.0.0

Use the [release report](FINAL_RELEASE_REPORT.md) and
[checklist](FINAL_RELEASE_CHECKLIST.md) for the release procedure.
Retain the verified guest binaries, historical archives and original
deployments. Keep personal handouts and test evidence private. No
further milestone is authorized. The following entries are historical.

## Stage 2 complete · 30 December 2026

Wait for explicit authorization before Stage 3. The [user manual](USER_MANUAL.md),
[quick start](QUICK_START.md) and [Stage 2 report](FINAL_STAGE_2_REPORT.md)
record the documentation handover. Keep the matching Windows files,
`build/s2/out/` and `build/s2/SHA256SUMS` for later packaging. Do not
run clean in this checkout. No push, merge, release, tag or upload.

## Stage 1 complete · 30 December 2026

All 299 checks passed. The [Stage 1 report](FINAL_STAGE_1_REPORT.md)
and [checklist](FINAL_RELEASE_CHECKLIST.md) record both manual Windows
checks, including the cold launch after `da6fc72`. No retest is pending.
Keep the EXE and ini together, retain `build/s1/manual` and preserve
`build/s1/evidence/cold-05.81/` locally. Do not clean build, reissue
existing groups, stop an active workspace or upload the evidence.

The [inventory](FINAL_DOCUMENTATION_INVENTORY.md) remains available
for reference. Keep `feature/final-release` local. The handovers below
are historical.

# M7.2 private candidate

Use the separate M7.2 checkout on `feature/final-release`. The
filtered M7.1 baseline is c5022fe. All older checkpoint IDs in logs
refer to the preserved local history. Leave the original installations,
hand-ins, branch tips and archives intact. The candidate revision is
the full ID in REVISION and the target of the private prerelease tag.

- [Guest and gallery](M72_REPORT.md) at a75998f, [Windows controller](WINDOWS.md) at a3dcb25.
- Both [23-stage suites](TEST_REPORT.md) recorded at da1b607 and both
  [uninterrupted hours](RELIABILITY.md) at 471f150. The comparison
  includes the slow disk run, reverse order and temporary RAM storage.
- Reproduce the [package checks](RELEASE.md) with the exact candidate
  sources. Verify the candidate sidecar, all SHA256SUMS entries and
  the [private upload](PUBLICATION.md) before relying on a copy.
- For personal review, use the launcher and ini together in the new
  Windows folder. Select Complete and Balanced, open Diagnostics, launch
  and inspect [the demo route](DEMO.md). The optional Explorer folder
  buttons are separate from the completed Windows acceptance checks.
- Keep access private. The owner must approve a merge, official release
  or public visibility separately. No v1.0.0 tag is authorized.

Earlier notes below are historical.

# MallOS M7.1 handover • 29 December 2026

Use the most recent verified release on feature/final-release. The
revision in each package identifies its sources. For this checkout
the archive path is `build/MallOS-M7.1-$(git rev-parse --short=7 HEAD).zip`.
Verify its adjacent SHA-256 sidecar from build and see the local
build/m71/final.log. The earlier candidate is c66c328. Preserve
build/MallOS-M7-58dba33.zip. Do not merge, tag or publish.

- Guest build 206ddd9 passed both [22-stage runs](TEST_REPORT.md#m71-full-regression-at-206ddd9)
  and both [continuous hours](RELIABILITY.md) with independent replay.
- The [live desktop runs](M71_PERFORMANCE.md) distinguish ordinary
  expiration from transport failure. TCG passed the full 30 minutes
  with the issued policy. KVM passed with separate lab issuance. Its
  issued accounts reached the mandatory guest lifetime just before
  the host deadline. Preserve those limits.
- [The Windows controller](WINDOWS.md) passed ShellExecute on running
  Ubuntu, both group sizes, diagnostics, reattach, restart and cleanup.
  Physical Explorer input, folder window behavior and starting a stopped
  distribution remain manual checks on a suitable Windows desktop.
  Do not shut down an active WSL environment to force a cold test.
- The candidate ZIP passed fresh four- and six-VM KVM boots, shutdown,
  independent extraction, payload validation and a second source rebuild.
  The archive includes the editable report, 24 slides, video, guides and
  both UEFI images. Preserve the exact tested EXE and ini together.
- The next acceptance steps are the remaining Windows checks and
  owner review. Keep issued disks offline for tests and use locked copies.

All notes below are chronological recovery history. The current results
above supersede older task queues and interrupted runs.

## Original M7 recovery record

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

The final M7 evidence supersedes the original implementation queue.
See [the handover](M7_REPORT.md), [concept matrix](OS_CONCEPTS.md),
[security review](SECURITY.md), [renderer](RENDERER.md),
[benchmark](SCHEDULER.md) and [continuous runs](RELIABILITY.md).

## Preserved M6 handoff

The
[lifecycle correction](NETWORK.md#independent-workstations) is
24c664c. The final guest implementation is d991cc2. Schema 2 launcher
controls are at 0ae1339 and the issued profile checks at dbe9a21.
The [M6 report](M6_REPORT.md) maps the other checkpoints and evidence.

## Reproduce the current work

1. Use the [M7 test commands](../ENVIRONMENT.md#m7-verification)
   and [test record](TEST_REPORT.md). Stop both interactive groups
   during snapshot tests. Use disposable images. Keep private,
   private-five, .demo-accounts and local handouts outside Git.
2. Before first launch of either existing profile, make a verified
   offline backup. Follow [the database procedure](DATABASE.md#m6-backup-and-migration-procedure).
   Keep each profile's keys, node IDs, volumes and audit prefix together.
3. Run the [demonstration](DEMO.md) on a separate copy.
   The first mall launch seals the extended plan. Reopening a station
   uses its current identity. Do not provision again. See the
   [account procedure](NETWORK.md#development-passwords) for changes.
4. Review [operating limits](KNOWN_ISSUES.md) and use the GTK controls
   to check cursor alignment and fullscreen scaling on the intended
   desktop. These runs used dedicated Xvfb displays.

Before any expansion beyond five workstations, revisit archival,
capacity alerts, offline key rotation and load limits. Longer
energy rollups and private export storage require their own design.

## Final M7 recovery point

The guest is b4be6f2. The real display and operational checks are at
db56a1a. Both 22-stage runs are recorded at beb6c5b. The full monotonic
KVM and TCG hours and independent audit replays are at 826c6d0. The
local package builder is 0921fc9. The runtime gallery is 785a509, the
academic source and generator are d27ea5e and the live demo and viva
are b2dbaff. See the regression section of TEST_REPORT.md for failure
investigations. There is no pending guest fix.

Use `git log -1 --oneline` and compare `git rev-parse HEAD` to
build/submission/REVISION. Check the files with
`(cd build/submission && sha256sum --check SHA256SUMS)`. The package is
local and ignored. On a new checkout follow ENVIRONMENT.md to rebuild
the academic and recording outputs and RELEASE.md for both packages.
The actual hand-in date was unavailable. The title page identifies it
as a field for the group.

The next step is owner review. Preserve main, tags, issued profiles
and keys. Do not merge, tag, publish or start another milestone without
explicit authorization. Re-run the affected tests and the uninterrupted
exercise after any material guest change.

## M7.1 recovery

The user authorized M7.1 from 58dba33. Preserve build/MallOS-M7-58dba33.zip.
The original manual serial and CPU logs are copied under ignored
build/m71/manual. Investigate the simultaneous stale transition with
make mall-five on stopped-profile copies, then correct reliability before
launcher work. Repeat the interactive acceptance, both full regression
suites and both continuous hours on the final guest.

The WSLg baseline at 37859ad reproduced the outage with a controlled
Core pause. The first recovery and expiry controls are in TEST_REPORT.
Next verify the profile, memory, rendering and LAN changes against this
checkpoint. Run the independent station lifecycle and 30-minute issued
profile exercise, Windows launcher acceptance, complete dual regression
and fresh uninterrupted hours. Keep the old archive and original logs.

### M7.1 live recovery record

Guest and renderer checkpoints are 1ee721b and 8d205f0. The measurement
and stress driver checkpoint is e721fe4. See build/m7-interactive30-kvm.log
and build/m71/interactive30/data.jsonl. A valid result requires stress-end
at or above 1800 host seconds, the final audit-prefix check and a zero
exit. Do not count trial, earlier soak traces or a partial run. The
Windows native build uses scripts/windows.sh. The test driver needs
WSL interop and Windows TEMP for its executable only. Missing install
and missing scenario checks passed. Complete scripts/windows_test.py run,
the new delay guard, then both scripts/verify_m7.sh runs, fresh hours,
academic generation, recording and scripts/portable.py. Keep the
original M7 package. No external release actions.

### 29 December 2026 • recovery after WSL restart

The old interactive30 attempt FAILED on a real I/O stall. See
TEST_REPORT.md. The corrective guest build passed the targeted
replay, expiry and guarded-delay checks. The new timed attempt uses
build/m71/sustained71 and build/m7-sustained71-kvm.log. Check the
exit and run scripts/interactive_report.py against data.jsonl.
Windows Smoke.cs now checks the diagnostics dialog and must be run
against both groups. The launcher image manifest was regenerated.
The earlier M7 logs, recording and academic outputs have copies under
build/m71/orig-*. Keep the M7 ZIP and original evidence. Both full
suites and hours, current report, slides, video and portable archive
are still pending. See ENVIRONMENT.md for tools. Do not release.

Superseding run status: sustained71 exposed a lost safe click while
stale. The new controlled navigation test passed after the UI change.
Use build/m7-interactive-final-kvm.log and build/m71/interactive-final
for the fresh attempt. Do not combine intervals with earlier runs.

The interactive-final KVM attempt reached normal absolute expiration
before the host deadline. It does not count as a complete timed test.
The TCG firmware allocation correction is in scripts/qemu.py. Check
build/m7-balanced-tcg-tcg.log and build/m71/balanced-tcg for a fresh
six-guest run using the unchanged issued policy and --accel tcg in
scripts/interactive_report.py. No Windows test deployment is active.

The complete TCG desktop run is build/m71/tcg30 (exit 0, 1,800.064 s,
all 32 cycles). See docs/evidence/m71/interactive-tcg.jsonl and the
independent reader. The KVM default-policy run ended at normal expiry.
The Windows driver must explicitly click Complete after Standard and
check the real diagnostics dialog in each run. The remaining gates are
the Windows checks, graphical regressions and recording, both full
22-stage drivers, both fresh hours, final academic outputs and ZIP.

Windows acceptance on 6e18a44 passed ShellExecute with WSL running.
Both local diagnostics, restart, stop, reattach, duplicate, missing
project and dependency checks passed. The exact PE is pinned in ignored
build/windows/tested.sha256. Preserve that file and the PE. The KVM
sequential route, independent WS-06 restart and KVM/TCG WSLg mapping
checks passed. The current video in build/recording decoded 501 frames.
The 22-stage drivers launched on 29 December around 10:37 PKT, one in
the main tree and one via build/m7-resume/tcg-run.py. Inspect
build/m7-final71-{kvm,tcg}.log before running anything that rebuilds
images. After both pass, collect M7.1 results with scripts/m7_results.py,
then run fresh KVM and TCG hours with scripts/reliability.py. The old
M7 results are historical only. Complete academic outputs and portable
verification before handover. No global WSL changes, merge or publication.

The first regression attempts exposed a control test client missing
its own heartbeat during an intentional controller timeout. See
TEST_REPORT.md. The corrected user/check.c matches the one copied
into the new TCG test tree by build/m71/tcg-recheck.py. Both targeted
control tests passed. Follow build/m7-control-recheck-{kvm,tcg}.log,
then check both progress.txt files and all four unchanged hashes.
The updated initrd is c042c6c1acc42a0a356681ec0fef8e2f9013ffb8db75777da1ed78169c9fd039.
Complete fresh hours after regression, recheck Windows on those images,
update evidence and academic outputs and run portable.py.

Both 22-stage runs at 206ddd9 passed on 29 December. The corresponding
public stage, orbit and scheduler data are in docs/evidence/m71.
Re-run the actual PE with the final two images. Start the fresh one-hour
tests using ACCEL=kvm and ACCEL=tcg with the isolated X environment.
Keep the 28 December results for historical comparison only. See
build/m7-hour71-*.log and build/evidence/{kvm,tcg} for new attempts.

The PE group test passed again on the final rebuilt images. The fresh
hour runs started 29 December at 12:17 PKT. Only consider
build/evidence/kvm/soak-1798528656551094961.jsonl and
build/evidence/tcg/soak-1798528659648640129.jsonl for this attempt.
Require exit 0 for each, full activity, duration and replay. Check
scripts/soak_report.py and retain successful copies under docs/evidence/m71.

Both 29 December continuous hours passed and the independent summarizer
accepted both traces. See RELIABILITY.md. An extra KVM interactive
stress test uses the unmodified issued policy with one cycle per 15 s.
Check build/m7-kvm-busy-kvm.log and build/m71/kvm-busy/data.jsonl.
Keep the earlier normal-expiry KVM result and successful TCG half hour
separate. Remaining work is final academic generation, artifact and
archive verification and local handover.

The additional busy KVM desktop test completed 118 cycles before
normal expiry. It is excluded from successful duration evidence.
A separate test on entirely fresh identities with a one-hour absolute
limit and the ordinary five-minute idle limit uses build/m71/kvm-lab.
Read build/m7-kvm-lab-kvm.log and run the numeric reader with --lab
only for that fixture. Neither original profile was modified. The two
required uninterrupted one-hour tests already passed at b226978.

The lab-retest run passed with zero exit at 1,800.049 seconds and its
evidence is explicitly labeled under docs/evidence/m71. The 24-slide
deck and updated DOCX passed structural and text-fit checks. Run
scripts/portable.py --boot from a clean checkout. Check the sidecar
and original M7 checksum and retain the final package separately.
