// Process information record returned by the getpinfo() system call.
// Shared by the kernel (kernel/proc.c) and user programs (user/ps.c),
// so it uses only plain C types and includes nothing.
#ifndef PINFO_H
#define PINFO_H

#define PINFO_NAMELEN 16 // same size as proc.name in kernel/proc.h

struct pinfo {
  int pid;                   // process ID
  int state;                 // enum procstate value (UNUSED, USED, SLEEPING, ...)
  char name[PINFO_NAMELEN];  // process name, nul-terminated
  int nsyscall;              // system calls made since this process was created
  int rticks;
  int nsched;
  int tickets;               //lottery tickets, 1..1000 (3.1)
};

#endif
