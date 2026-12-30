# Graphite final preparation · Stage 1

**Stage 1 complete · 30 December 2026** — **299 of 299 checks passed**, zero failed and zero open. The original independent review records 297 passes. The two Windows checks below complete the same 299-row matrix. Its archived results and the private prerelease remain unchanged.

This completes local preparation only. Stage 2 has not started. See the [release checklist](FINAL_RELEASE_CHECKLIST.md) and [documentation inventory](FINAL_DOCUMENTATION_INVENTORY.md).

## Windows acceptance

**05.80 passed · Explorer launch.** With Ubuntu already running, the owner confirmed a physical double-click in the prepared Windows folder, the disposable project path, the controller's Stopped state and Diagnostics.

**05.81 passed · Cold WSL startup.** The owner performed the manual check after the handover at `da6fc72`. The Windows screenshot and the disposable installation agree on the following sequence on 30 December, local time (UTC+05:00).

| Evidence | Observation |
|---|---|
| Windows PowerShell | Two `wsl -l -v` results show Ubuntu-24.04 (WSL 2) first **Stopped**, then **Running**. The kernel boot time from `/proc/stat` places WSL startup around 17:50, before the guest launch. |
| Prepared installation | The controller shows Ubuntu-24.04 and `~/Projects/MallOS-M72/build/s1/manual`. The Windows ini matches. The adjacent EXE and both guest images match the RC byte for byte. |
| Launcher log | The **17:50:25** entry follows the earlier 17:25:27 warm run. It records one server and five workstations using Balanced under KVM, then `Ready with 6 guests`. |
| Windows desktop at 17:51 | Complete, Balanced, Running, KVM and VM IDs 1–6 are visible. The six QEMU previews show one Core console and five station sign-in screens. |
| Guest serial logs | Core logged `Core listening`. WS-02 through WS-06 each logged `MallShell secure`. The final Core sample showed five secure stations online, zero stale and zero signed-in sessions. All six logs were last written at 17:51:32. |
| Follow-up | Launcher status and diagnostics passed for both disposable sizes. Both reported Stopped with empty PID maps and no station sockets. No Windows controller remained. Ubuntu stayed running for review. |

The owner supplied the cold-start observation. The screenshot shows the distribution states and the running group. The guest logs independently establish readiness. The cold run did not require a login. Diagnostics were rechecked after shutdown. Separate Explorer folder windows were optional and remain unverified.

The original audit ZIP still matches the digest below. All 482 payload files, the extracted copies and both sets of 23 regression records were rechecked. The only two rows marked unverified in the archive are 05.80 and 05.81. No new guest build, regression suite or endurance run was needed for this documentation checkpoint.

## Identity and preservation

| Item | Verified value |
|---|---|
| Source and prerelease | `26bc536084f1818892e12bdc14fcf5f799a61b1a`, `v0.7.2-rc.1` |
| Guest / Windows source | `a75998f` / `a3dcb25`, unchanged in Stage 1 |
| Work branch / preserved main | `feature/final-release` / `4af4f8c` |
| Original sibling checkout | `7973773`, clean, both issued directories retained |
| Remote | arhamka/MallOS, authenticated read-only query returned PRIVATE. All seven prerelease asset digests matched. |
| RC archive | `build/MallOS-M7.2-RC-26bc536.zip` |
| SHA-256 | `b0c90f9306dc11f4abd9ebd9e4608a5b80c66edda78bb553988cc9ebe2ff0d5b` |
| Windows EXE | `98979607273d19ec4925f910716bc4cf3f0e21aee98a55e2f8f34f02537078eb` |
| Local review archive | `build/MallOS-Final-Verification.zip` |
| SHA-256 | `859280c6d59d9954ad6d9550ce831b92b7c84b5a3be67755a8c4e767e6215f6c` |

The release source remains the tagged revision. The Stage 1 handover at `da6fc72` added a host test correction, ignore rules and documentation. Its documentation-only successor records final acceptance. Locate it with `git log -1 --format='%H' --grep='^Complete Stage 1'`. The historical package still requires a checkout of its own revision for the verifier. No push, merge, visibility change, upload, release change or tag was made.

## New checks

**Distribution and source.** Before changing the checkout, ran `python3 scripts/portable.py --check build/MallOS-M7.2-RC-26bc536.zip --boot`. Verified the sidecar, CRC, exact 21-file manifest, Git-derived source archive, third-party notices, Office checks, prebuilt images, EXE and ini. The prebuilt KVM groups reached secure readiness with four and six guests, then stopped and released their PIDs. A separate source extraction rebuilt matching images. Confirmed 479 approved tracked files in the source archive. Issuance used fresh random handouts, CA and station identities. The candidate and original profiles were never used as test media.

