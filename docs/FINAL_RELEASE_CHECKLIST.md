# Graphite release checklist

**Stage 3 complete · 31 December 2026** — [Local viva preparation, verification and checksums](FINAL_STAGE_3_REPORT.md)

**Stage 2 complete · 30 December 2026** — [Quick start](QUICK_START.md) · [Complete user manual](USER_MANUAL.md) · [Delivery and checksums](FINAL_STAGE_2_REPORT.md)

**Stage 1 complete · 30 December 2026** — All 299 acceptance checks passed for the private candidate at `26bc536`. This closes local preparation only. [Test record](FINAL_STAGE_1_REPORT.md) · [Documentation inventory](FINAL_DOCUMENTATION_INVENTORY.md)

## Completed for preparation

- [x] Confirmed the branch, tested source, original checkout, private remote, prerelease, seven asset digests and retained verification archive.
- [x] Verified exact payload, notices and source. Independently extracted and booted both groups with new credentials, authorities, identities and volumes. Compared clean builds with the retained binaries.
- [x] Exercised the shipped EXE via Windows ShellExecute with WSL running. Checked both sizes, all rendering modes, diagnostics, duplicate refusal, restart, reattachment, error handling and shutdown.
- [x] Tested the Ubuntu launchers and the commands and arguments used by VS Code. Kept the original data, credentials, certificates, Git history, prior releases and academic files separate.
- [x] Exercised all five roles together, scoped synchronization, delay recovery, expiry, revocation, station replacement, pointer and 3D controls. Revalidated historical endurance traces without changing guest policy.
- [x] Prepared source, command, permissions, evidence and scheduler references for subsequent documentation work.

## Windows acceptance

- [x] **05.80** On 30 December 2026 the owner confirmed a physical Explorer double-click in the prepared folder, the disposable path, Stopped status and Diagnostics. Ubuntu was already running.
- [x] **05.81** On 30 December 2026 the owner performed the cold launch. PowerShell showed Ubuntu-24.04 Stopped, then Running. The disposable Complete launch at 17:50:25 used Balanced and KVM. The controller showed IDs 1–6, with Core and five secure sign-in screens visible in QEMU. Both disposable groups subsequently reported Stopped with no guest PIDs.

