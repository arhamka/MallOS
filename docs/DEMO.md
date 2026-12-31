# MallOS v1.0.0 — Graphite demonstration

Project led by Muhammad Arham Kashif. Start with the [installation guide](QUICK_START.md). The retained [silent tour](https://github.com/arhamka/MallOS/releases/download/v1.0.0/MallOS.mp4) shows the post-login workflow.

## Appearance and fallback

Show the [M7.1 and M7.2 comparison](M72_REPORT.md) before starting.
On a test station open the gear, change Graphite to Midnight and save.
Reopen just that station. Show the sign-in palette, authenticate off
camera, change back to Graphite and save again. Compare a selected
shop in the 2D plan and the 3D view. A tenant has a narrower view.
The packaged silent video starts after sign-in. Keep all handouts,
desktop paths and real identities off the projected screen.

Use a fresh, private extraction of the package for classroom changes.
Keep the original deployments offline. All operations below concern
fictional equipment. Allow time for UEFI, kernel checks and five logins.
The normal idle timeout is five minutes, so sign back in as needed.

## Windows introduction

Use a disposable installation configured as in WINDOWS.md. Double-click
the local MallOS.exe with MallOS.ini beside it. Choose Complete and
Balanced. Open Diagnostics and confirm the image checks, available
memory and accelerator. Launch and wait for Running with IDs 1–6.
Show the six QEMU windows. Close the controller, reopen it and show
that the guests stayed up. Use the Ubuntu terminal only for simulator
events during this route. Set `export MALL_DIR=private-five` there.
Use Restart with WS-06 selected at step 5 and Stop group at the end.

A delayed connection leaves a cached screen with commands disabled.
Point out the reconnecting indicator and wait for a fresh view. Never
repeat a command on speculation. Review the result first. An expired
session or a replacement connection requires a new sign-in. To compare
profiles, stop the deployment before changing the selection. Performance
reduces motion detail while preserving the same controls and access.

## Terminal preparation

Check the package as described in RELEASE.md. In the source directory
run `make -j8 images`. For a new six-guest deployment run
`umask 077` and `make provision-five` once. Keep private-five/accounts.txt
off screen. On an issued profile take a complete offline backup first.
Check desktop focus, available memory and the clock. Use two terminals
in the same directory.

```sh
# Terminal A
export ACCEL=kvm
make mall-five
```

Use ACCEL=tcg when needed. In terminal B set
`export MALL_DIR=private-five` for all simulator commands below.
For the smaller profile substitute `make provision` once,
`make mall`, `export MALL_DIR=private`, `make restart-workstation WS=2`
and `make stop`. With three workstations log out and reuse one to
demonstrate Facilities and Tenant.

## Five-minute route after startup

1. Point out the boot checks, Core counters and TLS status. The early
   fault counter includes deliberate isolation probes. Sign in on
   WS-02 as Administrator, 03 as Manager, 04 as Security, 05 as
   Facilities and 06 as Tenant. Compare the rail and live totals.
2. On WS-02 open **Floor map**, then **3D digital twin**. Drag to orbit
   and tilt, right-drag to pan, use the wheel, Reset, Explode and
   Orbit 360. Pick Ground. Choose a shop and the camera beside it.
3. Select camera 10 in CCTV on Security and Manager. Run
   `make camera-loss`. Show the lost preview and linked incident.
   Run `make camera-restore`. Check the restored image, acknowledge
   the incident and resolve it once clear.
4. On WS-05 show Energy. Run `make energy-peak`, look at the meter
   and the Energy layer, then run `make energy-normal`. On WS-06 show
   the private inventory and restricted layer list.
5. Close WS-06 only. Keep a live preview running on WS-04 until Core
   shows the disconnect. Run `make restart-workstation-five WS=6`.
   Show the fresh login, unchanged identity and recovered state.
   Finish on Core diagnostics and the scheduler comparison.

## Extended route

Repeat the short route with these stops. Verify the observer after
each action. Buttons that require confirmation should leave the
simulator unchanged until confirmed.

| Stop | Demonstration and visible evidence |
|---|---|
| Navigation | Use Tab, Enter and Escape on the layer dropdown. Collapse the rail, toggle Reduced motion, save preferences and reopen Settings. The bell still shows an alert when quiet mode is on. |
| Building | Select All, Explode, Gap + and Gap −. Rotate the separated building. Switch perspective and orthographic projection. Select a shop, then switch floors. Use the 2D control to return. |
| Live markers | Select Ground and camera 41. Run `make camera-loss DEVICE=41`, then `make camera-restore DEVICE=41`. Check the highlighted marker and synthetic tile on authorized stations. The Tenant menu omits cameras. |
| Security | In CCTV compare the grid and large preview. Administrator or Security can confirm a still export. Show the audit grant. On Doors select ordinary staff door 11, review Lock or Unlock, cancel once, then confirm. Manager can observe the resulting change. |
| Cases | Run `make door-forced`. Open the incident, acknowledge and jump to the location. Run `make door-normal` before resolving. Signals never control emergency functions. |
| Energy | Show instantaneous kW, history and the sample interval. Use `make energy-peak DEVICE=122` for the Ground overlay, followed by `make energy-normal DEVICE=122`. Meter 116 is the default. Missing samples appear as gaps. |
| Lights | Select 117. Set 42% and confirm the level. Check Manager and the Lighting layer. Edit the weekly UTC schedule and choose Demo window. Review and confirm immediately. The start is about 20 seconds from setup and the off event about 15 seconds later. A later manual adjustment holds the rule until resumed. |
| PA | On Manager select 118, preview a template and confirm. Follow progress and completion on Security. Playback is simulated and silent. |
| Tenant | On a fresh demo use the first stocked SKU. Note quantity and reorder level. Remove enough to reach the threshold without going negative. Review and confirm, show the badge, movement and shortage report, then replenish. Manager has no stock view. The automated two-tenant denial evidence is in TEST_REPORT.md. |
| Recovery | Observe the active peers while WS-06 is closed and relaunched. The old token does not return. For a field outage use `make stop-simulators`, inspect stale and unavailable states, then `make simulators`. This creates many durable incidents, so reserve it for a disposable group. |
| OS evidence | Show Core free pages, heap, sockets, service counts and scheduler queues. Open SCHEDULER.md for the three boot policies. Explain the two-millisecond tick and the cost in switches. Open Administration and record a recent audit number. |
| Persistence | Run `make stop-five` and wait for terminal A to exit. Run `make mall-five` again with the same directory. Sign in, locate the prior audit entry and check the stock movement. The restart appends new records. Close Core and verify its group exits. |

For a lost window, check whether the process is already running before
requesting relaunch. A stale tile may need a fresh simulator report.
Use the matching restore command, then wait. If a session expires, sign
in again. If the launcher rejects a profile, preserve it and use the
recovery table in RELEASE.md. Do not reissue the group or reset storage.

## Recording plan

Play MallOS.mp4 for the 50-second post-login tour. recording.json maps
chapter starts to host seconds. For a new capture follow ENVIRONMENT.md.
For a narrated extended take, record boot, pause before credential entry,
resume on the five dashboards, follow the table in order and end on
the prior audit entry after restart. Keep private files and passwords
outside the capture. The supplied movie covers the administrator route.
Use the captured role and recovery screens or the live group for the
other stations.
