# Lab notebook: Who Gets the CPU?

**Team:** Zain Aleem (31771), Saad Faheem (31625)
**Help from outside the team:** none

---

## Who led what

| Milestone | Task | Lead |
|---|---|---|
| M1 | 1.1 gdb trace and entry 1 | Each member alone (second syscall: Zain `write`, Saad `exec`) |
| M1 | 1.2 `getpinfo` | Zain Aleem |
| M1 | 1.3 `ps` | Saad Faheem |
| M1 | 1.4 `nsyscall` | Saad Faheem |
| M2 | 2.1 `rticks` and `nsched` | Zain Aleem |
| M2 | 2.2 `spin` and `iobound` | Zain Aleem |
| M2 | 2.3 `schedtest` | Saad Faheem |
| M2 | 2.4 Round-robin baseline | Saad Faheem |
| M3 | 3.1 Tickets and `settickets()` | Zain Aleem |
| M3 | 3.2 Random number generator | Saad Faheem |
| M3 | 3.3 Lottery scheduler | Zain Aleem (with Saad) |
| M3 | 3.4 Stress tests | Saad Faheem |
| M4 | 4.1 Ratio experiment | Zain Aleem |
| M4 | 4.2 Own question (b), CPUS=3 | Saad Faheem |
| M4 | 4.3 AI check | Saad Faheem |
| M4 | 4.4 Report | Both |

Note on git history: the three M1 commits for 1.3, 1.4 and `pinfotest` show the author
`staging <staging@example.com>`. They were applied by Saad with `git am` from patch files that
carried a placeholder author. `.mailmap` maps them to Saad.

---

## Milestone 1

### Design decision (1.4): where `nsyscall` is reset

`nsyscall` is set to 0 in `allocproc()` (kernel/proc.c). Every new process, including every child of `fork`, goes through `allocproc()`, so each process starts counting from zero. The child does **not** inherit the parent's count: it has made no system calls of its own yet.

It is **not** reset in `exec()`. `exec` replaces the program but keeps the same process (same pid, same `struct proc`), so the calls made before `exec` were still made by this process. For example, `ps` shows about 3 calls: the child of `sh` calls `sbrk` (from `malloc` in `parsecmd`) and `exec` before `ps`'s own `main` runs `getpinfo`.

Locking: only the process itself increments `p->nsyscall` (in `syscall()`, while it is running), so the increment needs no lock. `getpinfo` reads it under `p->lock` along with `pid`, `state` and `name`. A concurrent increment on another CPU can make the value we read one behind, which is fine for a statistic.

### Design decision (1.2): `getpinfo` arguments

- `buf` is a **user** virtual address. The kernel cannot dereference it because the kernel runs on the kernel page table, so we use `copyout()`. `copyout()` walks the user page table and returns -1 if the address is not mapped, is above `MAXVA`, or is a read-only page.
- `p->lock` is held only while copying one process into a local `struct pinfo`, and is released **before** `copyout()`. (`copyout()` can call `vmfault` → `kalloc`; we must not hold a spinlock across that.)
- `max < 0` → -1. `max == 0` → 0 (nothing copied). Bad pointer → -1, no panic. These are tested by `user/pinfotest.c`.

---

## Notebook entry 1: Zain Aleem

**Trace 1: `read` from the shell** (`make qemu-gdb CPUS=1`, `break syscall`, then pressed a key at the `$` prompt)

```text
(gdb) bt
#0  syscall () at kernel/syscall.c:140
#1  0x00000000800027a2 in usertrap () at kernel/trap.c:68
#2  0x0000003ffffff09c in ?? ()

(gdb) p myproc()->name
-> "sh"

(gdb) p myproc()->trapframe->a7
-> 5 (SYS_read)

(gdb) p/x myproc()->trapframe->epc
-> 0xca4

(gdb) finish
-> back in usertrap () at kernel/trap.c:81

(gdb) p myproc()->trapframe->a0
-> 1 (one byte read)
```

