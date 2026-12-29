# MallOS M7.2 · Graphite

[Setup](WINDOWS.md) · [Walkthrough](DEMO.md) · [Guest controls](MALLUI.md) · [Release checks](RELEASE.md)

## What changed

| M7.1 · previous build | M7.2 · default Graphite |
|---|---|
| ![Previous dashboard](evidence/m72/before/dashboard.png) | ![New dashboard](evidence/m72/m6-dashboard-admin.png) |
| ![Previous exploded model](evidence/m72/before/exploded.png) | ![New exploded model](evidence/m72/twin/exploded.png) |

The images on the left come from the M7.1 baseline. The right column
shows the M7.2 guest at a75998f. These are QEMU framebuffer captures.
Incident counts, clocks and selection state vary between runs.
The [optional Midnight sign-in](evidence/m72/midnight.png) uses the
earlier blue palette with the current layout. The Windows controller
at a3dcb25 uses Graphite independently.

| Palette | Values |
|---|---|
| Canvas, rail, card, elevation, edge | `#141416` · `#1E1E20` · `#28282B` · `#343437` · `#454548` |
| Primary, secondary and highlighted text | `#F5F5F7` · `#B4B4BB` · `#D6D6DF` |
| Selection, tinted background and active switch | `#60AFFF` · `#303E54` · `#0A84FF` |
| Healthy, warning, critical and unavailable | `#30D158` · `#FFB340` · `#FF756C` · `#9999A3` |

Text labels accompany health and availability. The contrast test checks
primary, secondary, highlighted, warning, critical and healthy foregrounds
against the canvas, sidebar and card at 4.5∶1 or higher. It also checks
selection blue on the canvas. These checks cover the specified pairs.
They do not certify all accessibility requirements.

## Sign-in and command center

| Foundation checks | Authenticated station before operator sign-in |
|---|---|
| ![Boot](evidence/m72/boot.png) | ![Login](evidence/m72/login.png) |
| **Manager** | **Security** |
| ![Manager](evidence/m72/m6-dashboard-manager.png) | ![Security](evidence/m72/m6-dashboard-security.png) |
| **Facilities** | **Tenant** |
| ![Facilities](evidence/m72/m6-dashboard-facilities.png) | ![Tenant](evidence/m72/m6-dashboard-tenant.png) |
| **Settings** | **Notifications** |
| ![Settings](evidence/m72/m6-settings.png) | ![Notification drawer](evidence/m72/m6-notifications.png) |

The administrator appears in the comparison above. Change appearance
under Settings and save on the workstation. Rebooting the same station
reloads the selection before sign-in. The splash and Core use Graphite.
The [offline form](evidence/m72/operations/offline.png) shows a connection
message before credentials can be submitted.

## Find a device without issuing a command

The two map modes share floor and device identifiers. Orbit the
[building](evidence/m72/twin/building.png), [rotate](evidence/m72/twin/rotated.png)
and [isolate Ground](evidence/m72/twin/ground.png). Pick a shop or
[camera](evidence/m72/twin/camera.png). Switching
[layers](evidence/m72/twin/layers.png) changes marker visibility.
A simulated action still requires authorization and confirmation.

| 2D plan | Visible shop selection |
|---|---|
| ![Plan](evidence/m72/twin/2d.png) | ![Shop](evidence/m72/twin/shop.png) |
| **Abnormal power demand** | **Lighting** |
| ![Peak](evidence/m72/twin/peak.png) | ![Lights](evidence/m72/twin/lighting.png) |

![An incident highlighted on the model](evidence/m72/twin/incident.png)

## Operations

| Task | Screens |
|---|---|
| Security | [CCTV](evidence/m72/operations/m5-cctv.png) · [Camera grid](evidence/m72/operations/m5-grid.png) · [Still confirmation](evidence/m72/operations/m5-export-confirm.png) · [Staff doors](evidence/m72/operations/m5-doors.png) · [Incidents](evidence/m72/operations/m5-incident.png) |
| Facilities | [History](evidence/m72/operations/m6-history.png) · [Lighting](evidence/m72/operations/m6-lighting.png) · [Brightness](evidence/m72/operations/m6-brightness.png) · [Schedules](evidence/m72/operations/m6-schedule.png) · [PA](evidence/m72/operations/m6-pa.png) |
| Shops | [Directory](evidence/m72/operations/m6-directory.png) · [Inventory](evidence/m72/operations/m6-inventory.png) · [Low stock](evidence/m72/operations/m6-low-stock.png) |
| Reporting | [Operations](evidence/m72/operations/m6-operations.png) · [Movement](evidence/m72/operations/m6-movement-report.png) · [No data](evidence/m72/operations/m6-no-data.png) |
| 1920 × 1080 | [Login](evidence/m72/hd-login.png) · [Overview](evidence/m72/hd-dashboard.png) · [Twin](evidence/m72/hd-twin.png) · [Core diagnostics](evidence/m72/hd-core.png) |

The m5 and m6 prefixes identify the test drivers. All operations images
here are new captures from the M7.2 guest. The synthetic CCTV colours
are part of the test signal. The graded cards, edge coverage, cached
glyphs and short transitions require no live background blur.

## Windows

| Standard · four guests | Complete · six guests |
|---|---|
| ![Standard](evidence/m72/standard.png) | ![Complete](evidence/m72/complete.png) |

Windows ShellExecute opened the rebuilt executable with Ubuntu running.
See [Windows verification and manual checks](WINDOWS.md#windows-acceptance-evidence)
for both groups, profile selection, restart, error handling and the
remaining desktop checks. Keep MallOS.ini beside the executable.

## Graphics and regression results

Each build ran on its own X server. The orbit rate counts frames
between guest motion markers divided by elapsed host seconds. Each
dual cell lists the two workstations. The input check times twelve
injections to the expected title in the captured frame. These figures
describe individual runs. They do not isolate the cost of one colour
change or predict performance on another host.

| Measurement | M7.1 KVM | M7.2 KVM | M7.1 TCG | M7.2 TCG |
|---|---:|---:|---:|---:|
| Balanced, one view in FPS | 31.88 | 31.63 | 30.07 | 30.22 |
| Balanced, two views in FPS | 31.78 / 31.72 | 31.92 / 31.71 | 30.07 / 29.99 | 30.21 / 29.94 |
| Performance, two views in FPS | 31.87 / 31.63 | 31.76 / 31.68 | 30.31 / 30.22 | 30.35 / 30.46 |
| Median title update in ms | 37.0 | 36.0 | 98.5 | 59.4 |
| Launch to secure in seconds | 6.282 | 6.141 | 7.757 | 7.435 |

Compare the [baseline](evidence/m71/performance.json) and
[new measurements](evidence/m72/performance.json). Both new runs
passed all 23 stages, including the four- and six-VM groups, 76
endpoints, role boundaries, saturation, native input, 1280 × 720
and 1920 × 1080 displays, fullscreen toggles and two reboots for
the theme switch. See [the verification record](TEST_REPORT.md)
for the stopped attempts and the retest boundaries.

## M7.2 continuous reliability

The [two six-guest runs](RELIABILITY.md) reached 3614.848 monotonic
seconds under KVM and 3614.979 under TCG. Each completed 61 cycles of
camera loss, recovery and orbit with 26 matched commands and outcomes.
The planned [WS-06 replacement](evidence/m72/operations/soak-recovered.png)
required a fresh login. Both independent Core boots validated the audit
prefix. See the [Core counters](evidence/m72/soak-core.png). Endurance
accounts used longer session limits than the default operator policy.
