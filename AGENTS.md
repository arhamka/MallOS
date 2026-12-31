# MallOS — Permanent Autonomous Engineering Protocol

These mandatory instructions apply to all current and future MallOS development milestones, subsystems, features, bug fixes and integration tasks. Preserve existing relevant instructions when updating this file.

M1 is the verified first-boot baseline. Do not begin M2 until the user explicitly authorizes it.

## 1. Autonomous execution

Act as an autonomous senior operating systems engineer.

Do not merely suggest code, commands, implementation plans or solutions. Directly create and modify source files, execute commands, compile code, launch virtual machines, inspect results, debug failures and verify functionality.

Do not unnecessarily ask the user to perform tasks that you can perform using the available tools and permissions.

Read the project specification, existing architecture, source code, development logs and previous test results before making significant changes.

## 2. Mandatory implementation loop

For every subsystem or feature, execute the following loop:

1. Inspect the existing implementation.
2. Identify requirements and dependencies.
3. Define measurable acceptance criteria.
4. Implement the required functionality.
5. Compile and link the affected components.
6. Inspect compiler warnings and errors.
7. Execute relevant automated tests.
8. Inspect actual test results and runtime behaviour.
9. If any requirement fails, identify the root cause.
10. Implement a targeted correction.
11. Rebuild the affected components.
12. Rerun the failed tests.
13. Run regression tests after the correction.
14. Repeat until all acceptance criteria pass.
15. Document the verified results.
16. Create a Git checkpoint.
17. Automatically proceed to the next subsystem.

Never advance to a dependent subsystem while its prerequisite remains broken.

## 3. Mandatory compilation recovery loop

Whenever compilation or linking fails:

- Read the complete compiler and linker output.
- Identify the actual source of the failure.
- Inspect affected files, headers, symbols and dependencies.
- Correct the underlying problem.
- Recompile.
- Repeat until the build succeeds.

Do not suppress meaningful errors or warnings merely to obtain a successful build.

Do not replace required functionality with placeholders to bypass compilation failures.

## 4. Mandatory runtime debugging loop

Whenever MallOS fails to boot, crashes, freezes, panics, produces incorrect output or behaves unexpectedly:

- Capture QEMU serial logs.
- Inspect the last successful execution stage.
- Examine relevant CPU registers, memory mappings, interrupt state and stack information.
- Use GDB, QEMU monitor and other available debugging tools when necessary.
- Form a testable hypothesis.
- Implement a targeted correction.
- Rebuild the bootable image.
- Boot the corrected image.
- Verify the original failure no longer occurs.
- Execute regression tests.

Repeat this process until the issue is resolved or a genuine blocker is identified.

Never consider successful compilation alone to be proof of working functionality.

## 5. Automated testing loop

Every implemented subsystem must include meaningful automated tests.

Tests must verify actual behaviour rather than merely checking whether expected source files or functions exist.

Include appropriate positive tests, negative tests, boundary conditions, invalid inputs, resource exhaustion tests and stress tests.

When a test fails, determine whether the implementation or the test is incorrect.

Fix the underlying issue and rerun the test.

Never weaken, remove, skip or falsify a valid test to make the implementation appear successful.

## 6. Regression protection

Before modifying an existing subsystem, identify its previously verified functionality.

After implementing new functionality, rerun relevant previous tests.

If any regression occurs:

- Stop dependent development.
- Identify the change responsible.
- Correct the regression.
- Verify the new functionality still works.
- Rerun previous tests.

Continue only after both new and existing functionality pass.

Preserve all previously completed milestones.

## 7. QEMU verification loop

All kernel-level and operating system functionality must be verified inside QEMU where applicable.

Use headless QEMU for automated testing.

Use graphical QEMU for framebuffer and graphical interface verification when necessary.

Use KVM when accessible and TCG when KVM is unavailable inside the sandbox.

Apply bounded execution timeouts to all automated virtual machine tests.

Detect and distinguish successful execution, expected termination, kernel panic, unexpected reset, triple fault, timeout and deadlock.

Clean up virtual machines and temporary test resources after testing.

## 8. Dependency recovery loop

Whenever a dependency is missing or incompatible:

- Inspect existing installed tools and project dependencies.
- Determine the compatible version.
- Obtain the dependency from a trusted upstream source.
- Pin the version and verify integrity where possible.
- Update reproducible dependency installation or build scripts.
- Rebuild and retest.

