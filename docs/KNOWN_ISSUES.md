# M3 scope and limitations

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
