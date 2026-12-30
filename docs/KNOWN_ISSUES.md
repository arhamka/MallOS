# Operating limits

M7.2 retains the session policy and trusted-host requirement.
Graphite is the default. Midnight changes only the workstation.
The Core console, splash and Windows launcher stay Graphite.
Fractional scaling can soften type. The framebuffer uses
printable ASCII and the simulated feeds are synthetic. Earlier timing
rows describe prior images. See [M7.2 measurements](M72_REPORT.md).

- Guest PIT ticks and host time differ. Normal sessions expire after
  five idle or thirty absolute guest minutes. Plan to sign in again
  for a long demonstration. A lost TLS stream also requires sign-in.
- A physical disk stall can still delay Core, and a failed durable
  flush can disable service. Check host I/O pressure. Keep the entire
  stopped group together for recovery. Never disable flush barriers.
- TCG requires 160 MiB per workstation in the tested networked boot.
  The M7.1 median title latency was 98.5 ms despite higher orbit
  throughput. WSLg responsiveness varies with the host and other VMs.
- The launcher is an unsigned 64-bit Windows Forms application. WSLg
  and a configured Linux project remain necessary. Windows shell open
  was exercised with the distro running. The owner confirmed physical
  Explorer opening and Diagnostics during Stage 1. A stopped-distro start
  and separate folder windows await [desktop verification](FINAL_RELEASE_CHECKLIST.md).
  Boot images are reproducible. Windows compiler metadata, presentation
  files, live measurements and footage may vary.

## M7 operating limits

- Only isolated, fictional devices are supported. Field v1 authenticates
  the simulator. There is no external Modbus adapter. PA sends one
  approved template to one eligible zone per confirmation and shows
  playback state without audio. There are no life-safety controls.
- Power represents eight disjoint common areas. No tenant meter is
  installed. Gaps over two seconds and resets break integration.
  The latest unflushed ten-second window can be lost. Longer reporting and CSV
  are unavailable. CCTV export retains only the latest private still. See the retention limits below.
- Each lighting zone has one weekly rule. Time is UTC. Missed edges
  during downtime are skipped. An accepted manual override holds until
  resume or a rule edit. A timeout records uncertainty. Inspect telemetry
  and incidents before retrying.
- Each unit has 64 lifetime SKU slots including archived items. The
  append-only journal has no pruning or automatic archival. Inspect
  the local free block and journal counters and back up complete groups.
  Use a new private copy for migration tests. Never downgrade in place.
- Timings depend on the host. Keep the demonstration separate from
  heavy builds and other VM suites. Severe host I/O stalls can exceed
  the bounded VirtIO flush budget, causing a fail-closed startup.
  Preserve the disk and retry with healthy storage after stopping the
  affected group. Never bypass a replay rejection or a profile lock.
- The GTK tests use private Xvfb and Openbox. Other compositors and
  display scaling may need separate checks. Both WSLg checks covered
  window visibility, secure login and the framebuffer. Automated
  interaction was limited to private displays.
- The logical UI is 1280 × 720 with scaled output at 1920 × 1080.
  Text input is ASCII. The software-rendered scene is schematic.
  Measured TCG rates ranged below 30 FPS. Performance mode reduces
  detail. A failed scene reservation can retain partial pages until
  process exit. Subsequent attempts are disabled and 2D remains usable.
- The [two one-hour exercises](RELIABILITY.md) used separate test
  identities and longer session timeouts. UTC advanced about 115 s
  more than monotonic elapsed time in each run. Both passed by the
  shorter duration. No physical hardware validation, external security
  review or production reliability guarantee is implied.
- The [scheduler trials](SCHEDULER.md) use fixed kernel work and timed
  sleeps on one vCPU. Longer loads and multiple CPUs remain untested.
  The historical milestone notes below describe their original scope.

# Historical M5 operating limits

- This educational simulation uses a trusted operator, host, firmware,
  launcher and simulator. The device stream is authenticated, with a
  new key per group launch. Its loopback port is local to the host.
  A privileged host or a process able to access the temporary key
  can impersonate the simulator. One simulator connection represents
  all anchors. Losing it eventually raises a fault on every active
  controller. No claim of production security or real hardware support.
- The versioned catalog is fixed once sealed. The deployed schema has
  one building, up to 160 records and a 700 by 400 plan per floor.
  Additional mall layouts need their own validated configuration and
  fresh profile or explicit migration. Older binaries reject new
  action types. A simulator restart resets simulated physical values.
  The server retains all command outcomes and incident history.
- A recurring fault while an incident is still open belongs to the
  same case. One active case is tracked per device. The live timeline
  displays five events. The UI can query 64 recent resolutions and
  older transitions remain in MallDB. There is no automatic archive.
  Resolve through the operator workflow after clearing the fault.
  A command timeout is uncertain, even if later telemetry agrees.
- Frame timestamps are Core receipt times. Synthetic 24 by 16 indexed
  patterns are deliberately small. There is no recording or export.
  Device and input timing depend on delivered guest ticks. A stalled
  host can delay fault detection. Heavy concurrent builds or VM groups
  can also delay initial reports beyond the stale or offline thresholds.
  During an overloaded KVM run, Core recorded seven controller timeouts
  while processing the startup queue. The devices recovered. Such cases
  still need operator review. Run one demonstration group at a time.
