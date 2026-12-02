*This project has been created as part of the 42 curriculum by valmoral.*

# Codexion

## Description

Codexion is a C simulation of coders sharing USB dongles around a circular table. Each coder runs in a POSIX thread and needs both adjacent dongles to compile. After compiling, the coder returns the dongles, debugs, refactors, and requests them again. Each returned dongle has a cooldown before it can be reused.

The project explores how to share resources safely and schedule competing requests with FIFO or Earliest Deadline First (EDF). A separate monitor ends the simulation when a coder burns out or all coders reach their compilation quota.

## Instructions

Build from the repository root in a POSIX environment with `cc`, `make`, and POSIX threads.

```sh
make
./codexion number_of_coders time_to_burnout time_to_compile time_to_debug time_to_refactor number_of_compiles_required dongle_cooldown scheduler
```

| Argument | Meaning |
| --- | --- |
| `number_of_coders` | Number of coders and dongles. |
| `time_to_burnout` | Maximum time in milliseconds to start compiling, measured from the start of the last compilation or from the start of the simulation. |
| `time_to_compile` | Time in milliseconds spent compiling while holding both dongles. |
| `time_to_debug` | Time in milliseconds spent debugging. |
| `time_to_refactor` | Time in milliseconds spent refactoring. |
| `number_of_compiles_required` | Number of completed compilations required per coder. |
| `dongle_cooldown` | Time in milliseconds between releasing a dongle and making it available again. |
| `scheduler` | `fifo` serves requests in arrival order. `edf` prioritizes the nearest burnout deadline. |

Use positive integers for the first six arguments and a nonnegative integer for the cooldown.

```sh
./codexion 6 1000 60 60 60 3 60 fifo
./codexion 5 650 100 60 60 3 60 edf
./codexion 1 90 60 60 60 2 60 fifo
```

The first two runs exercise quota completion with FIFO and EDF. In the last run, the single coder takes the only dongle and burns out because compilation requires two.

`make clean` removes object files. `make fclean` also removes the executable. `make re` rebuilds from scratch.

## Resources

- Detailed walkthrough of the project and its implementation. [Codexion project guide](https://valmoral-42.github.io/codexion/)
- POSIX reference for mutex locking and unlocking. [POSIX Programmer's Manual](https://man7.org/linux/man-pages/man3/pthread_mutex_lock.3p.html)
- POSIX reference for condition variable broadcasts. [POSIX Programmer's Manual](https://man7.org/linux/man-pages/man3/pthread_cond_broadcast.3p.html)
- Definition and array representation of a binary heap. [NIST Dictionary of Algorithms and Data Structures](https://xlinux.nist.gov/dads/HTML/binaryheap.html)
- Overview of Earliest Deadline First scheduling. [Linux kernel documentation](https://docs.kernel.org/scheduler/sched-deadline.html)

AI was used to review the subject against the code, help refine argument validation in `parser.c`, draft targeted fixes for startup cleanup and monitor shutdown, and test the EDF startup spacing in `scheduler.c`. It also helped create test cases for cooldown, burnout timing, and allocation and thread creation failures, and draft this README.

## Blocking cases handled

- **Deadlock prevention** relies on locking the two dongle mutexes in increasing ID order, which breaks Coffman's circular-wait condition. A coder claims both dongles together and releases both mutexes between retries, so a failed claim leaves no dongle reserved.
- **Starvation prevention** relies on each dongle's priority queue, implemented as a binary min-heap. FIFO uses arrival time. EDF uses `last_compile_start + time_to_burnout` and breaks equal deadlines by arrival time, then by lower coder ID. The first EDF requests are staggered to spread demand around the ring.
- **Cooldown** is enforced by comparing the current time with each dongle's release time plus its cooldown before allowing a claim.
- **Burnout detection** runs in a separate monitor. The monitor pauses for about one millisecond between checks and compares each active coder's deadline with the current time. Coders who have reached their quota leave the competition for dongles.
- **Log serialization** uses a shared mutex to keep status lines intact, including the final burnout message.

## Thread synchronization mechanisms

Each dongle has a `pthread_mutex_t` protecting its availability, release timestamp, and request heap. For example, a coder locks both adjacent dongles before checking the two heap roots and claiming the pair. Two neighboring coders therefore cannot both claim the same dongle.

A separate mutex per coder protects the start timestamp and completed compilation count. The coder updates these fields under the same mutex the monitor uses to read them, so the monitor can check the quota and deadline safely. A shared `stop_mutex` protects the stop flag. Coders check it while retrying dongle requests and during phase waits. A separate `print_mutex` serializes calls that print state changes.

Each dongle also has a `pthread_cond_t`. Dongle release and simulation shutdown call `pthread_cond_broadcast`. Workers retry pair acquisition through short polling waits with the dongle mutexes released. The main thread joins the monitor and the coder threads with `pthread_join` before freeing their shared resources.