**Trace 2 (my second syscall): `write` from init** (`break syscall if myproc()->trapframe->a7 == 16`)

```text
(gdb) bt
#0  syscall () at kernel/syscall.c:140
#1  0x00000000800027a2 in usertrap () at kernel/trap.c:68
#2  0x0000003ffffff09c in ?? ()

(gdb) p myproc()->name
-> "init"

(gdb) p myproc()->trapframe->a7
-> 16 (SYS_write)

(gdb) p/x myproc()->trapframe->epc
-> 0x398

(gdb) finish
-> back in usertrap () at kernel/trap.c:81

(gdb) p myproc()->trapframe->a0
-> 1 (one character written)
```

**What I learned from the traces**

- Frame #2 (`0x3ffffff09c`) is `uservec` in the trampoline page, mapped at `TRAMPOLINE` = `0x3ffffff000`. GDB shows `??` because the trampoline runs at a different address than where it was linked.
- `epc` already points 4 bytes past the `ecall` (at `0xca4` in sh, the `ret` after `ecall` at `0xca0`), because `usertrap()` adds 4 before calling `syscall()`.
- The return value is written in `syscall()` by `p->trapframe->a0 = syscalls[num]();`. On the way back, `userret` in `trampoline.S` loads the trapframe into the registers, so user code sees it in `a0`.
- `init`'s write returned 1 because the user-level `printf` calls `write` once per character.

**From `ecall` to the first line of `sys_getpinfo`, in my own words:**

1. The user program calls the `getpinfo()` wrapper, which loads the syscall number into register `a7` and executes `ecall`.
2. The `ecall` instruction causes a trap, transferring execution from user mode to kernel mode.
3. The CPU jumps to `uservec` in `trampoline.S`, which saves the user registers in the process's trapframe and switches to the kernel environment.
4. Execution continues in `usertrap()` in `kernel/trap.c`. It identifies the trap as a system call and advances the saved program counter past the `ecall` instruction.
5. `usertrap()` calls `syscall()` in `kernel/syscall.c`, which reads the syscall number from the saved `a7` register.
6. `syscall()` uses the syscall number to select the appropriate handler from the syscall dispatch table and calls `sys_getpinfo()`.

---

## Notebook entry 1: Saad Faheem

**Trace 1: `write` syscall from the shell**

```text
(gdb) bt
#0  syscall () at kernel/syscall.c:140
#1  0x000000008000271c in usertrap () at kernel/trap.c:68
#2  0x0000003ffffff09c in ?? ()

(gdb) p myproc()->name
$4 = "sh", '\000' <repeats 13 times>

(gdb) p myproc()->trapframe->a7
$5 = 16 (SYS_write)

(gdb) p/x myproc()->trapframe->epc
$6 = 0xca6

(gdb) finish
usertrap () at kernel/trap.c:81

(gdb) p myproc()->trapframe->a0
$7 = 2
```

**Trace 2 (my second syscall): `exec`**

```text
(gdb) bt
#0  syscall () at kernel/syscall.c:140
#1  0x000000008000271c in usertrap () at kernel/trap.c:68
#2  0x0000003ffffff09c in ?? ()

(gdb) p myproc()->name
$8 = "sh", '\000' <repeats 13 times>

(gdb) p myproc()->trapframe->a7
$9 = 7 (SYS_exec)

(gdb) p/x myproc()->trapframe->epc
$10 = 0xcbe

(gdb) finish
usertrap () at kernel/trap.c:81

(gdb) p myproc()->trapframe->a0
$11 = 1
```

**Trace 3: `getpinfo` from `ps`**

I used `make qemu-gdb CPUS=1`, set a conditional breakpoint at `syscall()` for syscall number 23, and ran `ps` in the xv6 shell.