**Build.** Ran `make -sj8 images` and `make -s reproducible` in the independent extraction. The current output and two additional fresh builds agreed, including the following matches to the audit. The Windows controller also compiled separately with warnings treated as errors. Automated Windows acceptance used the exact packaged executable. PE timestamps can vary on recompilation.

| File | SHA-256 |
|---|---|
| mallos.elf | `8803b2b1516b38477068418226c1a75840ac4e9cf3d0ad5df5fefa1b9acc71dd` |
| initrd.tar | `a964fcc86f5b7850ff30b9ec251f53dc50ccc0080a103b14618b0a070365481f` |
| server.img | `d3b2792a007f685987b6b2b03d673122cccc6cdd6a5bc9b0bb9245adf2e1fb1e` |
| workstation.img | `cac61b0532b8f869f6374c699da7c1459747f6f465ffe792a8c0c6b532bfe0e2` |

**Windows.** On running WSLg, `scripts/windows_test.py` modes missing, dependency and run checked the missing project, missing scenario script, Standard Quality, Complete Performance, live diagnostics, disabled launch, duplicate rejection by the controller, close and reattach, WS-02 replacement, stop, locks, sockets and audit continuity. An additional local Windows driver used a bad path, restored the test ini, selected Refresh in the same process and launched Complete Balanced. Diagnostics and shutdown passed. Checked both prepared profile states in WSL and the Windows copy’s digest with PowerShell. Separate bridge probes rejected absent QEMU, a missing or mismatched manifest, a changed image, absent profile, invalid volume, pending maintenance and restart while stopped. Verified recovery after restoring the test image. No folder-window observation is inferred from these results.

**Ubuntu and editor.** Independently launched and stopped both mall sizes, graphical and headless. Exercised network, network-five, headless, headless-five, standalone-core, standalone-station, run-server and run-workstation. Confirmed readiness and process cleanup. All 26 simulator targets were accepted on a separate Complete group. This last check covers control dispatch. The live exercises below verify selected end-to-end effects.

The editor harness read both JSON files. It executed the build, manifest, diagnostics, all five launch tasks and the matching stops, and ran the three debug programs with their configured environment, directory and arguments. Checked live sizes, accelerator, profiles, old audit prefix and process exit. It exercised the underlying processes outside the VS Code UI. The regression task and its corrective retest are detailed below.

**Five-role stability.** The following short KVM runs used new default-policy identities on disposable RAM-backed WSLg media with Balanced rendering. The 300-second idle and 1800-second absolute policy were unchanged. Some other test workloads ran concurrently. These are functional observations under load.

- `python3 scripts/interactive.py s1-delay --guard --delay` reached readiness in 18.001 s. All five users authenticated, two moving views completed 232 and 226 frames, and a camera event reached all three authorized observers in 0.650 s. During an 8.8 s Core pause five sessions marked data stale, zero went offline and navigation still worked. All five recovered without reauthentication. The stale door action did not replay. The subsequent event went only to the three subscribed roles.
- `python3 scripts/interactive.py s1-trial --trial --sequential` maintained five authenticated roles during a 65.006 s activity interval. Door 11 and light 117 returned confirmed outcomes. Tenant stock changed and stayed private. The sampled camera change reached observers in 0.348 s. No unexpected timeout logout, dropped input or journal error was detected. The WS-06 replacement retained its identity, required a new login and restored five sessions. Core and the other four guests stayed running.
- Separate KVM desktop tests closed Core via the window manager while **all** workstations remained open in each group. Both supervisors exited successfully, reaped their guests, removed sockets and preserved the audit prefix. The standard lifecycle driver also tests surviving sessions, all peers closed, continuing telemetry, link restoration, a second boot and replay.

**Targeted KVM and TCG runs.** Both accelerators passed the following tests on disposable media. The GTK tests used a private display.

| Test | Observation |
|---|---|
| `make sessions` | Both idle and absolute expiry, five fresh TLS reconnects and refusal of old tokens. This short fixture uses 3 s idle and 10 s absolute. |
| `make registry` | Live account change and revocation, rejection of a revoked peer after reboot and successful login after authorized restoration and another reboot. |
| `make pointer-test` | Tip alignment at centre, corners and edges, focus, selection, mask and button boundaries at 1280×720 windowed and 1600×900 fullscreen. PS/2 capture and relative movement also passed. |
| `make lifecycle-test` | Both sizes preserved the surviving session, telemetry and Core when one station closed. Restart, link recovery, Core closure, audit replay and cleanup passed. |
| `python3 scripts/twin_test.py` | Rotation, tilt, pan, wheel zoom, floor separation, projection, picking, scoped filtering and live device changes. The existing graphics fixture uses 600 s idle. |
| `python3 scripts/display_latency.py` | Click to visible title over 12 transitions per accelerator, including QEMU monitor capture. KVM median 63.2 ms (39.7–73.2), TCG median 62.3 ms (40.0–85.3). Both reported zero dropped inputs. |

