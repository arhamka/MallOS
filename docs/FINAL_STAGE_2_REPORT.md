# Graphite user documentation · Stage 2

**Complete locally · 30 December 2026**. The [manual](USER_MANUAL.md) and [quick start](QUICK_START.md) describe the existing implementation. Work began on `feature/final-release` at `aa1f72a`. The downloadable reference remains the private v0.7.2-rc.1 candidate at `26bc536`. v1.0.0 Graphite is the target. Guest, controller, simulator and test sources were unchanged.

## Delivery record

The Windows destination is `%USERPROFILE%\Downloads\MallOS-v1.0.0-Final\Documentation` on the project lead's computer. Identical copies remain under `build/s2/out/` for later local packaging. Only the three files below were placed in the Windows destination. The project lead's full byline is in the local documents. The tracked manual uses the approved GitHub account. Historical placeholder commit names were not treated as verified contributor identities.

| File | Verification |
|---|---|
| `MallOS_Complete_User_Manual.docx` | Editable Word document, 64 A4 pages in the installed Microsoft 365 Word renderer, 34 native tables, 29 embedded captures and three text diagrams. |
| `MallOS_Complete_User_Manual.pdf` | 64 A4 pages exported from the same DOCX. Searchable text, 18 linked chapter entries and 105 outline entries including subsections. |
| `MallOS_Quick_Start.pdf` | Two A4 pages with a fresh installation, first login, camera recovery and shutdown. |

SHA-256 digests cover the delivered documents and the two repository sources. To recheck the retained copies from the checkout root use `sha256sum -c build/s2/SHA256SUMS`. Windows PowerShell independently returned the three matching hashes after copying. The local records stay outside Git.

| File | SHA-256 |
|---|---|
| MallOS_Complete_User_Manual.docx | `76de762e93473cd132757fb92562bc37e87ed05723178bfaac243042928397bf` |
| MallOS_Complete_User_Manual.pdf | `78c72682e7ac3dd48fec75430ca4d86ec16a59e881f9db246f847d792bb0f8e7` |
| MallOS_Quick_Start.pdf | `a73ea25f1934ee9abc49cf9777aeddc48ed858fc074bfada2d9443f03fc4dabd` |
| docs/USER_MANUAL.md | `8b8b7525fb33a699cad3967f773c75048b046cec241ad9dc9b45148725577513` |
| docs/QUICK_START.md | `6a7199c249548d47fd2b3a68a7a02f4c16a3714d7d1875982c8872212e46bbda` |

## Coverage and page review

| Pages | Chapters | Material |
|---|---|---|
| 1–2 | Front matter | Cover, acknowledgements and linked contents |
| 3–18 | 1–6 | Architecture, host budgets, Windows setup, EXE, Ubuntu and VS Code |
| 19–26 | 7–8 | Five roles, sign-in, navigation, settings, input and Core |
| 27–36 | 9 | Eight operating tutorials, stock movements, reporting, audit and enrollment |
| 37–44 | 10–12 | 2D and 3D, layers, simulator commands, simultaneous users and reconnection |
| 45–50 | 13–14 | Symptom tables and five-, ten- and twenty-minute scripts |
| 51–59 | 15–16 | Command reference, file targets, directory tree and build diagram |
| 60–64 | 17–18 | Backup and restoration, Git, maintenance, twenty everyday commands, FAQ and glossary |

The 29 unique PNGs are existing [M7.2 evidence](M72_REPORT.md), including the cover view, Windows controller, all five dashboards, Core, assembled building, separated floors and single-floor selection. Each source image matched the distributed source and its embedded Word media bytes. All figure captions and cross-references were reviewed. The diagrams explain network separation, recovery and the path from source to boot media.

Word opened both editing sources and exported the PDFs. Page contact sheets and enlarged examples were inspected. Adjustments increased text and screenshot size, widened the Complete simulator column, aligned running headers and removed literal indentation before INI keys. After rerendering, all 1,229 Word paragraph elements in the manual and 26 in the quick-start source matched the corresponding PDF text after whitespace normalization, including table cells. All pages rendered. Page numbers, A4 bounds, image placement and aspect ratios, 18 chapter destinations and relative Markdown links passed checks. The external references are the private repository and Microsoft's WSL, WSLg and VS Code documentation. The repository requires authorized access. No paper print or other Word renderer was tested.

## Workflow checks

Testing used an independent extraction and newly generated development credentials. The only inputs from prior work were the checked candidate, source, documentation and existing evidence. No issued deployment was used. After final status checks, the disposable media and fresh handouts were removed. The local logs below are relative to `build/s2/`.

