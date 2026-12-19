# M2 scope and limitations

- The tested machine is single-CPU QEMU Q35 with OVMF. The controller
  setup targets xAPIC and an IOAPIC covering GSI zero. SMP, x2APIC,
  physical machines and alternative firmware remain unverified.
- M2 manages frames below 4 GiB. It reserves the loader's structures and
  existing upper-half mappings for the lifetime of the system. The heap
  reserves 2 MiB. The idle thread retains one 16 KiB kernel stack.
- There are 16 PCB slots and 32 TCB slots including boot and idle.
  Per-thread user stacks have one page plus a guard. Kernel stacks
  are heap allocations without guard pages. No demand paging, AVX,
  dynamic linking, custom TLS bases or general file-backed exec yet.
- The only user binaries are the embedded demonstrations. Init is the
  first ELF program after kernel probes. Its child control is restricted
  to a built-in list. M2 uses a demo identity and capabilities. User
  authentication, real service supervision and file ACLs remain future work.
- Uptime tracks delivered timer ticks. Firmware time and masked intervals
  are excluded. The framebuffer shows snapshots. The serial log carries
  full per-vector, process and thread details. The stress runs exercise
  T-02 and T-03. The project-wide one-hour reliability soak, scheduler
  comparisons against FCFS/RR and login timing remain open.
- The host records reported triple faults and unexpected exits separately.
  An accelerator that reports only reset cannot establish the underlying
  fault from exit status alone. A boot deadline without scheduler evidence
  is reported as a timeout.
