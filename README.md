# Operating Systems Concepts in C

An operating system is the layer that turns one CPU, some memory and a disk into something many programs can share safely. It decides who runs next, keeps processes from trampling each other's memory, and gives them ways to talk and to wait for each other.

This repository makes those ideas concrete. Half of it uses **real Linux system calls** (`fork`, `exec`, `pipe`, `mmap`, `pthread`, signals) so you can watch the kernel do the work. The other half **simulates the algorithms** the kernel runs internally (CPU scheduling, deadlock avoidance, page replacement, disk scheduling) and prints the same tables and Gantt charts you'd draw by hand in an exam.

It ends with **mysh**, a small working shell that ties processes, pipes, redirection and signals together.

## What's inside

| # | Topic | Programs | Key ideas |
|---|-------|----------|-----------|
| 01 | **Processes** | [fork_basics](01-processes/fork_basics.c), [exec_and_wait](01-processes/exec_and_wait.c), [zombie_and_orphan](01-processes/zombie_and_orphan.c) | `fork()` return values, separate address spaces, 2ⁿ processes, `exec` family, exit status vs. signals, zombies seen live in `/proc`, orphan adoption |
| 02 | **Inter-process communication** | [pipes](02-ipc/pipes.c), [pipeline_with_dup2](02-ipc/pipeline_with_dup2.c), [shared_memory](02-ipc/shared_memory.c) | Two-way pipes, end-of-file semantics, rebuilding `ls \| grep \| head` with `dup2`, POSIX shared memory with a process-shared semaphore |
| 03 | **Threads** | [thread_basics](03-threads/thread_basics.c) | `pthread_create`/`join`, passing arguments and returning results, shared heap vs. private stacks, measured parallel speed-up |
| 04 | **Synchronization** | [race_condition](04-synchronization/race_condition.c), [producer_consumer](04-synchronization/producer_consumer.c), [dining_philosophers](04-synchronization/dining_philosophers.c), [readers_writers](04-synchronization/readers_writers.c) | Lost updates you can see, mutex vs. atomic fixes, bounded buffer with counting semaphores, deadlock-free philosophers, readers-writers |
| 05 | **CPU scheduling** | [cpu_scheduling](05-cpu-scheduling/cpu_scheduling.c) | FCFS, SJF, SRTF, Priority and Round Robin on one workload, with Gantt charts and turnaround/waiting times |
| 06 | **Deadlocks** | [bankers_algorithm](06-deadlocks/bankers_algorithm.c), [deadlock_demo](06-deadlocks/deadlock_demo.c) | Safety and resource-request algorithms; a real two-thread deadlock, detected with timeouts and prevented by lock ordering |
| 07 | **Memory management** | [page_replacement](07-memory-management/page_replacement.c), [memory_allocation](07-memory-management/memory_allocation.c), [paging_and_tlb](07-memory-management/paging_and_tlb.c) | FIFO / LRU / Optimal step by step, Belady's anomaly, first/best/worst fit and external fragmentation, address translation with a TLB and effective access time |
| 08 | **Disk scheduling** | [disk_scheduling](08-disk-scheduling/disk_scheduling.c) | FCFS, SSTF, SCAN, C-SCAN, LOOK and C-LOOK with full head paths and total seek distance |
| 09 | **Signals** | [signals](09-signals/signals.c) | `sigaction` handlers, async-signal safety, `sigsuspend` without lost wake-ups, `alarm`, ignoring and default actions |
| 10 | **Mini shell** | [mini_shell](10-mini-shell/mini_shell.c) | A working shell: built-ins, `<` `>` `>>` redirection, a pipe, background jobs with `&`, history, and reaping finished jobs |

## Try the shell

```
$ ./build/10-mini-shell/mini_shell
mysh:/home/you$ echo first line > notes.txt
mysh:/home/you$ cat notes.txt | wc -l
1
mysh:/home/you$ sleep 2 &
[background] 4127
mysh:/home/you$ history
```

## Running the code

The process, IPC, thread and signal programs use POSIX APIs, so they need **Linux**, **macOS** (most of it), or **WSL on Windows**. The algorithm simulations (05 to 08) are plain C and build anywhere.

```bash
git clone https://github.com/BigB-904/operating-systems-c.git
cd operating-systems-c
make                                         # builds every program into build/
./build/05-cpu-scheduling/cpu_scheduling     # run one
```

Compile a single file:

```bash
gcc -std=c11 -Wall 04-synchronization/producer_consumer.c -o producer_consumer -pthread
```

Every program builds cleanly with `-Wall -Wextra -pedantic`. Programs that use threads or timing print slightly different output on each run. That is the point: it is concurrency happening for real.

## Things worth trying

- Run `race_condition` a few times and watch the lost-update count change.
- In `dining_philosophers`, make everyone pick up the left fork first and see it hang.
- Change the time quantum in `cpu_scheduling` from 3 to 1 or 10 and compare the averages.
- Give `page_replacement` your own reference string from a past paper and check your hand-worked answer.
- Add multi-stage pipes (`a | b | c`) or `Ctrl+Z` job control to `mysh`.

## References

- Silberschatz, Galvin & Gagne, *Operating System Concepts*
- Andrew S. Tanenbaum, *Modern Operating Systems*
- Remzi & Andrea Arpaci-Dusseau, [*Operating Systems: Three Easy Pieces*](https://pages.cs.wisc.edu/~remzi/OSTEP/) (free online)
- `man 2 fork`, `man 7 signal`, `man 7 pthreads`, `man 7 shm_overview`

## License

[MIT](LICENSE)
