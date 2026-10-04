#include "Presets.h"
#include <iostream>
#include <iomanip>

std::vector<Scenario> Presets::getAllScenarios() {
    std::vector<Scenario> list;

    // Scenario 1: Normal execution (single process, no I/O)
    {
        Scenario s;
        s.id = 1;
        s.title = "Normal Execution (Single Process, No I/O)";
        s.description = "Demonstrates linear process life cycle: NEW -> READY -> RUNNING -> TERMINATED.";
        s.processes.push_back({Process(1, "P1", 1, 0, 4), 0, 0});
        list.push_back(s);
    }

    // Scenario 2: Process with I/O (full 5-state lifecycle)
    {
        Scenario s;
        s.id = 2;
        s.title = "Process with I/O (Full 5-State Life Cycle)";
        s.description = "Demonstrates blocking for I/O and wake-up: NEW -> READY -> RUNNING -> WAITING -> READY -> RUNNING -> TERMINATED.";
        s.processes.push_back({Process(1, "P1", 1, 0, 5), 2, 3});
        list.push_back(s);
    }

    // Scenario 3: Preemption with Round Robin
    {
        Scenario s;
        s.id = 3;
        s.title = "Preemption with Round Robin";
        s.description = "Demonstrates time-slice expiration and fair context switching between multiple processes.";
        s.processes.push_back({Process(1, "P1", 1, 0, 4), 0, 0});
        s.processes.push_back({Process(2, "P2", 1, 0, 4), 0, 0});
        s.processes.push_back({Process(3, "P3", 1, 1, 2), 0, 0});
        list.push_back(s);
    }

    // Scenario 4: Convoy Effect in FCFS
    {
        Scenario s;
        s.id = 4;
        s.title = "Convoy Effect in FCFS";
        s.description = "Demonstrates how a long CPU-bound process arriving first severely delays shorter subsequent jobs.";
        s.processes.push_back({Process(1, "P1 (Long)", 1, 0, 12), 0, 0});
        s.processes.push_back({Process(2, "P2 (Short)", 1, 1, 2), 0, 0});
        s.processes.push_back({Process(3, "P3 (Short)", 1, 2, 2), 0, 0});
        list.push_back(s);
    }

    // Scenario 5: Mixed CPU-bound and I/O-bound processes
    {
        Scenario s;
        s.id = 5;
        s.title = "Mixed CPU-Bound and I/O-Bound Workload";
        s.description = "Demonstrates interleaving of CPU bursts, I/O wait queues, and scheduling preemption.";
        s.processes.push_back({Process(1, "P1", 3, 0, 6), 2, 3});
        s.processes.push_back({Process(2, "P2", 1, 1, 4), 0, 0});
        s.processes.push_back({Process(3, "P3", 2, 2, 5), 3, 2});
        s.processes.push_back({Process(4, "P4", 4, 4, 2), 0, 0});
        list.push_back(s);
    }

    return list;
}

Scenario Presets::getScenario(int scenarioId) {
    std::vector<Scenario> all = getAllScenarios();
    for (const Scenario& s : all) {
        if (s.id == scenarioId) return s;
    }
    return all.empty() ? Scenario{} : all.front();
}

void Presets::printScenarioList() {
    std::vector<Scenario> all = getAllScenarios();
    std::cout << "\n================ EDUCATIONAL SCENARIO PRESETS ================\n\n";
    for (const Scenario& s : all) {
        std::cout << "  [" << s.id << "] " << s.title << "\n";
        std::cout << "      Concept: " << s.description << "\n";
        std::cout << "      Processes (" << s.processes.size() << "):\n";
        for (const PresetProcess& pp : s.processes) {
            std::cout << "        • PID " << pp.process.pid << " (" << pp.process.name << ")"
                      << " | Arrival: " << pp.process.arrivalTime
                      << " | Burst: " << pp.process.burstTime
                      << " | Priority: " << pp.process.priority;
            if (pp.ioAfter > 0 && pp.ioTime > 0) {
                std::cout << " | I/O after " << pp.ioAfter << " units for " << pp.ioTime << " ticks";
            } else {
                std::cout << " | No I/O (CPU-bound)";
            }
            std::cout << "\n";
        }
        std::cout << "\n";
    }
    std::cout << "==============================================================\n";
}

std::vector<Process> Presets::extractProcesses(const Scenario& scenario) {
    std::vector<Process> result;
    for (const PresetProcess& pp : scenario.processes) {
        result.push_back(pp.process);
    }
    return result;
}
