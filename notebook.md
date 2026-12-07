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