Do not unnecessarily reinstall verified tools.

Request authorization only when required by permissions or when a system-level change is necessary.

## 9. Code quality verification

After implementing a subsystem, inspect the code for:

- Memory leaks.
- Invalid pointer accesses.
- Buffer overflows.
- Integer overflow.
- Undefined behaviour.
- Race conditions.
- Deadlocks.
- Resource leaks.
- Incorrect interrupt handling.
- Invalid privilege transitions.
- Incorrect error handling.
- Security and isolation failures.

Correct identified issues and rerun relevant tests.

Do not sacrifice correctness for superficial completion.

## 10. Milestone completion gate

A milestone is complete only when:

- All required functionality is implemented.
- All required components compile successfully.
- Relevant runtime tests pass.
- Regression tests pass.
- Acceptance criteria are satisfied.
- Documentation reflects the actual implementation.
- No unresolved critical defects remain.
- A reproducible build is available.
- A verified Git checkpoint exists.

Do not declare a milestone complete based on incomplete functionality, simulated test results, hardcoded diagnostic values or unverified assumptions.

## 11. Git checkpoint protocol

Create Git checkpoints after independently verified subsystems.

Use descriptive commit messages.

Never commit credentials, secrets, unnecessary generated artifacts or temporary debugging files.

Preserve the last known-good implementation.

Do not perform destructive Git operations or discard user changes without explicit authorization.

## 12. Persistent project context

Maintain the following project documentation as development progresses:

- AGENTS.md
- README.md
- ENVIRONMENT.md
- docs/PROJECT_SPEC.md
- docs/PROJECT_LOG.md
- docs/ARCHITECTURE.md
- docs/TEST_REPORT.md
- docs/KNOWN_ISSUES.md
- docs/NEXT_STEPS.md

Reuse equivalent existing documents rather than creating unnecessary duplicates.

Record completed subsystems, architectural decisions, test evidence, unresolved issues and the exact next development task.

If a session ends because of usage limits or context limits, the next session must be able to resume using the repository and documentation without repeating completed work.

## 13. Controlled failure recovery

Do not stop at the first failure.

Attempt reasonable alternative solutions when the initial approach fails.

If repeated attempts produce the same failure, change the debugging strategy instead of repeating identical actions.

After three unsuccessful targeted attempts, perform a deeper root-cause analysis.

After five materially different unsuccessful attempts, reassess the architecture, assumptions and available debugging evidence.

Continue when a justified alternative approach exists.

If no safe and technically justified approach remains, preserve the last known-good checkpoint and document the blocker, attempted solutions, evidence and recommended next action.

Do not enter an infinite retry loop.

## 14. Conditions requiring user intervention

Only interrupt the user when:

- Required credentials or authentication are unavailable.
- Required permissions cannot be obtained.
- A destructive or irreversible operation requires authorization.
- A major project requirement is genuinely ambiguous.
- A technical blocker remains after reasonable independent debugging.
- A usage or execution limit prevents further progress.

Do not request confirmation for routine implementation decisions, ordinary builds, tests, debugging or project-local file modifications.

## 15. Continuous development

Automatically proceed between subsystems within the assigned milestone after verification.

Do not stop after every successful file creation, compilation or individual test.

Do not stop after producing an implementation plan.

Continue until the assigned milestone satisfies its complete acceptance criteria or a genuine blocker requires intervention.

Do not automatically begin a new milestone unless the user has authorized continuous development across milestones.

## 16. Engineering integrity

Never fabricate test results, performance measurements or implementation status.

Clearly distinguish implemented, verified, partially implemented, simulated and planned functionality.

Do not silently reduce the project scope or replace required operating system functionality with host-side applications.

MallOS must remain a genuinely bootable x86-64 operating system.

Preserve all security and safety restrictions defined in the project specification.

## 17. MallOS milestone boundary after M3

The user authorized M2 and M3. Preserve M1, the M2 baseline at
955d5b4 and the verified M3 feature branch. Run the regression,
recovery and negative suites documented in docs/TEST_REPORT.md after
changes to boot, storage, isolation or input. Keep disk tests limited
to disposable virtual images. The project-wide one-hour reliability
soak remains required for final project testing. Do not merge to main
or begin M4 without explicit authorization.

## 18. M4 authorization