The [Windows evidence](FINAL_STAGE_1_REPORT.md#windows-acceptance) supplements the 297 archived passes. Keep the original matrix unchanged. The procedure below is for reproduction only. Use the Windows distribution listing to establish the cold condition. The controller's Stopped label describes only the MallOS group.

### Manual procedure for the prepared machine

1. Read these instructions from Windows. Save all work in Ubuntu, VS Code and Codex. Confirm the Stage 1 checkpoint and clean tree first. Check that every test group is stopped. Exit the launcher, WSL terminals, VS Code Remote windows and Codex after handover. Leave unrelated workloads alone. If anything still needs Ubuntu, defer the cold test.
2. Let WSL stop naturally. If necessary, after saving all work use a normal Windows restart. Before opening Ubuntu, Codex, a Linux share or any WSL-connected program, open **Windows PowerShell** from a Windows-local folder. Use the new test folder only. The older Downloads folder and default project ini may target issued profiles.
3. Run the following. The final command only lists distributions. Keep a local note of the time and state. If Ubuntu-24.04 shows Running, the cold condition has not been met. Do not force it down.

```powershell
$dir = Join-Path $env:USERPROFILE 'Downloads\MallOS-Stage1-26bc536'
Set-Location -LiteralPath $dir
(Get-FileHash -Algorithm SHA256 .\MallOS.exe).Hash
Get-Content .\MallOS.ini
Get-Date -Format o
wsl.exe -l -v
```

4. Require SHA-256 `98979607273D19EC4925F910716BC4CF3F0E21AEE98A55E2F8F34F02537078EB` and exactly these two settings. Stop on any mismatch or Windows security warning that prevents opening. Do not bypass security controls.

```ini
Distro=Ubuntu-24.04
Project=~/Projects/MallOS-M72/build/s1/manual
```

5. With **Ubuntu-24.04 Stopped**, open the Windows Downloads folder **MallOS-Stage1-26bc536** in Explorer and physically double-click **MallOS.exe**. Do not open a WSL folder first. Wait for the path ending in `/build/s1/manual` and the controller's Stopped state. In PowerShell repeat `wsl.exe -l -v`. Expect Ubuntu-24.04 Running. Select **Complete**, **Balanced** and **Diagnostics**. Check the image verification and accelerator. Click **Launch MallOS**. Require Running, IDs 1–6, a Core console and five secure station sign-in screens. No credentials are needed.
6. The cold-start observation is complete once the six guests reach the expected screens. For a short check, use **Stop group**, confirm Stopped, close the launcher and go to step 8. For optional desktop verification, check **Project folder**, **Documentation** and **Logs** open the intended disposable project, docs and build/launcher directories. Close these Explorer windows. Check Launch is disabled. Close the controller, reopen the same EXE and confirm the group persists. Close only WS-06. Confirm Core and WS-02 through WS-05 remain. Select WS-06 and **Restart**, wait for sign-in, then **Stop group** and wait for Stopped.
7. Select **Standard**, **Quality** and **Launch MallOS**. Require IDs 1–4, Core and three sign-in screens. Close Core deliberately. Verify all four windows disappear and the controller returns to Stopped. Select Complete and confirm Stopped there too. Close the controller. The first launch is the cold observation. The second size is a warm check.
8. Record the physical gesture, date/time, distribution before and after, path, Diagnostics, VM IDs, final state and any exact error. If you did the optional checks, include the folder results and what happened when closing the workstation and Core. Keep evidence local. Never capture a handout, password or private key. On failure use Refresh and check Logs. If a deployment remains, reopen the same controller and use Stop group for its size. Do not keep launching or delete locks.

### Verify shutdown after a repeat test

Open Ubuntu-24.04 normally or run `wsl.exe -d Ubuntu-24.04` from Windows PowerShell. In Ubuntu use the following to confirm the repository and inspect only the disposable installation.

```sh
cd ~/Projects/MallOS-M72
git status --short --branch
git log -1 --format='%H %s'
cat docs/FINAL_RELEASE_CHECKLIST.md
(
  cd build/s1/manual || exit 1
  python3 scripts/launcher.py status 3
  python3 scripts/launcher.py status 5
)
```

If necessary run `make stop` or `make stop-five` **inside build/s1/manual only**, and confirm both states again. Preserve any repeat observations separately from the completed check. If the test files are missing, recreate a separate disposable extraction from the verified RC before trying again. Do not substitute the main installation.

## Known limitations

- Unsigned Windows application, trusted host, WSLg and preconfigured Linux installation required. VS Code process commands were exercised outside the editor UI. Explorer folder windows remain a separate visual observation.
- Finite storage, bounded I/O deadlines, no external audit rollback anchor, one vCPU per guest, ASCII interface and software-rendered schematic model. Timings vary by host.
- Fictional isolated endpoints only. No physical actuation, life-safety control, surveillance recording, audible PA or tenant billing. See [operating limits](KNOWN_ISSUES.md).

## Stage 2 documentation

- [x] Delivered the editable 64-page Word manual, matching searchable A4 PDF and two-page quick start to `%USERPROFILE%\Downloads\MallOS-v1.0.0-Final\Documentation`. Verified the three Windows hashes against `build/s2/out/`. Keep the local copies and `build/s2/SHA256SUMS` for later packaging.
- [x] Checked all 18 chapters, 29 genuine screenshots, three diagrams, 100 phony targets, 26 simulator controls, 11 editor tasks and three debug configurations. See the [Stage 2 report](FINAL_STAGE_2_REPORT.md) for the five SHA-256 digests, fixture scope, print QA, timeout recovery and limitations.
- [x] Retested fresh extraction and issuance, source builds, disposable TCG and KVM groups, Windows controller, individual restart, synchronization, shutdown, backup and restoration. Preserved the Stage 1 evidence and existing deployments.

## Stage 3 personal study materials

- [x] Delivered five private files to `%USERPROFILE%\Downloads\MallOS-v1.0.0-Final\Viva-Preparation`. Verified Windows and Linux hashes, the 148-page editable guide and PDF, 15-page revision set, 48-page speaking notes and Markdown source roadmap.
- [x] Checked 14 chapters, all 13 OS concepts, 28 scenarios, 200 questions, 71 source locations, 32 explained extracts, three scheduling examples and all 24 actual slides. Rebuilt the guest images and checked boot, scheduling, security, persistence and rendering in the disposable lab. See the [Stage 3 report](FINAL_STAGE_3_REPORT.md) for scope and limits.
- [x] Added the [short editions](FINAL_STAGE_3_REPORT.md#short-editions) in editable Word and searchable PDF. The five-minute demo is two pages, the quick guide is three and the 25-question viva set is three. Rehearsed the camera case on six disposable KVM guests and verified all 11 Windows files. Keep the extra manifest in `build/s3/short/SHA256SUMS`.
- [x] Preserve the local files and verification evidence under `build/s3/`. Exclude the personalized study materials from Git and all distribution packages. Keep the earlier deliveries, audit and disposable Windows installation intact.

## Stage 4 · Graphite v1.0.0

- [x] Verify owner, initial refs, historic deliveries and private backup.
- [x] Obtain MIT approval for original work. Preserve dependency terms.
- [x] Archive the private prerelease assets and remove the academic downloads, kit and obsolete checksum lists. Preserve sanitized history.
- [x] Prepare Graphite guides, release notes, credits, gallery and installation instructions.
- [x] Check the rendered manuals against their editable sources.

### Checks tied to the immutable revision

Record these results in the handover receipt after packaging so that
the digest of the ZIP never has to appear inside that same ZIP.

1. Compare extracted source against Git and verify every payload hash.
2. Rebuild, reproduce both images, provision separately, boot both sizes, check GUI, security, restart and shutdown.
3. Review all refs, generated media, archives and Actions logs. Check the integrated main revision and tag and require passing CI.
4. Verify attached digests and private handover. Change visibility last.
5. Check the public repository, tag, Actions, documentation and stable downloads independently. See the [release report](FINAL_RELEASE_REPORT.md).
