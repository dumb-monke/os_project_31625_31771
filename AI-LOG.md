## 2026-12-07 [Zain Aleem] Milestone 1, task 1.2 , 1.4 + pinfotest
Tool:     claude
Asked:    explain how to trace and use GDB
Got:      commands to use GDB
Verified: yes - the commands and trace worked correctly
Used:     completed the trace


## 2026-12-07 [Zain Aleem] Milestone 1, task 1.2 , 1.4 + pinfotest
Tool:     claude
Asked:    where should I incrememnt rticks and nsched
Got:      locations in the file + explanation 
Verified: yes - the counts increment correctly
Used:     implemented the lines.

## 2026-12-07 [Zain Aleem] Milestone 1, task 1.2 , 1.4 + pinfotest
Tool:     claude
Asked:    where should I incrememnt rticks and nsched
Got:      locations in the file + explanation 
Verified: yes - the counts increment correctly
Used:     implemented the lines.


## 2026-12-08 [Zain Aleem] Milestone 2, task 2.1 , 2.2
Tool:     claude
Asked:    explain what is spin and iobound
Got:      explanation on what spin and iobound is 
Verified: yes - the concept helped write their codes
Used:     implemented the lines.

## 2026-12-12 [Zain Aleem] Milestone 3, task 3.3 
Tool:     claude
Asked:    what is the error in settickets
Got:      explanation on using locks before changing p->tickets 
Verified: yes - the code worked fine 
Used:     implemented the lines.


## 2026-12-12 [Zain Aleem] Milestone 3, task 3.3
Tool:     claude
Asked:    how to switch to lottery scheduler at make qemu
Got:      explanation on what changes to do in the makefile and the #ifdef and #else commands
Verified: yes - make qemu compiled correctly
Used:     implemented the lines.


## 2026-12-12 [Zain Aleem] Milestone 3, task 3.3
Tool:     claude
Asked:    why is qemu not compiling
Got:      helped find -DSCHED= vs -DSCHED_ (makefile typo) 
Verified: yes - make qemu compiled correctly
Used:     implemented the lines.


## 2026-12-14 [Zain Aleem] Milestone 4, task 4.1
Tool:     claude
Asked:    write code to compile and plot the graph from the CSV file
Got:      python file to compile the graph and png 
Verified: yes - got the graph correctly
Used:     wrote the code


# AI Log

## 2026-12-14 [ChatGPT] Milestone 1, Task 1.3
Tool:     ChatGPT  
Asked:    explain how to write user/ps.c to call getpinfo and display process information in a table  
Got:      explanation of how the user program calls the getpinfo system call, receives process information, and prints the results  
Verified: yes - tested ps and checked the displayed process information  
Used:     implemented and tested the ps user program  

## 2026-12-14 [ChatGPT] Milestone 1, Task 1.4
Tool:     ChatGPT  
Asked:    explain how to add a per-process nsyscall counter, where to increment it, and where it should be reset  
Got:      explanation of where the system call counter should be incremented, how it tracks calls made by each process, and where the counter should be reset  
Verified: yes - checked the implementation and observed the counter values  
Used:     implemented the nsyscall counter and displayed it through ps  

## 2026-12-14 [ChatGPT] Milestone 2, Task 2.3
Tool:     ChatGPT  
Asked:    explain how to write user/schedtest.c to create workload children, wait for T ticks, retrieve process information, and print CSV output  
Got:      explanation of the workload creation, process monitoring using getpinfo, CSV formatting, and killing and reaping child processes  
Verified: yes - ran schedtest and checked the CSV-style output  
Used:     implemented and tested the schedtest program  

## 2026-12-14 [ChatGPT] Milestone 2, Task 2.4
Tool:     ChatGPT  
Asked:    explain how to measure CPU shares using round-robin scheduling with spin and iobound workloads under CPUS=1 and CPUS=3  
Got:      explanation of spin and iobound behavior and how to interpret the scheduling statistics  
Verified: yes - ran schedtest with different workloads and CPU configurations  
Used:     used the test results to examine baseline CPU shares  

## 2026-12-12 [ChatGPT] Milestone 3, Task 3.4
Tool:     ChatGPT  
Asked:    explain how to run usertests -q under both round-robin and lottery scheduling policies with CPUS=1 and CPUS=3  
Got:      explanation of scheduler configuration, Makefile changes, and how to switch between scheduling policies; also helped identify a Makefile typo involving -DSCHED= versus -DSCHED_  
Verified: yes - corrected the typo and successfully compiled the scheduler configurations; RR testing with CPUS=1 passed usertests -q  
Used:     configured and tested the scheduler policies  

## 2026-12-14 [ChatGPT] Milestone 4, Task 4.2b
Tool:     ChatGPT  
Asked:    write Python code to process the CSV results and generate graphs for comparing CPU shares under CPUS=3  
Got:      Python script to read the CSV file, process the scheduling results, and generate a graph as a PNG image  
Verified: yes - generated the graph successfully  
Used:     used the script to visualize and compare the scheduling results  

## 2026-12-14 [ChatGPT] Milestone 4, Task 4.4
Tool:     ChatGPT  
Asked:    help complete the xv6 scheduler project report described in Section 9 using the provided report materials  
Got:      assistance organizing the report, explaining the experimental results, and comparing AI-generated explanations with the actual xv6 implementation  
Verified: yes - reviewed the report against the provided project materials  
Used:     used the assistance to prepare the final report