The user authorized M4 on feature/network-authentication from the M3
tag v0.3.0-m3 (6ae71f7). Preserve all earlier checkpoints. Keep the LAN
isolated, persistent volumes separate and development secrets out of Git.
Run tests only on disposable media. Do not merge to main or start M5
without explicit authorization. The final one-hour soak is still required.

## 19. Verified M4 boundary

The original M4 guest code is checkpointed at 407de79 on feature/network-authentication.
Use docs/TEST_REPORT.md for evidence and docs/NETWORK.md for isolated
execution. Preserve both no-NIC and networked boots. Recheck changes
with make regression on TCG and accessible KVM, plus make reproducible.
Use disposable test media and keep private provisioning material out of
Git. Preserve the project-wide one-hour soak. No merge or M5 work is
authorized by this checkpoint.

## 20. M4 post-verification corrections

The user authorized the launch and pointer corrections on the same
feature branch. Preserve the four-VM default and separate six-VM
profile (33ab0c7) and the integrated GTK pointer with PS/2 fallback
(73556f5). Keep private/ and private-five/ out of Git and use disposable
test volumes. After launcher or input changes, supplement the regression
suite with the graphical tests in ENVIRONMENT.md under TCG and available
KVM. The milestone boundary, final soak and merge restrictions still apply.

## 21. M4 development credentials

The user authorized demonstration password changes on both local
profiles. Keep .demo-accounts, both handouts and all issued secrets
out of Git. Use the authenticated update workflow documented in
docs/NETWORK.md for sealed deployments. Preserve existing disks,
certificate identities, enrollment and append-only history. Verify
account changes on disposable copies with make account-test alongside
the existing regression and graphical checks. No merge or M5 work.

## 22. M5 authorization

The user authorized M5 on feature/mall-operations from c26ff53, the
existing main, feature/network-authentication and v0.4.0-m4 tip.
Preserve the checkpoints, development identities, credentials, disks
and audit prefix. Use disposable copies for all tests. Follow the M5
gates in docs/NEXT_STEPS.md and the proposal in docs/PROJECT_SPEC.md.
Keep the simulated device segment isolated with Core as the only
application intermediary. No real devices or life-safety control.
Do not merge to main or begin M6. Retain the final one-hour soak.

## 23. M5 verified boundary

Keep feature/mall-operations separate from main. The tested guest
revision is ee7984a. Use the M5 verification commands in ENVIRONMENT.md
on TCG and accessible KVM, including the issued-profile load check,
and retain the evidence in docs/TEST_REPORT.md. Keep the M4 launch
modes and the M5 simulator modes. Run tests only on disposable copies.
Never expose device controls on the workstation network. Keep the
one-hour reliability soak and scheduler comparison for final project
testing. Do not merge or start M6 without explicit authorization.

## 24. M6 authorization

The user authorized M6 on feature/complete-mall-operations from
0faaa9e, already shared by main, feature/mall-operations and v0.5.0-m5.
Preserve the issued profiles and use disposable copies for all tests.
Verify the M5 baseline, then verify and checkpoint independent GTK
workstation lifecycle on TCG and available KVM before changing the
mall modules. Keep the device segment isolated. Only fictional devices
are eligible. Exclude every life-safety function. Follow the proposal
permission matrix and require Core-enforced tenant isolation. Preserve
session recovery notes in docs/NEXT_STEPS.md. No merge or M7 work.

## 25. M6 milestone boundary

Preserve feature/complete-mall-operations from 0faaa9e, the independent
launcher at 24c664c, the guest implementation at d991cc2 and the
schema 2 launcher at 0ae1339. Use docs/M6_REPORT.md for the acceptance
matrix and ENVIRONMENT.md for TCG and KVM verification. Test only on
disposable images or snapshot copies of stopped profiles. Back up each
complete deployment before schema migration. Preserve Core authorization,
private per-unit inventory, audit history, independent workstation
restart and the simulator-only network. Real equipment and life-safety
controls remain excluded. Do not merge or start M7 without explicit
authorization. Keep the one-hour soak and formal scheduler comparison
for final project testing.

## 26. M7 authorization

The user authorized M7 on feature/final-release from 972703a
(main, feature/complete-mall-operations and v0.6.0-m6). Preserve
all profiles and prior checkpoints. Use disposable copies, retain
the simulator-only isolation and every Core permission check.
Keep the 2D plan functional alongside native 3D. Follow the M7
acceptance order and recovery record in docs/NEXT_STEPS.md. Run
the uninterrupted one-hour exercise after final code changes and
regression. No merge, release tag or external publication is authorized.

