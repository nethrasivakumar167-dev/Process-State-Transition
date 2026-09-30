# Process State Transition Simulator

An Operating Systems mini-project in C++17 that simulates the complete life cycle of
processes, enforces the valid process state transitions of a real kernel, and compares
four classic CPU scheduling algorithms.

---

## Problem Statement

In an operating system a process never jumps arbitrarily between states. The kernel
allows only a fixed set of transitions (for example a brand new process can never go
straight to RUNNING, and a terminated process can never come back). Students usually
see this only as a static textbook diagram. This project turns the diagram into a
working, validated simulator that can be explored interactively.

## Objective

- Model the five-state process life cycle: **NEW → READY → RUNNING → WAITING → READY → RUNNING → TERMINATED**
- Enforce valid transitions and reject invalid ones with a clear explanation
- Record a complete transition history for every process
- Drive the same state machine from CPU scheduling algorithms
- Compute and display standard scheduling performance metrics
- Never crash on bad user input

---

## Features

| # | Feature |
|---|---------|
| 1 | Create processes with unique PID, name, priority, arrival time and CPU burst |
| 2 | Formatted table of all processes with live state and transition count |
| 3 | Manual state transitions through a validating transition engine |
| 4 | Detailed per-process view including its own transition history |
| 5 | Four CPU schedulers: FCFS, SJF, Round Robin, Priority |
| 6 | Terminal Gantt chart (every time slice shown for Round Robin) |
| 7 | Global transition history log |
| 8 | Performance dashboard: waiting, turnaround, response, CPU utilization, throughput |
| 9 | Automatic clock-driven simulation with I/O bursts, status panel and ready queue |
| 10 | ASCII process state diagram |
| 11 | Reset simulation |

## Operating System Concepts Demonstrated

- Process Control Block (PCB) and process metadata
- The five-state process model and its legal transition table
- Long-term scheduler (admission: NEW → READY) vs. short-term scheduler (dispatch: READY → RUNNING)
- Context switching and preemption (RUNNING → READY on quantum expiry)
- I/O blocking and wake-up (RUNNING → WAITING → READY)
- Ready queue management (FIFO queue, priority ordering, round-robin rotation)
- CPU scheduling algorithms and their trade-offs
- Performance metrics: waiting, turnaround and response time, CPU utilization, throughput
- CPU idle time when no process is ready

---

## Process States

| State | Meaning |
|-------|---------|
| **NEW** | The process has been created but not yet admitted to the ready queue. |
| **READY** | The process is in memory, waiting for the CPU. |
| **RUNNING** | The process is currently executing on the CPU. |
| **WAITING** | The process is blocked on an I/O operation or an event. |
| **TERMINATED** | The process has finished; this is a final state. |

### Valid transitions

| From | To | Cause |
|------|----|-------|
| NEW | READY | Process admitted |
| READY | RUNNING | CPU allocated (dispatch) |
| RUNNING | READY | CPU preemption / quantum expired |
| RUNNING | WAITING | I/O request |
| WAITING | READY | I/O completed |
| RUNNING | TERMINATED | Process completed |

Every other transition is rejected, for example:

```
  [INVALID TRANSITION] PID 101: NEW -> RUNNING
  Reason: the OS state model does not allow this move.

  [INVALID TRANSITION] PID 101: TERMINATED -> READY
  Reason: TERMINATED is a final state; the process no longer exists.
```

### State transition diagram

```text
                  +---------+
                  |   NEW   |
                  +----+----+
                       | admitted
                       v
                  +---------+
        +---------|  READY  |<------------------+
        |         +----+----+                   |
        |              | dispatch (scheduler)   | I/O completed
 preempt|              v                        |
        |         +---------+                   |
        +---------| RUNNING |                   |
                  +--+---+--+                   |
          I/O request |   | exit                |
                      |   +-----------+         |
                      v               v         |
                +---------+     +------------+  |
                | WAITING |     | TERMINATED |  |
                +----+----+     +------------+  |
                     |                          |
                     +--------------------------+
```

---

## Scheduling Algorithms

| Algorithm | Behaviour | Notes |
|-----------|-----------|-------|
| **FCFS** | Non-preemptive, earliest arrival first | Simple, can suffer the convoy effect |
| **SJF** | Non-preemptive, shortest CPU burst first | Optimal average waiting time, may starve long jobs |
| **Round Robin** | Preemptive, fixed time quantum entered by the user | Fair, good response time, more context switches |
| **Priority** | Non-preemptive, by priority number; the user chooses whether a smaller or a larger number means higher priority | Can starve low priority processes |

Scheduling always runs on **copies** of the process list, so switching between
algorithms never corrupts the original data. Each algorithm drives the same
`StateManager`, so the schedule and the state machine always agree.

