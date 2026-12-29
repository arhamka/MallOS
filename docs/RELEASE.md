# MallOS M7.2 private release candidate

This is an isolated QEMU teaching deployment. Run it from a Linux
filesystem with private Unix permissions. Never connect a device LAN,
a real camera or an actuator. The simulator provides every endpoint.
The two raw UEFI disk images meet proposal section 20.1.

## Windows package

See [the launcher and installation guide](WINDOWS.md) for the existing
WSL installation, fresh setup and Windows acceptance steps. The verified
images, simulator sources, editable academic files, video and native
Windows controller are bundled by `python3 scripts/portable.py` after
the executable has passed the Windows checks. The output directory and
ZIP include M7.2-RC and the short Git revision. Earlier M7 and M7.1
archives stay separate. The SHA-256 sidecar checks the ZIP. SHA256SUMS
covers its payload. PE compiler timestamps, Office documents, footage
and measurements are run-dependent. Reproducibility covers the guest
kernel, initrd and both boot images.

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
Use `python3 scripts/release.py --submission` after generating the
academic files and footage to write build/submission. The handwritten
guides also reside in the source archive under docs, with relative
links to the rest of the project. The binary build is deterministic
for the documented toolchain. The video and live measurements depend
on the run. The manifest checks consistency with local files. It is
unsigned. The private GitHub prerelease carries the reviewed assets. See
[the publication record](PUBLICATION.md) inside the source archive.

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

## Checking the Windows ZIP on the build host

Use `python3 scripts/portable.py --boot` for a new local package or
`python3 scripts/portable.py --check build/MallOS-M7.2-RC-REV.zip --boot`
to verify an existing ZIP for the checked-out revision. Replace REV with
the seven-character revision printed at packaging. The optional boot
test needs WSLg and the Windows guide's Linux prerequisites. It creates
a temporary Linux installation, copies only the two prebuilt images into
its build directory, generates fresh test identities and starts and stops
both groups through the deployment controller. No credentials enter
the ZIP. The verifier also compares the extracted source with Git,
checks the exact payload and rebuilds the images in a second clean tree.
The ZIP sidecar is a consistency check. Keep a trusted copy of the
expected digest on the local handover record.

## Private review assets

Use the complete M7.2-RC ZIP with its matching SHA-256 sidecar.
The separate report, slides and post-login MP4 are identical to
the copies inside the ZIP. The manifest covers all payload files,
including the third-party notices. A fresh checkout or the automatic
GitHub source download alone requires a build and private provisioning.
For the supplied installation, keep the ini pointing to MallOS-M72.
Do not provision it again. Prior installations and the M7 and M7.1
archives remain separate.