- Energy, lighting, PA, full inventory and reports remain outside M5.
  The project-wide continuous one-hour reliability soak and scheduler
  comparison are still required for final project testing.

# Historical M4 operating limits

- The target is single-vCPU Q35 under QEMU, OVMF, PS/2, 1280 by 720
  RGB and transitional VirtIO block and network adapters. No physical
  hardware, external network, device gateway or production deployment
  is supported. Legacy no-NIC boots retain the original local screens.
- IPv4 is static on one isolated subnet. The server holds 12 connection
  slots. The registry supports 31 issued workstations. Five simultaneous
  graphical workstations have been exercised. All parsing, hashing,
  authorization and drawing run in the guests. Argon2id verification
  serializes the listener briefly. This is a bounded simulation with
  no claim of resistance to denial of service.
- The trusted host supplies UTC at boot and fresh entropy. Delivered
  timer ticks can lag during VM suspension or heavy I/O. Never clone a
  running session or use real credentials. Development certificates
  expire after 90 days. Enrollment changes enable or revoke pre-issued
  identities. There is no online CA, automatic rotation or independent
  security assessment.
- Shared demonstration passwords are confined to isolated development.
  They depend on ignored local input and cannot be recovered from Git.
  Updating a sealed profile needs its current administrator credential,
  enrolled WS-02, an intact database, sufficient journal space and
  temporary space for a server disk copy. Stop both groups first.
  [Recovery instructions](NETWORK.md#development-passwords) cover an
  interrupted publication.
- Account edits, registry administration and redacted audit reads use
  MallProto. The landing pages display permissions and events. Planned
  routes are disabled. The event feed holds five rows and resumes from
  a same-account in-memory cursor across a link loss. A full workstation
  reboot discards this cache. Replay covers 256 recent summaries before
  the current-state snapshot takes over.
- MallFS v2 commits synchronously. An overloaded VM host can exceed the
  bounded block timeout, including during flush. Avoid overlapping whole
  suites. A failed write requires a fresh mount. An exhausted audit
  volume fails closed and needs operator recovery. No automatic archive,
  trusted external hash anchor, rollback protection or disk encryption
  is present. See [MallDB](DATABASE.md).
- `make network` opens four VMs. Five roles at once require the
  [six-VM profile](NETWORK.md#choose-a-group) and its own credentials.
  An existing three-workstation registry cannot enroll two additional
  keys just by changing the VM count.
- GTK absolute pointer tests cover QEMU 8.2.2 on X11 with a native
  window and 125% fullscreen scaling. Physical monitors, WSLg, Wayland
  and mixed-DPI desktops were not independently exercised. The PS/2
  fallback uses relative capture and cannot align two independent
  pre-grab positions. The headless regression keeps this fallback.
- The final one-hour soak and future simulated device load are outstanding.

# Historical M3 scope and limitations

- The verified platform is single-vCPU QEMU Q35 with OVMF, xAPIC,
  IOAPIC, PIT, a 1280 × 720 × 32 RGB framebuffer, PS/2 input and a
  transitional VirtIO block function in slot 5. No SMP, USB, physical
  machine, modern-only transport or hotplug support is claimed.
- The allocator manages frames below 4 GiB. The kernel heap is 2 MiB,
  with 16 PCBs and 32 thread slots. User stacks have one page plus a
  guard. Kernel stacks have 16 KiB and no guard. IRQ exclusion serializes
  short operations and storage polling. Long masked intervals can lose
  ticks. The I/O timeout counts TSC cycles and has no wall-time guarantee.
- MallFS v1 is a small teaching filesystem with eight inodes, a 4 KiB
  maximum per file and one flushed transaction at a time. It assumes
  atomic sectors and working flush. There is no general fsck, database,
  automatic reformat or protection against malicious media. A damaged
  archive is fatal to boot. A failed data mount leaves /data absent.
- User programs are allowlisted static ELFs from the initrd. A single
  development UID and capability checks precede real identities. IPC
  channels are bounded, pairwise and tied to process lifetime. There
  is no general wait-cycle detector. Blocking callers need a live peer.
- The GUI uses a US ASCII keyboard layout, a single fullscreen surface
  and software drawing. Use test strings only. The fields do not provide
  authentication. Password characters are masked and cleared on submit.
  Device status here refers to the local guest. There is no network or
  real-world mall equipment connection.
- The project-wide one-hour reliability soak, FCFS/RR comparison,
  networked sign-in timing, role and end-to-end security tests remain
  outstanding. The 12,000-tick stress run is shorter than the soak.
  QEMU reset traces cannot always distinguish the underlying hardware
  cause if the accelerator reports only shutdown.

## M4 storage update

The v1 limits above apply to legacy media. New v2 volumes use a bounded
pool of up to 128 MiB. File bytes are checked on read. Writes still mask
interrupts and flush synchronously. Large unlinks can delay timer service.
A failed flush requires a reboot to re-establish certainty. The kernel
does not authenticate disk contents or provide multi-call transactions.

### M6 reporting limits

Reports use the newest 256 operational transitions, 64 movements
per unit and 360 ten-second energy intervals. A one-hour selection
can be partial under high activity or after an outage. Snapshot
reports describe current status. The charts are not daily or monthly
billing summaries. CSV export is omitted. MallShell has no CAP_FILES
grant and the workstation volumes are shared across logins. Granting
unrestricted writes would defeat the existing data separation.