```text
(gdb) bt
#0  syscall () at kernel/syscall.c:140
#1  0x000000008000272a in usertrap () at kernel/trap.c:68
#2  0x0000003ffffff09c in ?? ()

(gdb) p myproc()->name
$1 = "ps", '\000' <repeats 13 times>

(gdb) p myproc()->trapframe->a7
$2 = 23

(gdb) p/x myproc()->trapframe->epc
$3 = 0x4b4

(gdb) step
sys_getpinfo () at kernel/sysproc.c:123

(gdb) bt
#0  sys_getpinfo () at kernel/sysproc.c:123
#1  0x00000000800029ac in syscall () at kernel/syscall.c:154
#2  0x000000008000272a in usertrap () at kernel/trap.c:68
#3  0x0000003ffffff09c in ?? ()

(gdb) finish
Run till exit from #0  sys_getpinfo () at kernel/sysproc.c:123
0x00000000800029ac in syscall () at kernel/syscall.c:154
154     p->trapframe->a0 = syscalls[num]();
Value returned is $5 = 3

(gdb) next
usertrap () at kernel/trap.c:81

(gdb) p myproc()->trapframe->a0
$6 = 3
```

**What I learned from this trace**

- The process name was `ps`, which invoked `getpinfo`.
- Register `a7` contained `23`, the syscall number for `SYS_getpinfo`.
- The syscall dispatcher in `syscall()` called `sys_getpinfo()` in `kernel/sysproc.c`.
- `sys_getpinfo()` returned `3`, meaning three process records were copied.
- The return value was stored in the saved `a0` register and was available there when execution returned to `usertrap()`.

**Where the return value is written**

The return value is written into the saved `a0` register in `syscall()` using `p->trapframe->a0 = syscalls[num]();`. When execution returns to user mode, `userret` restores the registers, making the return value available in `a0`.

**From `ecall` to the first line of `sys_getpinfo`, in my own words:**

1. The user program calls the `getpinfo()` wrapper, which puts the syscall number into register `a7` and executes `ecall`.
2. The `ecall` instruction causes a trap, transferring execution from user mode to kernel mode.
3. The CPU jumps to `uservec` in `trampoline.S`, which saves the user registers in the process's trapframe and switches to the kernel environment.
4. Execution continues in `usertrap()` in `kernel/trap.c`. It recognizes the system call and advances the saved program counter past the `ecall` instruction.
5. `usertrap()` calls `syscall()` in `kernel/syscall.c`, which reads the syscall number from the saved `a7` register.
6. `syscall()` uses the syscall number to select the appropriate handler from the syscall dispatch table and calls `sys_getpinfo()`.

---

## Notebook entry 2 (Milestone 2, joint): Round-robin baseline

Setup: `schedtest` runs the workload for T = 100 ticks, then reads `getpinfo`.
Raw data: `data/baseline.csv`.

### Predictions and measurements

| Workload | CPUs | Prediction (rticks each) | Measured rticks | Measured nsched |
|---|---:|---|---|---|
| 3 × spin | 1 | 1/3 of 100 ≈ 33 each | 34, 34, 34 | 38, 35, 35 |
| 3 × spin | 3 | one CPU each ≈ 100 each | 99, 98, 99 / 100, 98, 99 | ≈ 100 each |
| 2 × spin + iobound | 1 | spins ≈ 50 each, iobound ≈ 0 | 50, 50, **0** | 50, 50, **50** |
| 2 × spin + iobound | 3 | spins ≈ 100 each, iobound ≈ 0, third CPU mostly idle | 100, 99, **0** | 101, 100, **103** |

Done-when check: with CPUS=1, each spin got 34/102 = 33.3% of the ticks.

### Spin processes

A spin process never sleeps, so it only leaves the CPU when the timer interrupt forces it
(`clockintr()` → `yield()` → RUNNABLE). That is why rticks ≈ nsched: every time it is
scheduled, it runs for a full tick. With 1 CPU the three spins take turns and each gets 1/3.
With 3 CPUs each spin has a CPU to itself, so each gets about 100 of 100 ticks.

