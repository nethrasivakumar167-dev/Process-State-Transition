#include "Scheduler.h"
#include <algorithm>
#include <deque>
#include <iomanip>
#include <iostream>
#include <limits>

namespace {

// Merge neighbouring slices belonging to the same process (cosmetic only).
void appendSlice(std::vector<GanttSlice>& timeline, int pid, const std::string& label,
                 int start, int end, bool merge) {
    if (merge && !timeline.empty() && timeline.back().pid == pid && timeline.back().end == start) {
        timeline.back().end = end;
        return;
    }
    timeline.push_back({pid, label, start, end});
}

// Shared engine for the three non-preemptive algorithms. The "better" lambda
// decides which of two ready processes should be dispatched first.
template <typename Comparator>
ScheduleResult runNonPreemptive(const std::vector<Process>& input,
                                const std::string& algorithmName,
                                Comparator better) {
    ScheduleResult result;
    result.algorithm = algorithmName;
    result.processes = input;  // work on copies
    if (result.processes.empty()) return result;

    for (Process& p : result.processes) p.resetRuntimeStats();

    int n = static_cast<int>(result.processes.size());
    int completed = 0;
    int clock = std::numeric_limits<int>::max();
    for (const Process& p : result.processes) clock = std::min(clock, p.arrivalTime);
    result.startTime = clock;

    std::vector<bool> admitted(n, false);

    while (completed < n) {
        // Admit every process that has arrived: NEW -> READY
        for (int i = 0; i < n; ++i) {
            Process& p = result.processes[i];
            if (!admitted[i] && p.arrivalTime <= clock) {
                result.transitions.changeState(p, ProcessState::READY, "Process Admitted", clock, false);
                admitted[i] = true;
            }
        }

        int chosen = -1;
        for (int i = 0; i < n; ++i) {
            const Process& p = result.processes[i];
            if (p.state != ProcessState::READY) continue;
            if (chosen == -1 || better(p, result.processes[chosen])) chosen = i;
        }

        if (chosen == -1) {  // CPU idle until the next arrival
            int next = std::numeric_limits<int>::max();
            for (int i = 0; i < n; ++i) {
                if (!admitted[i]) next = std::min(next, result.processes[i].arrivalTime);
            }
            if (next == std::numeric_limits<int>::max()) break;
            appendSlice(result.timeline, -1, "IDLE", clock, next, false);
            clock = next;
            continue;
        }

        Process& p = result.processes[chosen];
        result.transitions.changeState(p, ProcessState::RUNNING, "CPU Allocated", clock, false);
        if (p.responseTime < 0) p.responseTime = clock - p.arrivalTime;

        int start = clock;
        clock += p.remainingTime;
        result.busyTime += p.remainingTime;
        p.remainingTime = 0;
        appendSlice(result.timeline, p.pid, p.name, start, clock, false);

        result.transitions.changeState(p, ProcessState::TERMINATED, "Process Completed", clock, false);
        p.completionTime = clock;
        p.turnaroundTime = p.completionTime - p.arrivalTime;
        p.waitingTime = p.turnaroundTime - p.burstTime;
        completed++;
    }

    result.endTime = clock;
    result.valid = true;
    return result;
}

}  // namespace

ScheduleResult Scheduler::fcfs(const std::vector<Process>& input) {
    // Earliest arrival wins; PID breaks ties.
    return runNonPreemptive(input, "First Come First Serve (FCFS)",
        [](const Process& a, const Process& b) {
            if (a.arrivalTime != b.arrivalTime) return a.arrivalTime < b.arrivalTime;
            return a.pid < b.pid;
        });
}

ScheduleResult Scheduler::sjf(const std::vector<Process>& input) {
    // Shortest remaining burst wins (non-preemptive).
    return runNonPreemptive(input, "Shortest Job First (SJF, non-preemptive)",
        [](const Process& a, const Process& b) {
            if (a.remainingTime != b.remainingTime) return a.remainingTime < b.remainingTime;
            if (a.arrivalTime != b.arrivalTime) return a.arrivalTime < b.arrivalTime;
            return a.pid < b.pid;
        });
}

ScheduleResult Scheduler::priorityScheduling(const std::vector<Process>& input, bool smallerIsHigher) {
    std::string name = std::string("Priority Scheduling (") +
                       (smallerIsHigher ? "smaller number = higher priority" :
                                          "larger number = higher priority") + ")";
    return runNonPreemptive(input, name,
        [smallerIsHigher](const Process& a, const Process& b) {
            if (a.priority != b.priority) {
                return smallerIsHigher ? a.priority < b.priority : a.priority > b.priority;
            }
            if (a.arrivalTime != b.arrivalTime) return a.arrivalTime < b.arrivalTime;
            return a.pid < b.pid;
        });
}

