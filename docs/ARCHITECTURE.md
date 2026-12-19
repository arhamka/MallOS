# M2 kernel architecture

Both UEFI images still boot the same ELF. After the M1 role banner, the
kernel runs the dependency-ordered checks in [boot.c](../kernel/boot.c).
The boot thread supervises the demonstrations. After collection it blocks
and the idle thread continues receiving interrupts.

## CPU and interrupts

The GDT has kernel and user code/data pairs and a 64-bit TSS. The I/O
bitmap offset denies user port access. Double fault, NMI, machine check
and the kernel breakpoint probe have separate IST stacks. All 256 IDT
entries use interrupt gates. Only vector 128 accepts software interrupts
from CPL 3. Vector 129 is a kernel reschedule request. The assembly stub
normalizes error codes, saves registers and segment selectors and clears
DF. The C dispatcher returns the selected frame for IRETQ. Ring 3 entries
use the running thread's TSS.RSP0. Unexpected kernel faults panic with
vector, error, RIP, CS, RSP and CR2 for page faults. User exceptions
terminate the offending process. NMI, machine check and double fault
remain fatal.

Before frame allocation, a static supervisor page-table window in PML4
slot 510 gives access to physical ACPI tables and uncached APIC registers.
The kernel checks table checksums, reads MADT addresses and the ISA timer
override, masks both PICs and routes PIT channel 0 via the IOAPIC to
local APIC vector 32. EOI precedes scheduling. Tick-derived uptime measures
delivered interrupts. Long masked intervals can lose ticks.

## Memory ownership

The Limine map supplies two bitmaps for eligibility and current availability.
Only entire usable 4 KiB pages below 4 GiB qualify. Reserved entries override
usable ranges. Frame zero, loader data, firmware, kernel and framebuffer
stay outside the pool. Every new VM page is zeroed.

A kernel-owned four-level root retains the boot higher half. All roots
share the supervisor half, including a pinned slot 509 for the 2 MiB
RW/NX heap. The heap uses 16-byte alignment, first fit, splitting and
adjacent coalescing. CR0.WP enforces read-only mappings. Private lower
halves enforce user permissions and W^X. Mapping changes invalidate the
local TLB and empty private tables are pruned. Switching roots reloads CR3.
Reaping frees stacks off the dead stack. Collection frees the entire
inactive private tree and releases the PCB.

## Execution and scheduling

Interrupt exclusion serializes the fixed 32 TCBs and 16 PCBs. IDs increase
across slot reuse. Process state is computed from the live threads.
Running takes precedence over ready, then blocked. A new process has no
threads yet. Exit marks all threads dead and retains a zombie status for
the parent. Orphaned children belong to the kernel. Each scheduled thread
has a 16 KiB kernel stack except the boot thread on Limine's stack.
FXSAVE64/FXRSTOR64 preserve x87 and SSE. OSXSAVE and FSGSBASE are disabled.
The integer-only kernel never uses SIMD outside the explicit register test.

Four logical FIFO queues use level and arrival sequence in a bounded TCB
scan. Levels 0–3 represent urgent, interactive, normal and background work.
New workers start at 2. The configurable quanta default to 1, 2, 4 and
8 ticks. Spent slices survive a yield or sleep. Expiration demotes one
level, rotating at the bottom. Higher priority wakeups preempt on the tick.
Every 64 ticks a boost resets levels and slices, preserving ready order.
Idle is excluded from queue selection until all queues are empty.
The scheduler counts actual switches, preemptions, boosts, demotions,
wait and run ticks. Diagnostics capture process and thread state over COM1
and a subset on screen.

## Executables

M2 embeds three separately linked static ELF64 files in kernel rodata.
This keeps the boot path independent of the M3 initrd. The loader accepts
little-endian x86-64 ET_EXEC with 1–8 page-aligned PT_LOAD segments in
[0x400000, 0x800000), R/RX/RW only. It bounds file and memory sizes,
rejects overlap and requires an entry within file-backed executable bytes.
The zeroed remainder covers BSS. The user heap begins at 0x10000000.
Each user thread gets a private 4 KiB NX stack separated by a guard page,
an initial SysV-aligned RSP and the entry argument in RDI. Threads share
their process root. See the [syscall reference](SYSCALLS.md).

## M3 boot and drivers

The root bus driver binds a writable transitional VirtIO block function
only in Q35 slot 5. The EFI image remains read-only. The legacy port
transport uses one polling split queue, FLUSH and a pinned bounce buffer.
The timeout resets the device and quarantines its static DMA memory.
No user process can issue raw requests. Device IDs increase at boot.
Probe status, vector, capacity and optional read, write, IRQ and control
callbacks live in device.h. /dev entries expose the numeric IDs only.
ISA overrides are applied to both i8042 ports. They share a 128-entry
FIFO under IRQ exclusion. Overflow evicts the oldest event.

Limine loads one USTAR module. scripts/initrd.py sorts regular files below
bin and assets, fixes times and permissions, and puts eight lowercase hex
digits of FNV-1a in each file's uname. The kernel checks header sums,
payload checks, lengths, paths and two end blocks before starting init.
Checksums detect corruption and provide no authentication. The VFS mounts
the archive at /boot and uses a 96-node static cache. Executable indexes
now resolve to read-only /boot/bin paths. M2's ELF checks still apply.

## MallFS v1

The image is a dedicated 4 MiB raw file with 512-byte sectors. All
integers are little endian. scripts/qemu.py creates new empty images
exclusively. The kernel never reformats invalid media. Sector 0 consists
of MLFS, version 1, allocation bitmap and generation (four u32 words),
eight 48-byte directory entries (name[32], kind, mode, UID, length),
eight u32 block checksums, eight parent IDs (zero for root and otherwise inode + 1), 44 reserved bytes and FNV-1a of bytes 0–507.
The /data directory binds inode i to one block in sectors 16+8i
through 23+8i. Each allocated block is read ahead into a resident cache
and checked in full. Directory mode is 0700 and file mode is 0600 for UID 1000.

Before write-back, flush the new metadata in sector 2 and block in 3–10.
Flush sector 1 containing LOG1, index and generation, zero padding and
the same record checksum. Then write and flush home locations and finally
clear and flush sector 1. Recovery validates the committed pair before
idempotent replay. This assumes atomic sector writes and working flush.
The last three sectors are reserved for disposable test controls and
block probes. No database or multi-file transaction is provided.