### iobound, explained with `scheduler()`

`scheduler()` loops over `proc[]` in order. For each process it takes `p->lock`, and if the
process is RUNNABLE it sets it RUNNING and `swtch()`es to it. iobound runs a short burst, then
calls `pause(1)`, which `sleep()`s. It becomes SLEEPING and gives the CPU back before a timer
tick arrives, which is why its rticks stays at 0.

- **1 CPU:** one pass of the scheduler loop runs spin (1 full tick), the other spin (1 full
  tick), then iobound (a short burst). A pass takes about 2 ticks, so iobound is picked about
  once per 2 ticks: nsched ≈ 100 / 2 = 50.
- **3 CPUs:** the two spins occupy two CPUs. iobound runs on the third CPU every time it wakes
  (once per tick), so nsched ≈ 100. The spins gain nothing from iobound sleeping, because each
  already has a whole CPU. The third CPU is idle most of the time.

### Limitation

rticks only samples the running process when a timer tick fires. iobound ran 50–100 short
bursts but got 0 rticks, so rticks undercounts processes whose bursts are shorter than a tick.
Its real CPU use is not zero.

---

## Notebook entry 3 (Milestone 3, joint): Lottery scheduler

Build: `make clean`, then `make qemu SCHED=LOTTERY` (or `SCHED=RR`, the default). The Makefile
passes `-DSCHED_$(SCHED)`, and `scheduler()` in `kernel/proc.c` is selected with
`#ifdef SCHED_LOTTERY`. `make clean` is needed when switching, because `make` does not notice
the changed flag.

Random numbers: `kernel/rand.c` (xorshift, protected by its own spinlock `randlock`), seeded
with **31625, Saad Faheem's student ID**. The seed is fixed, so every boot draws the same
sequence and runs can be reproduced.

### Fairness Test

Ran `schedtest 500 10 30` using the lottery scheduler with `CPUS=1`.

| PID | Tickets | Runtime ticks | Scheduling decisions | CPU share |
|---|---:|---:|---:|---:|
| 4 | 10 | 127 | 128 | 25.4% |
| 5 | 30 | 373 | 377 | 74.6% |

The expected CPU shares were 25% and 75%, respectively. The measured results were very close to the expected proportions, demonstrating that the lottery scheduler distributes CPU time according to ticket ownership.

### Stress Tests

All four `usertests -q` configurations passed:

- Round-robin, CPUS=1
- Round-robin, CPUS=3
- Lottery, CPUS=1
- Lottery, CPUS=3

### Same workload under both policies (`schedtest 500 10 30`, CPUS=1)

| Policy | 10 tickets | 30 tickets |
|---|---|---|
| RR | 250 (50%) | 250 (50%) |
| LOTTERY | 128 (25.3%) | 377 (74.7%) |

Round-robin ignores tickets; lottery follows them.

### (a) Locking design

Each process's `p->lock` protects its `state` and `tickets`, so the scheduler reads both only
while holding that lock, and `settickets()` takes it when writing. The scheduler holds at most
one `p->lock` at a time. Pass 1 takes each lock in turn to add up the tickets of RUNNABLE
processes. `random()` is then called with no `p->lock` held (it takes only `randlock`), so the
two kinds of lock are never held together. Pass 2 takes each lock again and re-checks RUNNABLE,
because another CPU may have run, put to sleep or killed a process since pass 1. If no winner
is found, the scheduler draws again instead of running anything. The winner is set RUNNING
before its lock is released. Any other CPU must take the same lock to look at it, and then sees
RUNNING and skips it, so two CPUs can never run the same process. The lock is handed across
`swtch()`: the scheduler acquires it, and the process releases it on the other side (in
`yield()` after `sched()` returns, or in `forkret()` the first time). When the process gives up
the CPU, it re-acquires its own lock before `sched()`, and the scheduler releases it after
`swtch()` returns.

