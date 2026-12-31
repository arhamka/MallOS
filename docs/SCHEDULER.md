# Native scheduler comparison

## Reproduce

Run `make scheduler-lab ACCEL=tcg` and `make scheduler-lab ACCEL=kvm`.
The target builds bench-fcfs.img, bench-rr.img and bench-mlfq.img with
the corresponding Limine role selector. The same ELF first runs the
normal scheduler checks. Only the three lab roles enter scheduler_lab
in kernel/task.c. The boot thread blocks until the last worker wakes it.
Each lab halts before starting services. The driver attaches a fresh
temporary data disk for the boot checks and no NIC. The ordinary Core
and workstation roles always use MLFQ.

Each policy gets three fresh QEMU boots, each with three batches of
six real kernel threads on one vCPU. Workers execute a pause loop to
consume measured CPU ticks, sleep on the kernel timer between bursts
and exit through the normal trampoline. Sleep models waiting for I/O.
There is no disk operation in the measured region. Thread creation
uses IRQ exclusion, so all arrivals share a tick aligned to the boost
period. Interrupts are enabled for the workload. All threads must exit,
service plus idle must equal makespan, and heap use must return to the
original value. Raw serial logs, trials.json, results.md and mixed.svg
are produced in build/ACCEL/scheduler.

## Experimental design

FCFS serves the earliest ready timestamp until blocking or completion.
RR rotates after four ticks and renews its slice on blocking. Both ignore
priority. Production MLFQ uses queues 0 to 3 in order, FIFO within each,
budgets of 1, 2, 4 and 8 ticks, demotion on exhaustion and a 64-tick
boost ordered by recent service. A newly ready higher priority can
interrupt a lower one. The PIT nominally delivers 500 Hz. Test times
use 2 ms per delivered tick, including scheduling delays. Sub-tick
overhead is unresolved. An expiring slice can postpone the worker's
final exit code until the next dispatch. This explains the synchronized
finish of the equal CPU jobs under RR.

Each cell gives bursts × service ticks, sleep ticks **between** bursts
and starting level. Job order is fixed. In Mixed, the last three model
I/O, interactive and priority-sensitive work respectively.

| Load | Job 0 | Job 1 | Job 2 | Job 3 | Job 4 | Job 5 |
|---|---|---|---|---|---|---|
| CPU | 1×60,0,2 | 1×60,0,2 | 1×60,0,2 | 1×60,0,2 | 1×60,0,2 | 1×60,0,2 |
| Mixed | 1×144,0,3 | 1×96,0,2 | 1×6,0,2 | 8×2,9,2 | 12×1,6,1 | 6×1,14,0 |
| Periodic | 10×2,18,2 | 9×1,14,2 | 7×2,12,2 | 5×2,9,2 | 8×1,16,1 | 6×1,11,0 |

Wait is accumulated ready time. Turn measures arrival to completion.
Response measures arrival to first execution. Last response refers to
job 5. Throughput divides six jobs by makespan. Busy excludes idle
ticks. Switches count actual thread changes, including idle and the
supervisor. The Jain index is (sum x)² / (6 sum x²), where x equals
(service + requested sleep) / turnaround. This measures equality of
normalized completion speed, not equal entitlement. Max gap is the
longest uninterrupted ready interval. Long waits counts jobs with a
gap exceeding 128 ticks. All values are arithmetic means over three
boots, including the mean of the three maxima. Completion in finite
trials cannot rule out starvation for arbitrary arrivals.

## Results

[TCG trials](evidence/m7/scheduler-tcg.json) and [KVM trials](evidence/m7/scheduler-kvm.json)
agreed at tick resolution. These are intentionally deterministic work
budgets. Equal guest tick results do not imply equal elapsed host time.

