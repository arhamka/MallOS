# Graphite study materials · Stage 3

**Complete locally · 31 December 2026.** Work started from `022fd3851e0dd3b122c3a4fb3e7869bc87a2ee8e` on `feature/final-release`. This revision fixes the source line numbers used throughout the guide. The private prerelease remains v0.7.2-rc.1 at `26bc536`. Graphite v1.0.0 remains a target.

## Local delivery

The project lead's Windows folder is `%USERPROFILE%\Downloads\MallOS-v1.0.0-Final\Viva-Preparation`. It contains exactly the five files below. Personal editions, source extracts, rehearsal scripts and local evidence stay outside Git and release payloads. Preserve the ignored directory `build/s3/` for the source tour and the matching local copies in `build/s3/out/`. The following are SHA-256 digests.

| File | A4 pages | Bytes | SHA-256 |
|---|---:|---:|---|
| `MallOS_Complete_Understanding_and_Viva_Guide.docx` | 148 | 1,959,969 | `7f36de82bcbc2ca92ea569c5acc441b6568d6d4ec99cc7cd4830933f707482f2` |
| `MallOS_Complete_Understanding_and_Viva_Guide.pdf` | 148 | 2,350,190 | `a36aa414098fcb1a1708bc2944533124559ea4259a453cd7179502c25a1ed2a2` |
| `MallOS_Last_Minute_Viva_Revision.pdf` | 15 | 277,243 | `4d20121e9d048c1dd2815d4c9f19497ef8a35279008424d648a20ae51c94d91b` |
| `MallOS_Presentation_Speaking_Notes.pdf` | 48 | 421,031 | `b4804de725eecc026d9c72e6b0dd9747ff3e6b9f8ccb43a2f52454462d2fea50` |
| `MallOS_Source_Code_Roadmap.md` | — | 31,698 | `0a7111d618a5f3f6012f8ed0b82953dd539afb3cced1ac9ba0a2e673d86f760f` |

The Markdown roadmap is a continuous text file. The document edition date is 30 December, when Word produced the files. Windows delivery and the final checks finished on 31 December. Linux byte comparison and independent Windows PowerShell hashes agreed. From the repository root, run `sha256sum -c build/s3/SHA256SUMS` to recheck the retained copies.

## Coverage

- The main guide has 14 chapters, A through N. They cover foundations, tools, boot, all 13 OS concepts, scheduler arithmetic and measurements, architecture, the code tour, 28 end-to-end examples, security and reliability, native graphics, viva practice, presentation, live demonstration and timed study plans.
- The guide includes 15 text diagrams and flowcharts, of which 13 are the architecture set, plus three Gantt charts and 20 distinct original M7.2 screenshots. The 62 native Word tables include the charts. Both the guide and roadmap explain 71 project-owned source files. Their 32 shared extracts cover 146 annotated source lines. Counts are unique across the two editions.
- The 200 distinct primary questions have 40 beginner, 40 architecture, 40 kernel, 30 scheduling and memory, 20 security and network, 20 demonstration and 10 challenging entries. The revision set selects 50 of those questions and adds 15 difficult follow-ups. The guide also includes three-day, one-day and two-hour study plans and a self-check.
- Presentation order and titles were read from the 24 slides in the retained PPTX, including its relationship order. The academic, review and RC copies have the same SHA-256, `d0c1dbe32f352cfaa6de41037fe42b8cfc53f22b4fb5fb797a9c08cf84d93c9d`. Every slide has an explanation, technical cue, speaking text, examiner prompt, transition and time budget. The complete 5, 10 and 15 minute scripts contain 548, 1,106 and 1,693 spoken words. The optional 30-second opening, one-minute introduction, closing and live demonstration are separate. Durations are rehearsal estimates.

## Source checks and corrections

The source tour follows the boot role through to the native service, the interrupt return frame through the scheduler, the user address checks, channel and lock waits, the VFS journal and Core replay, a scoped event, a field command and the renderer's winning depth and object ID. Each indexed file and function location was checked against Git at the pinned revision. The Markdown excerpts match the original lines. The guide adds line numbers and removes common indentation. The camera IDs were checked against the simulator catalog. Camera 14 on Ground uses ID 41. Camera 01 in B1 Parking uses ID 10.

Three reference passages were clarified from the implementation.