| Check | Evidence and result |
|---|---|
| Download layout | Matched the ZIP digest in [Stage 1](FINAL_STAGE_1_REPORT.md), checked the private asset names and all 21 inner payload hashes. Confirmed the Windows EXE digest and the kit working directory passed through WSL. |
| Setup and recovery | Executed the literal setup block from each guide in its own empty Linux home within the test area. Both issued both groups and returned Stopped diagnostics. Exercised offline backup, separate restoration, directory comparison and diagnostics for both initialized disposable sizes. See `qa-final.log`. |
| Source build | `make -sj4 images`, byte comparisons against both shipped images and `make -s reproducible` passed. Current and two fresh builds agreed on kernel, initrd and image hashes. See `build.log` and `repro.log`. |
| Boot | `make -s test ACCEL=tcg` passed server, workstation, invalid and probe serial and framebuffer tests, including workstation form input. See `test.log`. |
| Ubuntu | TCG headless and KVM graphical Standard Balanced and Complete Performance reached readiness. Closed and reopened WS-04 or WS-06 with the Make targets, checked the changed PID, fresh secure connection, surviving PIDs, matching stops and cleared control sockets. See `tcg.log`, `gtk.log` and `retry2.log`. |
| Simulation | All 26 controls were accepted on both sizes under each accelerator. Also exercised camera offline/online on ID 10 and peak/normal on 122. This verifies dispatch. It does not establish every visible fault response. |
| Live updates | `make -s m6-sync ACCEL=kvm` passed both sizes. Three eligible stations received the camera event. Negative scope checks, stale cache reset and authenticated replay passed. See `sync.log`. |
| Windows | The checked EXE was opened by `scripts/windows_test.py run` on temporary snapshots via the Windows shell. Standard Quality and Complete Performance, both live Diagnostics, duplicate refusal, reattachment, WS-02 replacement, original audit prefixes and full cleanup passed. See `windows2.log`. |
| Scheduler | `make -s scheduler-lab ACCEL=kvm` passed nine boots, 27 schedules, 162 jobs and service conservation. See `scheduler.log`. |
| Command inventory | Compared Make's database against the manual. All 100 named phony targets and 165 distinct literal Make command forms passed dry runs. Checked shell block syntax, source paths, 11 task labels and invocations and three debug mappings against the repository. See `qa-final.log`. Dry runs establish recipe construction only. |
| Print checks | `print-qa.log` and `layout-final.log` record file review. The local renderer inputs, page previews and checks are retained under build/s2. |

### Failures, corrections and retests

- A Complete KVM launch stopped after Core replayed 280 records and reported `VirtIO block timeout lba=0 type=4`. Another attempt replayed 281 and hit the same flush limit. The stopped profile and diagnostic traces were preserved for investigation. Host I/O pressure was high. The successful repeat with the same media after pressure fell replayed 298 records, reached Core listening and all six guests, completed simulator and replacement checks and stopped. See `stall/`, `stall2/` and `passed/`. This is consistent with the [known operating limit](KNOWN_ISSUES.md). The test does not prove the host cause or remove the limit. No guest timeout or barrier was changed.
- The first Windows driver attempt timed out waiting for Stopped while status remained Checking. A direct WSL bridge probe then returned Stopped with KVM and empty PIDs. The same driver passed on fresh snapshots. The manual now directs users to verify state before retrying.
- The INI template's example path is unsuitable for the guide's new destination. Both guides explicitly set the new root. The manual separates the EXE's close-and-replace behavior from the terminal's closed-only restart, distinguishes MALL_DIR for simulator controls from FIVE_DIR for Complete lifecycle commands and explains that serial logs are copied on guest exit.
- The manual distinguishes stable profile identifiers from camera and door labels, draft lighting presets from confirmed changes, reachability from normal mode, UTC lighting times from local shop minutes, and short link recovery from a new sign-in. No unsupported ticket entry, PA sound, CSV export or hardware control is described.

## Evidence limits and next boundary

The host already had Windows, WSL 2 and Ubuntu. Firmware changes, a clean Windows install, package installation, KVM group changes, distribution conversion and an unauthenticated download were not performed. Installation examples were checked against the installed environment and Microsoft documentation. The physical Explorer double-click and cold startup are the owner's [Stage 1 checks](FINAL_STAGE_1_REPORT.md#windows-acceptance). Folder-window appearance and direct VS Code gestures remain unverified. The timed demonstrations are operating scripts, not timed acceptance recordings. The complete historic regression, endurance runs, password rotation and packaging were not repeated for this documentation-only change.

A read-only GitHub check returned PRIVATE. Only local documentation was checkpointed. No merge, push, tag, upload, release or visibility change was performed. Preserve the Windows output and matching Linux copies. For the checkpoint use `git log -1 --format=%H -- docs/FINAL_STAGE_2_REPORT.md` at handover. Stage 3 may begin only after a separate owner request. No Stage 3 or 4 work was started.