---

## Project Structure

```
os-simulator/
├── Process.h / Process.cpp          # PCB: identity, timings, statistics
├── StateManager.h / .cpp            # transition validation, application, history
├── Scheduler.h / .cpp               # FCFS, SJF, Round Robin, Priority + Gantt chart
├── Statistics.h / .cpp              # averages, CPU utilization, throughput, dashboard
├── Simulation.h / .cpp              # automatic clock-driven simulation, panels, diagram
├── main.cpp                         # menu, input validation, application shell
├── Makefile
└── README.md
```

---

## How to Compile

With make:

```bash
cd os-simulator
make
```

Or directly with any standard C++17 compiler:

```bash
g++ -std=c++17 -Wall -Wextra -O2 main.cpp Process.cpp StateManager.cpp \
    Scheduler.cpp Statistics.cpp Simulation.cpp -o simulator
```

On Windows with MinGW use the same command and `-o simulator.exe`.

## How to Run

```bash
./simulator        # or: make run
```

No external libraries are required — only the C++ standard library.

---

## Sample Input / Output

Create three processes (menu option 1):

```
PID 1  P1  priority 2  arrival 0  burst 5
PID 2  P2  priority 1  arrival 1  burst 3
PID 3  P3  priority 3  arrival 2  burst 4
```

Run Round Robin with quantum 2 (menu option 5 → 3):

```
  PID   NAME    ARRIVAL  BURST  PRIORITY  COMPLETION  WAITING  TURNAROUND  RESPONSE
  ---------------------------------------------------------------------------------
  1     P1      0        5      2         12          7        12          0
  2     P2      1        3      1         9           5        8           1
  3     P3      2        4      3         11          5        9           2

================ PERFORMANCE =================

  Average Waiting Time    : 5.67
  Average Turnaround Time : 9.67
  Average Response Time   : 1.00
  CPU Utilization         : 100.00%
  Throughput              : 0.25 processes/unit time

==============================================

=================== GANTT CHART ===================

  | P1 | P2 | P3 | P1 | P2 | P3 | P1 |
  0    2    4    6    8    9   11   12
```

Automatic simulation (menu option 9 → 1) prints a chronological trace:

```
Time 0:
  PID 1: NEW -> READY
  Reason: Process Admitted

Time 0:
  PID 1: READY -> RUNNING
  Reason: CPU Allocated

Time 2:
  PID 1: RUNNING -> WAITING
  Reason: I/O Request

  Current Processes (clock = 2):
  PID   NAME    STATE     PRIORITY  REMAINING
  -------------------------------------------
  1     P1      WAITING   2         3
  2     P2      READY     1         3
  3     P3      READY     3         4

  READY QUEUE: [P2] -> [P3]
```

---

## Input Validation

The simulator safely rejects and re-prompts on:

- duplicate PIDs
- non-numeric input where a number is expected
- negative or zero burst times, negative arrival times
- priorities outside the accepted range
- empty process names
- invalid menu choices
- PIDs that do not exist
- invalid time quantum (zero or negative)
- invalid state transitions

The input stream is never left in a failed state, so the program cannot crash or
loop forever because of bad typing.

---

## Process State Transition vs. CPU Scheduling vs. Process Synchronization

**Process state transition** is about *what state a process is legally in*. It is the
kernel's bookkeeping: a process is NEW, READY, RUNNING, WAITING or TERMINATED, and the
OS allows only specific moves between those states. It answers "may this process
change to that state, and why did it change?"

**CPU scheduling** is about *which ready process gets the CPU next, and for how long*.
It is a policy question (FCFS, SJF, Round Robin, Priority) layered on top of the state
model: the scheduler is the component that actually causes READY → RUNNING and
RUNNING → READY transitions. It answers "who runs next?"

**Process synchronization** is about *coordinating processes that share data*. Using
mutexes, semaphores, monitors and condition variables it prevents race conditions,
guarantees mutual exclusion in critical sections and avoids deadlock. It answers "how
do concurrent processes safely share a resource?" — a separate concern that would show
up in this simulator as extra reasons for RUNNING → WAITING.

---

## Future Improvements

- Preemptive SJF (Shortest Remaining Time First) and preemptive priority scheduling
- Multilevel queue and multilevel feedback queue scheduling
- Priority ageing to prevent starvation
- Multiple CPU cores and per-core Gantt charts
- Real I/O burst sequences per process instead of one deterministic I/O request
- Semaphores and mutexes to demonstrate process synchronization and deadlock
- Memory management: paging, page replacement algorithms
- Save and load simulation scenarios from a file, export statistics as CSV
