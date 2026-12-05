# linux-sysmon

A command-line **Linux system and process monitor written in C**. It reports system information, CPU usage, memory usage and running processes, with filtering by name, state, user and memory.

`linux-sysmon` is a **user-space** program. It gets its data the same way `ps`, `top` and `free` do: through system calls and the text files the kernel exposes under `/proc`. It does not add or change any kernel code.

> **Dedication**
> This project is dedicated to **Neil Sir**, who taught me microcontroller programming, Linux device drivers and operating system fundamentals during my PG-DESD course. It was completed on his last day of teaching, as a thank-you for everything he taught us.

---

## Features (v1)

| Command | What it shows |
|---|---|
| `./sysmon info` | Hostname, kernel version, architecture, uptime, load average, task count |
| `./sysmon mem` | Total, used, available and free memory, buffers + cache, swap |
| `./sysmon cpu` | Number of online CPUs and CPU usage measured over 1 second |
| `./sysmon ps` | Every process: PID, PPID, state, UID, RSS, VSZ, threads, name |
| `./sysmon ps --name bash` | Only processes whose name contains `bash` |
| `./sysmon ps --state R` | Only processes in a given state (R, S, D, Z, T, I) |
| `./sysmon ps --user 1000` | Only processes owned by a given UID |
| `./sysmon ps --min-rss 50000` | Only processes using at least 50 000 KB of physical memory |
| `./sysmon ps --sort-mem` | Sort by memory use, largest first |
| `./sysmon pid 1234` | Detailed information about one process |

Filters can be combined, for example `./sysmon ps --user 1000 --state S --sort-mem`.

## Demo (real output from my machine)

Tested on WSL2, Linux kernel `6.18.33.2-microsoft-standard-WSL2`, 12 CPUs, 3.5 GB RAM.

```
$ ./sysmon info
Hostname     : Mangesh-PC
Kernel       : 6.18.33.2-microsoft-standard-WSL2 (x86_64)
Uptime       : 0 days 13 h 1 min
Load average : 0.20 0.10 0.03 (1, 5, 15 min)
Tasks        : 1 running / 461 total

$ ./sysmon mem
Total        :     3582 MB
Used         :     1397 MB (39.0%)
Available    :     2185 MB
Free         :     1892 MB
Buffers+Cache:      359 MB
Swap used    :        0 MB of 1024 MB

$ ./sysmon ps --name bash
    PID    PPID S     UID    RSS(KB)    VSZ(KB)  THR  NAME
    393     322 S    1000       5476       6136    1  bash
    789     576 S    1000       5756       6396    1  bash

2 of 51 processes shown
```

## Architecture

```
+--------------------------------------------------------------+
| main.c      command-line parsing and dispatch, all printing  |
+--------------------------------------------------------------+
| sysinfo.c | mem.c | cpu.c | proc.c | filter.c                 |  feature modules
+--------------------------------------------------------------+
| util.c      read_file(): safe, complete read of a /proc file |  shared helper
+--------------------------------------------------------------+
| system calls: open, read, close, opendir/readdir, uname      |
+--------------------------------------------------------------+
| Linux kernel  ->  /proc/uptime, /proc/loadavg, /proc/meminfo, |
|                   /proc/stat, /proc/[pid]/stat, /proc/[pid]/status |
+--------------------------------------------------------------+
```

Each feature module fills a C struct (`struct sys_info`, `struct mem_info`, `struct cpu_times`, `struct proc_info`) and never decides how to display it. That keeps the data logic reusable for the planned report and multithreaded modes.

| Module | Data source | Key calls |
|---|---|---|
| `util` | any `/proc` file | `open`, `read` (loop for short reads, retry on `EINTR`), `close` |
| `sysinfo` | `uname()`, `/proc/uptime`, `/proc/loadavg` | `uname`, `sscanf` |
| `mem` | `/proc/meminfo` | `strtok_r`, `sscanf` |
| `cpu` | `/proc/stat` (read twice, 1 s apart) | `sscanf`, `sleep` |
| `proc` | `/proc`, `/proc/[pid]/stat`, `/proc/[pid]/status` | `opendir`, `readdir`, `closedir`, `malloc`/`realloc`/`free` |
| `filter` | structs already in memory | no system calls |

## Project structure

