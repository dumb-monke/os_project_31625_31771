# Lab notebook: Who Gets the CPU?

**Team:** Zain Aleem (31771), Saad Faheem (31625) 
**Help from outside the team:** none

---

## Milestone 1

### Who led what

| Task | Responsibility |
|---|---|
| 1.1 GDB tracing | Each member individually |
| 1.1 Second syscall | Zain: `write`; Saad: `exec` |
| 1.2 `getpinfo` | Zain Aleem |
| 1.3 `ps` | Saad Faheem |
| 1.4 `nsyscall` | Saad Faheem |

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

## Notebook entry 2: Saad Faheem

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


milestone 2 entry

## Milestone 2.4 — Round-Robin Baseline

### Predictions and Measurements

| Workload | CPUs | Prediction | Actual RTICKS |
|---|---:|---|---|
| Three spin | 1 | Each process gets approximately one-third of CPU time | 34, 34, 34 |
| Three spin | 3 | All three processes get approximately equal runtime | 99, 98, 99 (run 1); 100, 98, 99 (run 2) |
| Two spin + one iobound | 1 | Spin processes get most CPU time; iobound gets very little | 50, 50, 0 |
| Two spin + one iobound | 3 | Spin processes get most CPU time; iobound gets very little | 100, 99, 0 |

The raw measurements, including PIDs and scheduling counts, are saved in `data/baseline.csv`.

### Explanation of Results

**Three spin processes:**

The three spin processes continuously remain runnable because they never sleep or voluntarily give up the CPU. The round-robin scheduler repeatedly selects runnable processes, so they receive approximately equal CPU time.

With one CPU, their runtime ticks were 34 each. With three CPUs, their runtime ticks were also nearly equal, but the total runtime ticks increased because multiple CPUs could execute processes concurrently.

**Mixed workload:**

The two spin processes received 50 runtime ticks each with one CPU and approximately 100 each with three CPUs. The iobound process received zero runtime ticks in both tests.

To understand this, consider what `scheduler()` actually does:

1. It loops through the process table.
2. It acquires a process's lock.
3. It checks whether the process state is `RUNNABLE`.
4. If runnable, it marks the process as `RUNNING` and switches to it using `swtch()`.
5. When that process yields, sleeps, or exits, execution returns to the scheduler, which continues scanning the process table.

The iobound process performs a short computation and then calls `pause(1)`. This puts it to sleep, changing its state so it is no longer `RUNNABLE`. The scheduler skips sleeping processes and selects another runnable process.

This explains why the iobound process can have a high `nsched` count but zero `rticks`: it is selected frequently, but its short execution bursts finish before a timer tick is recorded while it is running.

### Conclusion

The unchanged round-robin scheduler gives continuously runnable CPU-bound processes approximately equal runtime. I/O-bound processes spend much of their time sleeping, allowing CPU-bound processes to use more of the available CPU time. The experiment also demonstrates that scheduling frequency (`nsched`) and runtime (`rticks`) measure different things.


milestone 3 entry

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

### (a) Locking Design

The lottery scheduler uses each process's `p->lock` to protect its state and ticket count. During the first pass, it acquires each process lock to check whether the process is RUNNABLE and to calculate the total number of tickets. During the second pass, it acquires the process lock again and rechecks the process state because another CPU might have changed it. Once a winning process is found, the scheduler changes its state to RUNNING while still holding its lock. This prevents another CPU from selecting the same process because that CPU must acquire the same lock and will see that the process is no longer RUNNABLE. The selected process keeps the lock across the context switch, and the scheduler releases it after the process switches back.

### (b) Bug Encountered

While implementing the random-number generator, compilation initially failed with errors about unknown types such as `pagetable_t` and `pte_t`. I examined the compiler errors and found that `kernel/rand.c` included `defs.h` without first including `riscv.h`. The definitions required by `defs.h` were therefore unavailable when it was processed. I fixed the issue by including `riscv.h` before `defs.h`. After this change, the kernel compiled and booted successfully.
