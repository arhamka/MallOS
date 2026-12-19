# M2 syscall ABI

A 64-bit Ring 3 caller executes `int $0x80` with the call number in RAX,
argument 1 in RDI and argument 2 in RSI. Unused arguments are ignored.
RAX returns a signed 64-bit result. Other integer registers, the user stack
and flags are restored by the interrupt stub and IRETQ. Inline assembly
uses memory and condition-code clobbers. See [the shared numbers](../kernel/include/abi.h),
[dispatcher](../kernel/syscall.c) and [C wrappers](../user/runtime.h).

| RAX | Name | RDI | RSI | Result |
|---:|---|---|---|---|
| 0 | PID | | | Process ID |
| 1 | TID | | | Thread ID |
| 2 | OUTPUT | Buffer VA | Bytes | 1–256 printable ASCII bytes written as one PID-prefixed COM1 line. Requires CAP_OUTPUT |
| 3 | YIELD | | | 0 after rejoining the current queue |
| 4 | SLEEP | Ticks | | 0 after at least 1–30,000 requested ticks |
| 5 | EXIT | Status 0–127 | | Terminates all threads in this process |
| 6 | GROW | 4096 | | Base VA of one new zeroed RW/NX page. Limit 256 pages |
| 7 | THREAD | Executable user VA | Argument | New TID. The entry receives the argument in RDI on its own stack |
| 8 | THREAD_EXIT | | | Terminates this thread. The last live thread exits the process with status zero |
| 9 | CLOCK | | | Delivered timer ticks since PIT setup, nominally 500 Hz |
| 10 | SPAWN | Program index | Argument | Child PID. CAP_SPAWN permits worker (1) or fault (2) |
| 11 | WAIT | Child PID | | Nonblocking collection returns status once, or AGAIN while live |
| 12 | KILL | Child PID | | 0 after terminating a live direct child with status 9. Requires CAP_SPAWN |

The kernel starts embedded init (index 0) with both capabilities. Children
inherit its UID and only CAP_OUTPUT. A denied capability is logged before
the handler runs. A fault terminates the process with status 128 + vector.
Every successful thread or process entry must explicitly exit. There is
no caller to return to. Heap pages are released at process collection.

| Negative result | Meaning |
|---:|---|
| -1 | Capability denied |
| -11 | Child still live, process or thread resources unavailable |
| -12 | Page allocation or heap quota failure |
| -14 | Inaccessible source range or non-executable thread entry |
| -22 | Invalid size, status, content, program or child |
| -38 | Unknown call number |

OUTPUT checks its length before copying. Each page is walked in the
caller's root with the user bit required at every level. A failed copy
produces no partial output. Kernel handlers use the supervisor direct map.
Interrupt exclusion protects these short operations on the single CPU.