- [System calls](SYSCALLS.md) gives the precedence of the server, video and ordinary GROW ceilings from `kernel/syscall.c`.
- [Database](DATABASE.md) distinguishes one 256-byte record from a bounded multi-record append and the special observation and outcome pair in `user/db.c`.
- [Scheduler](SCHEDULER.md) now identifies the disposable data disk attached by `scripts/scheduler_lab.py`. The measured workload models waiting with sleeps.

No guest, simulator, controller, test or build source changed.

## Stage 3 verification

The following tests used an independent archive of the starting revision in `build/s3/lab/`. Timed virtual machine tests used disposable media. The default sandbox could not create a KVM guest. The KVM runs passed with approved device access. The serial snapshot for the classroom commands is preserved separately at `build/s3/boot-tcg.log`.

| Check | Result |
|---|---|
| `make -sj4 images` | Vendor checks and build passed. The kernel, initrd and both images matched all four [Stage 1 hashes](FINAL_STAGE_1_REPORT.md). |
| `make -s test ACCEL=tcg` | Server, workstation, expected invalid-role panic and probe passed serial and framebuffer checks. Input, editing, masking, click and form validation passed. The server recorded the expected user faults, a 64-tick boost wait, 1,024 IPC deliveries and locked count 1,024 against unlocked count 1,023. |
| `make -s scheduler-lab` with `ACCEL=kvm` and `ACCEL=tcg` | Nine boots, 27 batches and 162 jobs per accelerator. Service plus idle equaled elapsed ticks. Both trial files matched both M7.2 archives byte for byte, SHA-256 `4246a63aafa968ab0da5410fec4ab12b8457fc8433f9ce36841481fe65de53b5`. Mixed mean response was 375.7 ms FCFS, 17.7 ms RR and 10.3 ms MLFQ. Three teaching timelines and their arithmetic were checked separately. |
| `make -s security ACCEL=kvm` | Crypto and protocol integration, trust and rejection cases, account checks, lockout, 120 role/module checks, tenant isolation, revocation, expiry, old token refusal, audit redaction and fail-closed volume exhaustion passed. |
| `make -s persistence ACCEL=kvm` | Reboot persistence, interrupted writes, replay, migration, exhaustion, unaligned writes and corruption refusal passed. |
| `make -s raster-test` | Host geometry fixture passed projection, clipping, depth, culling, bounds, invalid inputs and 721 camera positions. |
| Command and evidence checks | Executed read-only source and log commands. Checked 26 Make forms by dry run, parsed the six demonstration actions and IDs, checked the prepared Windows EXE digest and INI and confirmed both disposable deployment sizes were stopped with empty PID maps. Dry runs check command construction. Desktop actions rely on prior acceptance. |
| Print and navigation | Microsoft Word opened and paginated the editable DOCX and exported the PDFs locally. All 211 PDF pages were rasterized. Page previews and selected full-size pages were inspected. Checked page text, A4 size, numbers, margins, image bounds, fonts, tables, code line integrity and all 20 contents links. Resized a controller screenshot to keep a demo table together and refitted three long code lines before repeating the checks. The Word archive passed CRC and XML parsing, had no edit lock or external relationships and matched all 20 screenshot originals. |

Local evidence under `build/s3/` includes `lab.log` (including the initial KVM failure), `kvm.log`, `tcg.log`, `proof.log`, `soak-read.log`, `verify.log`, `qa-final.log` and `windows-hashes.txt`. Earlier [Stage 1](FINAL_STAGE_1_REPORT.md) cold evidence and the [Stage 2](FINAL_STAGE_2_REPORT.md) manifest were rechecked. The demonstrations deliberately use the prepared disposable installation. Never substitute issued media.

## Evidence limits and next boundary

The 299/299 acceptance outcome, Windows gestures, complete regression runs, five-user interruption and station replacement, and endurance exercises are historical. Reading the [M7.2 traces](RELIABILITY.md) again reproduced the reported 3,614.848 and 3,614.979 seconds. The later independent audit hours have separate figures. Stage 3 did not repeat a full regression, hour, Windows guest launch or classroom performance. The measured timings depend on the test conditions. Actual Word pagination can change with the renderer or fonts. The [storage deadline risk](KNOWN_ISSUES.md) remains. All field endpoints are fictional.

A read-only GitHub query returned PRIVATE. The checkpoint is local. Find it with `git log -1 --format=%H -- docs/FINAL_STAGE_3_REPORT.md`. No push, merge, tag, upload, release or visibility change took place. Stage 3 is ready for handover. Wait for explicit authorization before the separate Stage 4 audit and any publication decisions.
