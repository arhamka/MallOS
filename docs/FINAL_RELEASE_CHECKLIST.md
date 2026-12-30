# Graphite release checklist

Stage 1 concerns the private candidate at `26bc536`. This is a local handover. Only the cold WSL acceptance check remains open. [Test record](FINAL_STAGE_1_REPORT.md) · [Documentation inventory](FINAL_DOCUMENTATION_INVENTORY.md)

## Completed for preparation

- [x] Confirmed the branch, tested source, original checkout, private remote, prerelease, seven asset digests and retained verification archive.
- [x] Verified exact payload, notices and source. Independently extracted and booted both groups with new credentials, authorities, identities and volumes. Compared clean builds with the retained binaries.
- [x] Exercised the shipped EXE via Windows ShellExecute with WSL running. Checked both sizes, all rendering modes, diagnostics, duplicate refusal, restart, reattachment, error handling and shutdown.
- [x] Tested the Ubuntu launchers and the commands and arguments used by VS Code. Kept the original data, credentials, certificates, Git history, prior releases and academic files separate.
- [x] Exercised all five roles together, scoped synchronization, delay recovery, expiry, revocation, station replacement, pointer and 3D controls. Revalidated historical endurance traces without changing guest policy.
- [x] Prepared source, command, permissions, evidence and scheduler references for subsequent documentation work.

## Windows acceptance

- [x] **05.80** On 30 December 2026 the owner confirmed a physical Explorer double-click in the prepared folder, the disposable path, Stopped status and Diagnostics. Ubuntu was already running.
- [ ] **05.81** The configured Ubuntu distribution was demonstrably Stopped before opening the EXE and the application started the distribution and a working MallOS group.

An automated shell launch, a running distro with no terminals, or a Stopped label *inside MallOS* cannot establish that WSL was stopped. Do not edit the archived matrix. Record new results separately.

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

### Resume after testing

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

If necessary run `make stop` or `make stop-five` **inside build/s1/manual only**, and confirm both states again. Reopen the MallOS-M72 project in Codex on feature/final-release. Supply the observations and ask to resume Stage 1, verify the test-only logs, record 05.81 alongside the owner-confirmed 05.80, and checkpoint. Keep any unobserved item open. If the test files are missing, recreate a separate disposable extraction from the verified RC before trying again. Do not substitute the main installation.

## Known limitations

- Unsigned Windows application, trusted host, WSLg and preconfigured Linux installation required. VS Code process commands were exercised outside the editor UI. Explorer folder windows remain a separate visual observation.
- Finite storage, bounded I/O deadlines, no external audit rollback anchor, one vCPU per guest, ASCII interface and software-rendered schematic model. Timings vary by host.
- Fictional isolated endpoints only. No physical actuation, life-safety control, surveillance recording, audible PA or tenant billing. See [operating limits](KNOWN_ISSUES.md).

## Assigned to later stages

- [ ] Stage 2 — Write the comprehensive user manual when requested. Use the inventory and the latest Windows evidence.
- [ ] Stage 3 — Prepare the personal learning and viva guide when requested. Keep personal material private.
- [ ] Stage 4 — Perform a fresh final audit of candidate history, privacy, artifacts, notices and access, and obtain explicit owner decisions on any merge, official tag, release or public visibility. No such action is authorized here.
