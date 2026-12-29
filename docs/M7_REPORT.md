# MallOS M7.1 verification and handover

**Target**  •  feature/final-release  •  x86-64 UEFI guests  •  fictional Tideway Arcade

## Current handover

The M7.1 guest build is 206ddd9. The [measurements](M71_PERFORMANCE.md)
explain the interactive timeout and the verified fixes. The [new
regression record](TEST_REPORT.md#m71-full-regression-at-206ddd9)
covers both accelerators. Each ran 22 stages on matching artifacts.
The [new continuous hours](RELIABILITY.md) completed 61 orbits and 26
confirmed commands each. The normal-policy WSLg exercise and the
separate guarded-delay test used stopped copies of issued profiles.
See [Windows acceptance](WINDOWS.md) for the executable, its dependencies,
the real screenshots and the remaining manual checks. The local ZIP
contains the controller, Linux sources, UEFI images, editable report,
presentation, footage and guides. Its REVISION identifies the exact tree.

## Original M7 baseline

The implementation baseline is M6 at 972703a. The M7 guest source is
b4be6f2. Subsequent checkpoints contain evidence, documentation and
host delivery tools. The package's REVISION file identifies its complete
source commit. No merge, release tag or publication is part of this handover.

![Exploded building in the actual guest](evidence/m7/twin/exploded.png)

## Visual transformation

[MallUI](MALLUI.md) uses a navy canvas, teal actions and amber or red
conditions. Six proportional Ubuntu Sans derivative faces contain
95 masks each. Forty original line icons cache supersampled coverage.
The guest blends these assets with rounded panels and chart surfaces.
The same glyph advances determine drawing and text selection. Cubic
clock-based easing drives control feedback, panels and charts. Reduced
motion settles transitions directly. The kernel retains early diagnostics.

| Scene | M6 capture | M7 capture |
|---|---|---|
| Startup | [Login](evidence/m7/before/display-login.png) | [Boot](evidence/m7/boot.png) and [WSLg guest login](evidence/m7/login.png) |
| Work area | [Overview](evidence/m7/before/display-page-0.png) | [Administrator](evidence/m7/m6-dashboard-admin.png), [Manager](evidence/m7/m6-dashboard-manager.png), [Security](evidence/m7/m6-dashboard-security.png), [Facilities](evidence/m7/m6-dashboard-facilities.png), [Tenant](evidence/m7/m6-dashboard-tenant.png) |
| Building | [Original map](evidence/m7/before/display-page-1.png) | [2D plan](evidence/m7/twin/2d.png), [complete model](evidence/m7/twin/building.png), [1080p](evidence/m7/hd-twin.png) |

## Native twin

The [renderer](RENDERER.md) applies a three-axis camera transform to
the 434 solids built from the complete authorized plan. The near plane
clips triangles before perspective division. Orthographic projection
uses a constant scale. The viewport clips raster work, rejects reverse
winding and resolves depth and ID together. Directional face intensities
include a base ambient component. The scene cache invalidates on pose,
selection and relevant material changes. The 726 × 410 buffers occupy
3,575,808 page-rounded bytes. Marker height follows the actual floor.
The server filters the catalog before the shell sees it.

| Interaction | Actual QEMU frame |
|---|---|
| Left drag for yaw and tilt, right or middle drag for pan, wheel for zoom | [Rotated](evidence/m7/twin/rotated.png), [exploded](evidence/m7/twin/exploded.png), [isolated Ground](evidence/m7/twin/ground.png) |
| Click selects the visible fragment and opens contextual details | [Shop](evidence/m7/twin/shop.png), [camera with preview](evidence/m7/twin/camera.png), [active incident](evidence/m7/twin/incident.png) |
| Select an authorized overlay by keyboard or pointer | [Layers](evidence/m7/twin/layers.png), [tenant choice](evidence/m7/twin/tenant-menu.png), [energy heatmap](evidence/m7/twin/peak.png), [lighting](evidence/m7/twin/lighting.png) |

The full-detail single-station orbit measured 30.82 FPS on KVM and
19.32 FPS on TCG. Two TCG stations reached 21.67 and 21.85 FPS with
Performance enabled. The [timing table](TEST_REPORT.md#final-renderer-gui-resource-and-build-results)
gives host intervals, raster times, latency and limitations. TCG falls
short of 30 FPS. Use Performance or the 2D plan on constrained hosts.

## Operational evidence

The original [MVD and FR matrix](M6_REPORT.md#acceptance-matrix)
still applies with the [M7 additions](PROJECT_SPEC.md). FR-07 adds
a confirmed synthetic still stored on Core. FR-23 adds actual MLFQ
queue and resource counters. The following images are unchanged
framebuffer dumps, including the test cursor and simulation state.

| Workflow | Captures |
|---|---|
| Security | [CCTV](evidence/m7/operations/m5-grid.png), [doors](evidence/m7/operations/m5-locked.png), [case](evidence/m7/operations/m5-incident.png) |
| Facilities | [Energy](evidence/m7/operations/m6-energy.png), [history](evidence/m7/operations/m6-history.png), [brightness](evidence/m7/operations/m6-brightness.png), [UTC schedule](evidence/m7/operations/m6-schedule.png) |
| PA | [Preview](evidence/m7/operations/m6-pa.png), [announcement](evidence/m7/operations/m6-announcement.png) |
| Retail | [Inventory](evidence/m7/operations/m6-inventory.png), [low stock](evidence/m7/operations/m6-low-stock.png), [private report](evidence/m7/operations/m6-stock-report.png), [operations](evidence/m7/operations/m6-operations.png) |
| System | [Settings](evidence/m7/operations/m6-settings.png), [notifications](evidence/m7/operations/m6-notifications.png), [endurance diagnostics](evidence/m7/diagnostics.png) |
| Workstation recovery | [Offline](evidence/m7/operations/lifecycle-5-offline.png), [group recovered](evidence/m7/operations/lifecycle-5-recovered.png), [WS-06 reauthenticated](evidence/m7/operations/soak-recovered.png) |

## Original M7 acceptance record

| Gate | Outcome and supporting record |
|---|---|
| M1–M6 and M7 | [Both 22-stage runs](TEST_REPORT.md#m7-final-regression-on-b4be6f2) passed including role boot, negative and recovery, account, pointer, GTK, M5, M6, renderer, scheduler, shell, HD and stress tests. |
| Scope and lifecycle | Both 4- and 6-VM profiles, independent station and Core closure, 10-VM isolation, 4 floors, 30 shops, 76 simulated devices and the two-tenant denial fixture passed. |
| Foundations | [All thirteen concepts](OS_CONCEPTS.md) include implementation, demonstration, observed behavior and limits. |
| CPU | [18 benchmark boots](SCHEDULER.md) reproduced all 324 jobs. MLFQ improved mixed first response at the cost of more switches than RR. |
| Failure and protection | [Fault injection](TEST_REPORT.md#failure-injection-and-protection) and [security review](SECURITY.md#m7-review-of-the-final-guest) cover process, storage, renderer, identity, authorization and field boundaries. |
| Reliability | [KVM 3614.560 s and TCG 3616.422 s](RELIABILITY.md) passed. Both replayed the complete audit prefix after 61 orbits and 26 confirmed commands. |
| Repeatability | The post-exercise clean builds and an independent archive rebuild matched the kernel, initrd and both boot images. |

## Original M7 package

Read [release and launch instructions](RELEASE.md), [environment](../ENVIRONMENT.md),
[demo](DEMO.md), [viva](VIVA.md), [academic report](ACADEMIC_REPORT.md)
and [operating limits](KNOWN_ISSUES.md). The source includes all
launchers and simulator tools. build/submission contains the editable
DOCX and PPTX, recorded MP4, chapter timings, source archive, both disk
images, REVISION and SHA256SUMS. The program that generates the slides
is scripts/academic.py. Keep the deployments, signing material and
handouts private. This is an isolated university demonstration.