| Load | Policy | Wait ms | Turn ms | Response ms | Jobs/s | Busy % | Switches | Jain | Max gap ms | Long waits | Last response ms |
|---|---|---:|---:|---:|---:|---:|---:|---:|---:|---:|---:|
| CPU | FCFS | 300.0 | 420.0 | 300.0 | 8.3 | 100.0 | 7.0 | 0.671 | 600.0 | 3.0 | 600.0 |
| CPU | RR | 600.0 | 720.0 | 20.0 | 8.3 | 100.0 | 97.0 | 1.000 | 40.0 | 0.0 | 40.0 |
| CPU | MLFQ | 581.7 | 701.7 | 20.0 | 8.3 | 100.0 | 115.0 | 1.000 | 80.0 | 0.0 | 40.0 |
| Mixed | FCFS | 377.3 | 537.0 | 375.7 | 9.1 | 85.1 | 48.0 | 0.572 | 498.0 | 5.0 | 498.0 |
| Mixed | RR | 164.3 | 324.0 | 17.7 | 10.7 | 100.0 | 80.0 | 0.927 | 30.0 | 0.0 | 30.0 |
| Mixed | MLFQ | 122.3 | 282.0 | 10.3 | 10.7 | 100.0 | 95.0 | 0.863 | 28.0 | 0.0 | 0.0 |
| Periodic | FCFS | 18.7 | 224.0 | 8.3 | 16.3 | 36.4 | 63.0 | 0.992 | 16.0 | 0.0 | 16.0 |
| Periodic | RR | 18.7 | 224.0 | 8.3 | 16.3 | 36.4 | 63.0 | 0.992 | 16.0 | 0.0 | 16.0 |
| Periodic | MLFQ | 20.0 | 225.3 | 6.3 | 15.9 | 35.4 | 85.0 | 0.989 | 14.0 | 0.0 | 0.0 |

![Mixed workload KVM](evidence/m7/scheduler-kvm.svg)

![Mixed workload TCG](evidence/m7/scheduler-tcg.svg)

On the mixed batch the two long FCFS jobs postponed first execution
of the priority-sensitive job by 498 ms. MLFQ dispatched it in the
arrival tick and reduced mean waiting compared with RR by 42 ms, with
15 extra switches and less equal normalized speeds. FCFS minimized
mean turnaround for the equal CPU batch. Periodic jobs slept before
using a full RR slice. Their FCFS and RR measurements coincided and
both finished the batch five ticks sooner than MLFQ. The production
choice favors interactive response under mixed demand.

## Final regression

The b4be6f2 guest reran all three policies on both accelerators.
Each accelerator completed nine boots, 27 scheduled batches and
162 jobs. Both new trials.json files matched both archived trial files
byte for byte. Their SHA-256 is
`4246a63aafa968ab0da5410fec4ab12b8457fc8433f9ce36841481fe65de53b5`.
This comparison applies to the fixed workloads and nominal tick
budgets in the table.

## M7.1 rerun

The [KVM](evidence/m71/scheduler-kvm.json) and
[TCG](evidence/m71/scheduler-tcg.json) trials use the same boot-selected
policies and six-worker batches. All 324 jobs finished. The mixed mean
first service times remained 375.7 ms for FCFS, 17.7 ms for RR and
10.3 ms for MLFQ. Mixed RR mean waiting was 164.8 ms on KVM and
164.3 ms on TCG. Turnaround was 324.4 versus 324.0 ms and Jain's
index was 0.928 versus 0.927. The original tables above describe M7.

## M7.2 regression

The [KVM](evidence/m72/scheduler-kvm.json) and
[TCG](evidence/m72/scheduler-tcg.json) trials at a75998f each cover
nine independent boots, 27 batches and 162 jobs. Both produced
the same SHA-256 as the original final regression above. For Mixed,
FCFS, RR and MLFQ had mean ready waits of 377.3, 164.3 and 122.3 ms
and first service at 375.7, 17.7 and 10.3 ms respectively. RR had
the highest normalized Jain index at 0.927. MLFQ had the lowest
mean turnaround at 282.0 ms and used 95 switches. Its response
advantage depends on the workload. The lab workers remain preemptible.
The first-dispatch change in the boot starvation probe affects only a
separate one-store measurement.
