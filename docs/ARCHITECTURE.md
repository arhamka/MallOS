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
