# M4 operating limits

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