```
linux-sysmon/
├── Makefile
├── README.md
├── include/        cpu.h  filter.h  mem.h  proc.h  sysinfo.h  util.h
├── src/            cpu.c  filter.c  main.c  mem.c  proc.c  sysinfo.c  util.c
└── tests/
    └── results_v1.txt   real output of the v1 test run
```

## Build and run

Requirements: Linux (or WSL2), `gcc`, `make`. No external libraries.

```bash
git clone https://github.com/mangesh099/linux-sysmon.git
cd linux-sysmon
make
./sysmon info
```

`make clean` removes the build output. The Makefile compiles each `src/*.c` into its own object file in `build/`, so only changed files are recompiled. It also tracks header dependencies automatically (`-MMD -MP`).

## How it works

- **Processes are directories.** Every running process has a folder `/proc/<PID>`. `proc.c` walks `/proc` with `readdir()` and keeps only names made of digits.
- **CPU usage needs two samples.** `/proc/stat` holds tick counters that only grow from boot. Usage is `Δbusy / Δtotal` between two readings taken 1 second apart. A single reading would only give the average since boot.
- **Used memory = MemTotal − MemAvailable.** Linux uses spare RAM as page cache, so "free" memory looks small. `MemAvailable` is the kernel's estimate of what programs can actually get.
- **Safe parsing of `/proc/[pid]/stat`.** A process name can contain spaces and brackets, so the name is taken up to the **last** `)`.
- **Race conditions are expected.** A process can exit between `readdir()` and opening its files. That is treated as normal and the process is skipped, not reported as an error.
- **Error handling.** Every system call is checked. `read_file()` loops on short reads, retries on `EINTR` and preserves `errno` across `close()`. Numbers given on the command line are validated with `strtol`.

## Test results (v1)

All tests were run on the machine described above. The full output is in [`tests/results_v1.txt`](tests/results_v1.txt).

| # | Scenario | Command | Result |
|---|---|---|---|
| 1 | Clean build | `make clean && make` | Pass, 0 warnings with `-Wall -Wextra` |
| 2 | System info | `./sysmon info` | Pass |
| 3 | Memory usage | `./sysmon mem` | Pass |
| 4 | CPU usage | `./sysmon cpu` | Pass, 12 CPUs, 0.3% on an idle system |
| 5 | List and sort by memory | `./sysmon ps --sort-mem` | Pass |
| 6 | Filter by name | `./sysmon ps --name bash` | Pass, 2 of 51 shown |
| 7 | Single process | `./sysmon pid 1` | Pass, shows `systemd` |
| 8 | Invalid PID | `./sysmon pid 999999` | Pass, prints `No process with PID 999999` |
| 9 | Non-numeric PID | `./sysmon pid abc` | Pass, prints `pid: give a positive number` |
| 10 | Unknown option | `./sysmon ps --bogus` | Pass, prints an error and usage |

## Linux and C concepts used

System calls vs library functions · file descriptors · the `/proc` virtual filesystem · process states (R, S, D, Z, T, I) · RSS vs VSZ · CPU time accounting in ticks · `errno` and error handling · short reads and `EINTR` · dynamic arrays with `malloc`/`realloc`/`free` · `qsort` with a comparator · structs and modular design with header files · Makefiles and separate compilation.

## Roadmap (v2, in progress)

- [ ] `sysmon run -- <cmd>`: start and monitor a child process with `fork()`, `execvp()` and `waitpid()`
- [ ] `sysmon watch <PID>...`: detect process termination
- [ ] Live refresh mode with clean Ctrl+C shutdown (`sigaction`)
- [ ] Periodic reports to a log file
- [ ] Multithreaded sampling with pthreads, mutex and condition variable
- [ ] IPC: a small control client talking to the monitor over a FIFO
- [ ] Test scripts for high memory use, permission errors and many short-lived processes
- [ ] Valgrind and AddressSanitizer checks in the Makefile

## Limitations

- Linux only, because it depends on `/proc`.
- Process names come from `/proc/[pid]/stat`, which the kernel limits to 15 characters.
- Information about other users' processes can be restricted by permissions; such processes are skipped.
- CPU usage is for all CPUs combined, measured over 1 second.

## Author

**Mangesh Gaikwad**, CDAC PG-DESD student
[LinkedIn](https://www.linkedin.com/in/mangesh-gaikwad-40811a249/) · [GitHub](https://github.com/mangesh099)

Learning support: I used Claude (Anthropic) as a tutor and code reviewer while building this project.
