#include "Simulation.h"
#include <algorithm>
#include <deque>
#include <iomanip>
#include <iostream>

void Simulation::printStatusPanel(const std::vector<Process>& processes, int clock) {
    std::cout << "\n  Current Processes (clock = " << clock << "):\n";
    std::cout << "  " << std::left << std::setw(6) << "PID" << std::setw(12) << "NAME"
              << std::setw(12) << "STATE" << std::setw(10) << "PRIORITY"
              << std::setw(12) << "REMAINING" << "\n";
    std::cout << "  " << std::string(52, '-') << "\n";
    for (const Process& p : processes) {
        std::cout << "  " << std::left << std::setw(6) << p.pid << std::setw(12) << p.name
                  << std::setw(12) << stateToString(p.state) << std::setw(10) << p.priority
                  << std::setw(12) << p.remainingTime << "\n";
    }
}

void Simulation::printReadyQueue(const std::vector<Process>& processes,
                                 const std::vector<int>& queue) {
    std::cout << "\n  READY QUEUE: ";
    if (queue.empty()) {
        std::cout << "(empty)";
    } else {
        for (size_t i = 0; i < queue.size(); ++i) {
            if (i) std::cout << " -> ";
            std::cout << "[" << processes[queue[i]].name << "]";
        }
    }
    std::cout << "\n";
}

void Simulation::runAutomaticSimulation(const std::vector<Process>& input,
                                        StateManager& log,
                                        int quantum) {
    if (input.empty()) {
        std::cout << "\n  No processes to simulate. Create a process first.\n";
        return;
    }
    if (quantum <= 0) quantum = 2;

    std::vector<Process> procs = input;  // never touch the user's data
    for (Process& p : procs) p.resetRuntimeStats();

    int n = static_cast<int>(procs.size());

    // Deterministic "I/O behaviour": a process with a burst of at least 4 units
    // issues one I/O request after executing half of its burst, and stays in
    // WAITING for 2 clock units.
    std::vector<int> ioAfter(n, -1), ioDone(n, 0);
    std::vector<bool> ioUsed(n, false);
    for (int i = 0; i < n; ++i) {
        if (procs[i].burstTime >= 4) ioAfter[i] = procs[i].burstTime / 2;
    }
    std::vector<int> executed(n, 0);

    std::deque<int> ready;
    std::vector<bool> admitted(n, false);
    int completed = 0;

    int clock = procs[0].arrivalTime;
    for (const Process& p : procs) clock = std::min(clock, p.arrivalTime);

    std::cout << "\n============== AUTOMATIC SIMULATION ==============\n";

    auto admit = [&](int upto) {
        for (int i = 0; i < n; ++i) {
            if (!admitted[i] && procs[i].arrivalTime <= upto) {
                std::cout << "\nTime " << upto << ":\n";
                log.changeState(procs[i], ProcessState::READY, "Process Admitted", upto, true);
                admitted[i] = true;
                ready.push_back(i);
            }
        }
    };

    auto wakeUp = [&](int upto) {
        for (int i = 0; i < n; ++i) {
            if (procs[i].state == ProcessState::WAITING && ioDone[i] <= upto) {
                std::cout << "\nTime " << upto << ":\n";
                log.changeState(procs[i], ProcessState::READY, "I/O Completed", upto, true);
                ready.push_back(i);
            }
        }
    };

    int guard = 0;  // safety net against unexpected loops
    while (completed < n && guard++ < 100000) {
        admit(clock);
        wakeUp(clock);

        if (ready.empty()) {
            // CPU idle: jump to the next arrival or I/O completion.
            int next = -1;
            for (int i = 0; i < n; ++i) {
                if (!admitted[i]) next = (next < 0) ? procs[i].arrivalTime
                                                    : std::min(next, procs[i].arrivalTime);
                if (procs[i].state == ProcessState::WAITING)
                    next = (next < 0) ? ioDone[i] : std::min(next, ioDone[i]);
            }
            if (next < 0) break;
            std::cout << "\nTime " << clock << ":\n  CPU idle until t=" << next << "\n";
            clock = std::max(next, clock + 1);
            continue;
        }

        int idx = ready.front();
        ready.pop_front();
        Process& p = procs[idx];

        std::cout << "\nTime " << clock << ":\n";
        log.changeState(p, ProcessState::RUNNING, "CPU Allocated", clock, true);
        if (p.responseTime < 0) p.responseTime = clock - p.arrivalTime;

        // How long can this process hold the CPU?
        int slice = std::min(quantum, p.remainingTime);
        bool willRequestIo = false;
        if (!ioUsed[idx] && ioAfter[idx] > 0 && executed[idx] + slice >= ioAfter[idx]
            && p.remainingTime > ioAfter[idx] - executed[idx]) {
            slice = ioAfter[idx] - executed[idx];
            willRequestIo = true;
        }
        if (slice <= 0) slice = 1;

        clock += slice;
        executed[idx] += slice;
        p.remainingTime -= slice;

        {
            std::vector<int> snapshot(ready.begin(), ready.end());
            printReadyQueue(procs, snapshot);
        }

        std::cout << "\nTime " << clock << ":\n";
        if (p.remainingTime == 0) {
            log.changeState(p, ProcessState::TERMINATED, "Process Completed", clock, true);
            p.completionTime = clock;
            p.turnaroundTime = p.completionTime - p.arrivalTime;
            p.waitingTime = p.turnaroundTime - p.burstTime;
            completed++;
        } else if (willRequestIo) {
            log.changeState(p, ProcessState::WAITING, "I/O Request", clock, true);
            ioUsed[idx] = true;
            ioDone[idx] = clock + 2;
        } else {
            log.changeState(p, ProcessState::READY, "CPU Preemption (quantum expired)", clock, true);
            ready.push_back(idx);
        }

        admit(clock);
        wakeUp(clock);
        printStatusPanel(procs, clock);
        std::vector<int> snapshot(ready.begin(), ready.end());
        printReadyQueue(procs, snapshot);
    }

    std::cout << "\n--------------- SIMULATION SUMMARY ---------------\n";
    std::cout << "  " << std::left << std::setw(6) << "PID" << std::setw(12) << "NAME"
              << std::setw(12) << "COMPLETION" << std::setw(10) << "WAITING"
              << std::setw(12) << "TURNAROUND" << std::setw(10) << "RESPONSE"
              << std::setw(12) << "TRANSITIONS" << "\n";
    std::cout << "  " << std::string(74, '-') << "\n";
    for (const Process& p : procs) {
        std::cout << "  " << std::left << std::setw(6) << p.pid << std::setw(12) << p.name
                  << std::setw(12) << p.completionTime << std::setw(10) << p.waitingTime
                  << std::setw(12) << p.turnaroundTime << std::setw(10) << p.responseTime
                  << std::setw(12) << p.transitionCount << "\n";
    }
    std::cout << "\n  Simulation finished at t=" << clock << ".\n";
    std::cout << "=================================================\n";
}

void Simulation::printStateDiagram() {
    std::cout << R"(
=============== PROCESS STATE DIAGRAM ===============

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

Valid transitions:
  NEW     -> READY       (admitted by the long term scheduler)
  READY   -> RUNNING     (dispatched by the CPU scheduler)
  RUNNING -> READY       (preemption / quantum expiry)
  RUNNING -> WAITING     (I/O or event wait)
  WAITING -> READY       (I/O or event completion)
  RUNNING -> TERMINATED  (process finished)

Everything else (for example NEW -> RUNNING, or any transition out of
TERMINATED) is rejected by the state transition engine.
=====================================================
)";
}
