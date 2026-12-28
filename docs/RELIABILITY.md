# M7 continuous reliability exercise

**Both full runs passed on 28 December 2026.** Guest revision b4be6f2
was unchanged through regression, exercise and final rebuild. The
[KVM](evidence/m7/soak-kvm.jsonl) and [TCG](evidence/m7/soak-tcg.jsonl)
traces contain startup, operations, restart, per-cycle measurements,
end, presence and independent audit results. Each line contains public
test counters only. Each deployment ran continuously for its own hour.
The earlier 159.66-second KVM rehearsal is excluded.

## Design

scripts/reliability.py started two sets in separate invocations on
the same host. Each had an isolated network, a new owner-only temporary
directory, separate volumes, random credentials and a private display.
The node order in every six-value row is Core 01, Administrator 02,
Manager 03, Security 04, Facilities 05 and Tenant 06. Clock zero follows
five authenticated sessions and 76 live anchors. UTC timestamps and
host monotonic durations were collected independently. UTC advanced
about 115 seconds more than monotonic time over each run. The cause
of the clock difference was not established. The shorter, monotonic
duration controls acceptance. There was no time acceleration or splice.

A 0.5-second simulator interval supplied the 24 cameras, 28 staff doors
and eight meters, lights and PA endpoints of each type. The test fixture
allowed 3,600 seconds idle and 14,400 seconds absolute to keep users
active while exercising other stations. Default deployments still use
300 and 1,800 seconds. The standard session tests exercise expiration.

The initial sequence included a door operation, confirmed brightness,
a scheduled start and off edge, simulated announcement, inventory
reduction, report navigation, synthetic export and an abnormal demand
cycle. The driver repeated the manual operations about every eight
minutes, replenishing stock. Every sample followed a camera loss,
delivery to the authorized caches, restoration, a 3D orbit, floor and
camera selection and return to the dashboard. WS-06 was deliberately
stopped once after the first sample. The driver waited for Core to
mark only this node stale and offline, then reopened it, checked the
identity digest and required a fresh five-session marker.

## Results

| Measurement | KVM | TCG |
|---|---|---|
| UTC start | 2026-12-28T12:31:59.194+00:00 | 2026-12-28T12:32:06.243+00:00 |
| UTC end | 2026-12-28T13:34:09.059+00:00 | 2026-12-28T13:34:17.971+00:00 |
| Monotonic seconds | 3614.560 | 3616.422 |
| Orbits and camera loss/restore cycles | 61 | 61 |
| New field reports | 545630 | 545782 |
| New synthetic frames | 172235 | 172281 |
| Core RX / TX counter increases | 313164 / 284993 | 297610 / 269488 |
| State events / new cases | 233 / 2 | 233 / 2 |
| Commands / outcomes | 26 / 26 | 26 / 26 |
| Schedule edits / stock additions / removals | 1 / 7 / 1 | 1 / 7 / 1 |
| WS-06 stale samples in restart window | 7 | 8 |
| Observed delivery ms, min / median / max | 21.90 / 33.89 / 209.54 | 29.28 / 54.41 / 294.39 |
| Orbit FPS, min / median / max | 27.48 / 29.92 / 30.30 | 9.71 / 19.58 / 20.87 |
| Effective ms per frame, min / median / max | 33.00 / 33.42 / 36.39 | 47.91 / 51.08 / 103.02 |
| Aggregate QEMU RSS, MiB | 2103 | 2274–2276 |
| Core outbound queue counter | 0–280 | 0–560 |
| Input high water | 2 | 2 |
| Free MallFS blocks, start / last | 32749 / 32688 | 32749 / 32689 |
| MallDB records, start / replay | 280 / 888 | 280 / 879 |
| Guest free physical pages | 53617 / 57775–58650 / 58650 / 58650 / 58650 / 58650 | 53613 / 57771–58646 / 58646 / 58646 / 58646 / 58646 |
| Kernel heap bytes | 49152 / 49152 / 49152 / 49152 / 49152 / 49152 | 49152 / 49152 / 49152 / 49152 / 49152 / 49152 |
| User break allocation bytes | 23609344 / 3686400–7262208 / 3686400 / 3686400 / 3686400 / 3686400 | 23609344 / 3686400–7262208 / 3686400 / 3686400 / 3686400 / 3686400 |
| File descriptors | 2 / 0 / 0 / 0 / 0 / 0 | 2 / 0 / 0 / 0 / 0 / 0 |
| Sockets | 8 / 1 / 1 / 1 / 1 / 1 | 8 / 1 / 1 / 1 / 1 / 1 |
| Dropped input events | 0 / 0 / 0 / 0 / 0 / 0 | 0 / 0 / 0 / 0 / 0 / 0 |

The two incident IDs correspond to camera 10 and meter 116. Repeated
signal changes reuse the open case. The 233 state changes and two
openings are durable action counts over the complete disposable log,
including initialization. Field and Core traffic figures are differences
between the first and last counters. Each serial log had 26 confirmed
outcomes and eight Core exports. No failed commands, rejected reports,
unexpected station or device outages, login failures, dropped inputs,
journal errors, kernel panics or service exits were detected.

Delivery time starts when the host observes Core's serial change and
ends after it finds the matching version in all three authorized
station logs. It includes polling and excludes time before publication.
The whole-exercise FPS samples include click and marker observation.
For the more precise paired graphics test see [the benchmark](TEST_REPORT.md#final-renderer-gui-resource-and-build-results).
The lowest TCG sample was 9.71 FPS. The two deployments shared a host.

Measured memory and queue ranges describe samples. They cannot bound
subsecond peaks. The station 02 change occurred on its first 3D allocation.
Every later sample had the same free-page tuple on each accelerator.
The kernel heap remained fixed. The user break counter excludes static
ELF sections and stacks. The outbound queue counts per-connection
buffered bytes summed at Core. Socket counts include listeners. No
channels, IPC messages or shared mappings remained in sampled service
state. Append-only audit growth consumed persistent blocks as expected.

The driver then stopped the guests, inspected the entire chained log,
booted a fresh Core process with that disk, verified record count and
energy replay, and checked that the original bytes were an exact prefix.
Both terminal audit rows report successful replay and prefix preservation.

## Repeat

Follow ENVIRONMENT.md. Run the following for each accelerator and
retain the two output files printed at startup. The summarizer rejects
short rehearsals, incomplete logs and missing audit rows.

```sh
ACCEL=kvm python3 scripts/reliability.py
ACCEL=tcg python3 scripts/reliability.py
python3 scripts/soak_report.py docs/evidence/m7/soak-{kvm,tcg}.jsonl
```

The last line reproduces this table from the archived traces. Supply
the two newly printed paths to compare a new pair.