## 27. M7 handover boundary

Preserve the final guest at b4be6f2, both 22-stage verification runs
at beb6c5b and the independent hour-long KVM and TCG evidence at
826c6d0. Use docs/M7_REPORT.md and docs/NEXT_STEPS.md to locate
the local packages, graphical evidence and academic deliverables.
Keep release output, development credentials, identities and writable
media outside version control. Test on disposable media. No merge,
release tag, publication or subsequent milestone is authorized.

## 28. M7.1 authorization

The user authorized the reliability, optimization and Windows launcher
follow-up on feature/final-release from 58dba33. Preserve the M7 ZIP,
profiles and all previous boundaries. Use snapshots for real WSLg
acceptance. No global Windows or WSL configuration changes. Require
full regression and new continuous hours after the final guest changes.
No merge, tag or publication.

## 29. M7.1 local handover

Keep the original M7 release and issued profiles intact. Guest sources
at 206ddd9 passed both 22-stage runs (bdbe612) and both new continuous
hours (b226978). See docs/NEXT_STEPS.md for the desktop policy boundary
and remaining Windows checks. Use docs/WINDOWS.md for the unsigned local
controller and docs/RELEASE.md for independent package verification.
No external publication, merge, tag or further milestone is authorized.

## 30. M7.2 authorization and repository boundary

Work only in the separate privacy-filtered history. Preserve the original
M7.1 checkout, branches, tags, local profiles and hand-ins. The owner
authorized publishing this separate history to private arhamka/MallOS
after audit. Limit publication to main, feature/final-release, the six
mapped milestone tags and a checked prerelease. Do not merge, publish
publicly, create v1.0.0, or push private data. Keep external test
volumes disposable. Use docs/NEXT_STEPS.md for the active verification
record. Historical checkpoint references refer to original local IDs.

## 31. M7.2 review boundary

Use the separate candidate on feature/final-release only. Preserve
the untouched original checkout and its issued groups. Verified
regressions are at da1b607, endurance evidence at 471f150 and the
WSLg comparison at f25fa40. The owner approved the sanitized report,
presentation and post-login recording for the private prerelease.
Retain the audit and visibility boundaries in docs/PUBLICATION.md.
Never include the original private materials. No merge, public access
or official release until owner acceptance.

## 32. Final preparation and manual recovery

Stage 1 stays local on feature/final-release. Preserve the private
v0.7.2-rc.1 at 26bc536 and the sibling original at 7973773. The
owner confirmed Explorer check 05.80. For 05.81 use the disposable
installation and recovery instructions in docs/FINAL_RELEASE_CHECKLIST.md.
Do not stop the active WSL distribution or use issued profiles for
testing. Keep build/s1/manual and the offline Windows instructions
available until the cold test is recorded. Respect the boundaries in
docs/FINAL_STAGE_1_REPORT.md. Wait for the owner's next-stage request.
No merge, tag, publication, upload or history rewrite is authorized.

## 33. Stage 1 completion boundary

Stage 1 closed locally after the handover at da6fc72. Both Windows
checks passed. See docs/FINAL_STAGE_1_REPORT.md for the 299 results
and the private cold-start evidence location. Preserve the original
audit, the disposable installation and the earlier boundaries. The
offline instructions describe the pre-test handover. Wait for
explicit owner authorization before starting Stage 2. Keep
feature/final-release separate from main. No push, merge, tag,
release, upload or publication is authorized.

## 34. Stage 2 user documentation

The owner authorized Stage 2 only from aa1f72a. Preserve the local
Word and PDF deliveries, build/s2/out, build/s2/SHA256SUMS and the
earlier audit and Windows handover. See docs/FINAL_STAGE_2_REPORT.md
for verification and limitations. Keep personal editions, private
evidence and issued data out of Git. Wait for explicit authorization
before Stage 3 or 4. No push, merge, tag, release or publication.

## 35. Stage 4 · Graphite

The owner authorized v1.0.0 from 5d4234e, MIT for original code and
documentation, integration, the annotated tag and publication after
verification. Only sanitized history and reviewed assets may be public.
Preserve the private backups, personal editions, credentials and original
checkout. Use disposable media and keep both LANs isolated. See
docs/FINAL_RELEASE_REPORT.md for the evidence boundary. No M8.