### (b) Bugs encountered

**Bug 1: `rand.c` did not compile.** While implementing the random number generator,
compilation failed with errors about unknown types such as `pagetable_t` and `pte_t`. Reading
the compiler errors showed that `kernel/rand.c` included `defs.h` without first including
`riscv.h`, so the types `defs.h` uses were not defined yet. Including `riscv.h` before `defs.h`
fixed it, and the kernel compiled and booted.

**Bug 2: "lottery" behaved like round-robin.**
- *Symptom:* with tickets 10 and 30, `schedtest 500 10 30` gave 250 / 250 although we had
  built with `SCHED=LOTTERY`. Earlier tests with equal tickets had looked correct, so we had not
  noticed.
- *How we found it:* `grep -n "SCHED" Makefile kernel/proc.c` showed `CFLAGS += -DSCHED=$(SCHED)`.
- *Cause:* that line defines a macro named `SCHED` with the value `LOTTERY`, but `proc.c` tests
  `#ifdef SCHED_LOTTERY`. That macro was never defined, so the `#else` (round-robin) branch was
  always compiled, with no error or warning.
- *Fix:* changed the line to `CFLAGS += -DSCHED_$(SCHED)` and rebuilt after `make clean`.
  The same test then gave 128 / 377 (25% / 75%).

Lesson: a test where every process has equal tickets cannot tell lottery from round-robin.

---

## Milestone 4 notes

### 4.1 Our ratio (led by Zain Aleem)

K = 71, the last two digits of **Zain Aleem's ID (31771)**.
Tickets: 10, 10 × (1 + 71 mod 4) = **40**, 10 × (2 + 71 mod 7) = **30**.
Expected shares: 10/80 = **12.5%**, 40/80 = **50%**, 30/80 = **37.5%**.

Method: `make clean`, `make qemu SCHED=LOTTERY CPUS=1`, then `schedtest T 10 40 30` for
T = 50, 200 and 1000 ticks, 3 trials each. All 9 runs were made in one boot. Because the seed is
fixed, rebooting between trials would have repeated the same random sequence and given identical
"trials". Commands were typed one at a time: pasting several at once garbled the shell input.

Raw data: `data/ratio.csv`. Plot: `plots/ratio.png` (made with `plot_ratio.py`).
Observed share = rticks / sum of the three rticks in that trial.
Error of a trial = mean over the three processes of |observed − expected|.

| T (ticks) | 10 tickets (12.5%) | 40 tickets (50%) | 30 tickets (37.5%) | Mean error (pct. points) |
|---:|---|---|---|---:|
| 50 | 11.3, 22.0, 10.7 | 45.3, 50.0, 64.3 | 43.4, 28.0, 25.0 | 6.6 |
| 200 | 15.6, 15.3, 13.6 | 53.3, 50.0, 49.0 | 31.1, 34.7, 37.4 | 2.3 |
| 1000 | 13.4, 10.6, 11.3 | 49.0, 54.3, 51.5 | 37.6, 35.1, 37.2 | 1.5 |

The error shrinks as runs get longer. Each tick is one lottery draw, so over N draws the random
error of a share p is about √(p(1 − p) / N). For the 50% process that predicts about 7 points
at N = 50 and about 1.6 points at N = 1000, close to what we measured (6.6 and 1.5). Lottery is
proportional on average, but over short intervals luck dominates: halving the error needs 4×
the run length.

First attempt: our first set of runs gave exactly equal shares (17/17/17, 67/67/67,
334/334/334). The kernel had been built without `SCHED=LOTTERY` taking effect. We rebuilt with
`make clean` and `make qemu SCHED=LOTTERY CPUS=1`, checked that the compile line showed
`-DSCHED_LOTTERY`, and repeated all runs.

### 4.2 and 4.3

See the report: section 2 for our CPUS=3 experiment (4.2 b), section 4 for the AI check (4.3).