ScheduleResult Scheduler::roundRobin(const std::vector<Process>& input, int quantum) {
    ScheduleResult result;
    result.algorithm = "Round Robin (quantum = " + std::to_string(quantum) + ")";
    result.processes = input;
    if (result.processes.empty() || quantum <= 0) return result;

    for (Process& p : result.processes) p.resetRuntimeStats();

    int n = static_cast<int>(result.processes.size());
    std::vector<int> order(n);
    for (int i = 0; i < n; ++i) order[i] = i;
    std::sort(order.begin(), order.end(), [&](int a, int b) {
        const Process& pa = result.processes[a];
        const Process& pb = result.processes[b];
        if (pa.arrivalTime != pb.arrivalTime) return pa.arrivalTime < pb.arrivalTime;
        return pa.pid < pb.pid;
    });

    int clock = result.processes[order[0]].arrivalTime;
    result.startTime = clock;

    std::deque<int> readyQueue;
    size_t nextArrival = 0;
    int completed = 0;

    auto admitArrivals = [&](int upto) {
        while (nextArrival < order.size() &&
               result.processes[order[nextArrival]].arrivalTime <= upto) {
            Process& p = result.processes[order[nextArrival]];
            result.transitions.changeState(p, ProcessState::READY, "Process Admitted",
                                           p.arrivalTime, false);
            readyQueue.push_back(order[nextArrival]);
            nextArrival++;
        }
    };

    admitArrivals(clock);

    while (completed < n) {
        if (readyQueue.empty()) {  // idle gap
            if (nextArrival >= order.size()) break;
            int next = result.processes[order[nextArrival]].arrivalTime;
            appendSlice(result.timeline, -1, "IDLE", clock, next, false);
            clock = next;
            admitArrivals(clock);
            continue;
        }

        int idx = readyQueue.front();
        readyQueue.pop_front();
        Process& p = result.processes[idx];

        result.transitions.changeState(p, ProcessState::RUNNING, "CPU Allocated", clock, false);
        if (p.responseTime < 0) p.responseTime = clock - p.arrivalTime;

        int slice = std::min(quantum, p.remainingTime);
        int start = clock;
        clock += slice;
        result.busyTime += slice;
        p.remainingTime -= slice;
        appendSlice(result.timeline, p.pid, p.name, start, clock, false);

        admitArrivals(clock);  // arrivals during this slice queue up first

        if (p.remainingTime == 0) {
            result.transitions.changeState(p, ProcessState::TERMINATED, "Process Completed", clock, false);
            p.completionTime = clock;
            p.turnaroundTime = p.completionTime - p.arrivalTime;
            p.waitingTime = p.turnaroundTime - p.burstTime;
            completed++;
        } else {
            result.transitions.changeState(p, ProcessState::READY, "CPU Preemption (quantum expired)",
                                           clock, false);
            readyQueue.push_back(idx);
        }
    }

    result.endTime = clock;
    result.valid = true;
    return result;
}

void Scheduler::printGanttChart(const ScheduleResult& result) {
    std::cout << "\n=================== GANTT CHART ===================\n\n";
    if (result.timeline.empty()) {
        std::cout << "  Nothing to display.\n";
        return;
    }

    std::string bars = "|";
    std::string times;
    times += std::to_string(result.timeline.front().start);

    for (const GanttSlice& s : result.timeline) {
        std::string label = " " + s.label + " ";
        bars += label + "|";

        std::string stamp = std::to_string(s.end);
        // Pad so the timestamp sits under the right edge of this block.
        int target = static_cast<int>(bars.size()) - static_cast<int>(stamp.size());
        while (static_cast<int>(times.size()) < target) times += " ";
        times += stamp;
    }

    std::cout << "  " << bars << "\n  " << times << "\n";
    std::cout << "\n  (each block is one CPU time slice)\n";
    std::cout << "\n===================================================\n";
}

void Scheduler::printResultTable(const ScheduleResult& result) {
    std::cout << "\n  Algorithm: " << result.algorithm << "\n\n";
    std::cout << "  " << std::left
              << std::setw(6) << "PID" << std::setw(12) << "NAME"
              << std::setw(10) << "ARRIVAL" << std::setw(8) << "BURST"
              << std::setw(10) << "PRIORITY" << std::setw(12) << "COMPLETION"
              << std::setw(10) << "WAITING" << std::setw(12) << "TURNAROUND"
              << std::setw(10) << "RESPONSE" << "\n";
    std::cout << "  " << std::string(90, '-') << "\n";
    for (const Process& p : result.processes) {
        std::cout << "  " << std::left
                  << std::setw(6) << p.pid << std::setw(12) << p.name
                  << std::setw(10) << p.arrivalTime << std::setw(8) << p.burstTime
                  << std::setw(10) << p.priority << std::setw(12) << p.completionTime
                  << std::setw(10) << p.waitingTime << std::setw(12) << p.turnaroundTime
                  << std::setw(10) << p.responseTime << "\n";
    }
}
