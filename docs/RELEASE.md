# MallOS v1.0.0 — Graphite

**Initial public release · Project led by Muhammad Arham Kashif**

[Release and checksums](https://github.com/arhamka/MallOS/releases/tag/v1.0.0) · [Quick start](QUICK_START.md) · [Windows](WINDOWS.md) · [Full manual](USER_MANUAL.md) · [Demo](DEMO.md)

## Verify the distribution

Download `MallOS-v1.0.0-Graphite.zip` and the separate `SHA256SUMS`.
In Ubuntu, from the download directory, run the following. Require one
matching ZIP and an OK result. The outer list also covers standalone
downloads. The inner list covers the extracted files. Neither list
authenticates its own origin. Obtain both from the owner's release.

```sh
grep '  MallOS-v1[.]0[.]0-Graphite[.]zip$' SHA256SUMS | sha256sum -c -
```

Extract the ZIP in a new directory. Use [Quick Start](QUICK_START.md)
for a new installation. The unsigned Windows controller needs WSL 2,
Ubuntu 24.04, WSLg, QEMU, OVMF and a provisioned Linux installation.
No accounts, station identities or data disks ship with the kit.
The controller and workstation retain M7.2 build labels. The package
version is v1.0.0. Compare REVISION with the commit behind the
annotated tag using `git rev-parse 'v1.0.0^{commit}'` in a clone.
The [manual](USER_MANUAL.md#17-backup-recovery-and-maintenance) lists
both expected boot image hashes. The kit includes the complete tracked
source, historical technical records, license and applicable notices.
Personal editions and private academic submissions stay outside it.

## Check and build

In the package directory, read REVISION and run the following. Extract
into an empty location. The source tree contains the launcher and its
supporting tools. Credentials and writable media are issued separately.

```sh
sha256sum -c SHA256SUMS
tar xzf MallOS-source.tar.gz
cd MallOS
make -j8 images
cmp build/server.img ../server.img
cmp build/workstation.img ../workstation.img
```

Use the Ubuntu 24.04 toolchain and QEMU dependencies in ENVIRONMENT.md.
The build verifies the bundled sources. Firmware comes from OVMF.
A normal checkout starts at the make command. Run `make reproducible`
for two further clean builds. Keep llvm-objcopy available for the
initial archive. The local release command from a clean
Git checkout is `python3 scripts/release.py`. It packages approved
tracked paths from HEAD, extracts the archive, performs an independent
build and compares the ELF, initrd and both images. Inspect build/release.
The developer package is a source and image check. Keep legacy academic
packaging and presentation tools for private use only. For the official
distribution use the [tagged assets](https://github.com/arhamka/MallOS/releases/tag/v1.0.0).
See [redistribution terms](PUBLICATION.md).

## Issue or reuse

For a new, empty working tree only, create the desired profile once.
Use `umask 077` first. The issuer generates a CA, separate workstation
credentials and the local account handout. Keep the entire profile
private. Never share the password handout, signing material, .node
bundles, writable volumes or .demo-accounts. For an existing deployment
use the original handout. Do not regenerate it to fix a login error.

| Operation | One Core and three workstations | One Core and five workstations |
|---|---|---|
| First issuance | `make provision` | `make provision-five` |
| Launch simulator and guests | `make mall` | `make mall-five` |
| Headless | `make mall-headless` | `make mall-headless-five` |
| Station network only | `make network` | `make network-five` |
| Reopen one closed guest | `make restart-workstation WS=2` | `make restart-workstation-five WS=6` |
| Stop group | `make stop` | `make stop-five` |
| Directory | private | private-five |

Set `export ACCEL=kvm` if /dev/kvm is accessible, otherwise use
`export ACCEL=tcg`. Leave the launcher terminal open. Set INTERVAL=1
for the normal simulator cadence. Control an active four-VM group from
another terminal with `make camera-loss` and `make camera-restore`.
Append `MALL_DIR=private-five` to simulator commands for the larger
group. Use FIVE_DIR to relocate the larger launcher, stop and restart
targets. See docs/DEMO.md and docs/NETWORK.md for the complete run.

## Upgrade and recovery

Stop the entire profile, wait for launcher exit and follow the offline
backup procedure in docs/DATABASE.md. Take a locked, sparse copy of
the whole directory and compare contents before testing the copy.
Keep the original offline. The first extended launch appends the
schema 2 catalog and seed records if required. Reopen and check the
identities, existing audit prefix and 76 live devices. A station display
preference is local to that station. The M7 still file belongs to Core.
Never downgrade a migrated disk or combine keys from different groups.

| Symptom | Action |
|---|---|
| No GTK display | Check DISPLAY or WSLg, the QEMU GUI package and focus. Use the headless target for serial diagnosis. |
| Pointer mismatch | Exit fullscreen, restore scaling, then try POINTER=ps2 on the next launch. |
| Profile locked | Stop the matching launcher. Do not delete lock or control files to force a second writer. |
| Stale device | Restore the matching endpoint or restart the generators. Wait for fresh state and check the command outcome before retrying. |
| Missing member | Close only the affected window and reopen the same station number. A revoked station needs administrator action. |
| Login or TLS rejection | Check UTC, enrollment, certificate lifetime, selected handout and lockout. Preserve all original identity material. |
| Journal or audit rejection | Stop and preserve the failing copy and serial logs. Recover using a separate complete, known-good backup and matching build. Never edit records to force a pass. |
| Low frame rate | Use Performance and Reduced motion in Settings or return to the 2D plan. Close unrelated VMs before timing. |

## Acceptance

For each accelerator, use a private test X server as documented in
ENVIRONMENT.md. Run `bash scripts/verify_m7.sh`, inspect the progress
and per-stage logs under build/m7-final-$ACCEL and then run
`python3 scripts/reliability.py`. A rehearsal is a separate diagnostic.
Wait for the final audit replay and PASS line. Avoid concurrent builds
in that tree. The stress target temporarily changes the kernel.