The title timings measure navigation on a single station. The five-user exercise above and the 3D checks cover different workloads. Host load varied, so the small median difference does not rank the accelerators.

## Corrections and regression

The first KVM `make regression` reached the Core test and timed out waiting for three simultaneous connections. WS-02 completed its short heartbeat sequence and disconnected before WS-04 arrived. The peak was two. All three clients individually passed identity verification, heartbeat and service exit. The prior audit ledger describes the same timing race.

Only the host probe in `scripts/coretest.py` changed. It waits for each disposable guest's network initialization and holds early clients before packet forwarding. It then resumes the clients together. The original 70-second deadline and concurrent=3, identity, denial, heartbeat, disconnect and exit criteria remain. No guest timeouts, session rules or production launcher logic changed.

To stress the correction, a disposable wrapper held WS-04 at boot until WS-02 reported network initialization. Both KVM and TCG reported three concurrent clients, verified the heartbeats and completed the expected exits. The original failure is retained under `build/s1/first-core/`. Corrective runs are in `build/s1/skew-kvm.log` and `build/s1/skew-tcg.log`.

**Corrective retest passed.** The ordinary TCG `make core ACCEL=tcg` run passed. The full editor task `make regression` passed on KVM in the independent source tree with the corrected host probe. It covered boot, storage, recovery, negative cases, networking, security, concurrent Core clients, presence, events, both group sizes, five-role GUI and refusal of an unregistered station. The four build digests still matched after regression. Vendor checks, the reliability oracle (31 rejected mutations) and the fragmented serial record tests passed. These are new base and targeted runs. The complete 23-stage results below come from the audit.

Documentation now uses the current Core and station RAM budgets and distinguishes brief delays from TLS loss. Git exclusions also cover relocated demo input, CA certificates, pending maintenance, Windows binaries, archive sidecars and extracted review artifacts. The [environment](../ENVIRONMENT.md#stage-1-reproduction-versions) records the tested versions without changing system package policy.

**Inventory verification.** Compared the target list to Make's database and dry-ran all 100 phony targets in an independent tree. Checked 11 VS Code tasks and three launch configurations, 65 source paths, 93 source identifiers, 47 evidence references, relative links in the three handover files and 20 Git ignore cases. Recomputed each scheduler table row from both sets of archived trials. A dry run checks command construction only.

## Reused evidence

Rechecked the local review ZIP, all 482 payload digests, extracted bytes and matrix counts. The review reports 211 native captures and eight Office previews. Both archived progress files have 23 passing stages with associated logs. Re-ran the independent readers against the **30 December audit traces** in `build/MallOS-Final-Verification/23_Reliability/`. The earlier [tracked endurance runs](RELIABILITY.md) are separate.

| Historical exercise | Result revalidated in Stage 1 |
|---|---|
| KVM hour | 3614.836 s, 61 cycles, 26 matched commands and outcomes, independent replay |
| TCG hour | 3615.205 s, 61 cycles, 26 matched commands and outcomes, independent replay |
| WSLg KVM stress | 1800.065 s, 32 cycles, 64 commands, 135876 reports, 42855 synthetic frames, 549 ms median event delivery |

The hour fixtures used 1 h idle and 4 h absolute lifetimes. The half-hour lab fixture used 5 min idle and 1 h absolute. Those durations do not demonstrate longer ordinary sessions. With no guest changes, no new hour or half-hour was claimed. The historical overloaded-host flush failure remains an operating limit. Keep the deployment isolated and use healthy host storage.

## Recovery record

Local logs under `build/s1/` include `windows-run.log`, `balanced.log`, `negative_launcher.log`, `full_close.log`, `editor.log` (first attempt), `regression-final.log`, `trial.log`, `delay.log`, `repro.log` and the per-test `kvm-*.log` and `tcg-*.log`. Keep them private.

After regression, all eight profile status reads across the four extracted installations showed Stopped with no guest PIDs. The Windows controller count and the QEMU process count were both zero. Saved the new logs and captures under `build/s1/evidence/` and disposed of the four temporary working and payload copies.

The Windows test folder `Downloads\MallOS-Stage1-26bc536` and disposable installation `build/s1/manual` remain local. The offline instructions describe the earlier handover. The launcher log and six serial logs are preserved separately under `build/s1/evidence/cold-05.81/` because another launch can overwrite live logs. Run `sha256sum -c SHA256SUMS` there. The manifest digest is `0e9f02fc5ba23165200c729364be7e9eb4685fe25b00e3e11fd3c6a417037931`. Keep the desktop capture and raw evidence private. Do not use `make clean` in the candidate checkout.
