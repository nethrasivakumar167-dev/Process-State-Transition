#include "StepSimulator.h"
#include "Explain.h"
#include "Statistics.h"
#include <iostream>
#include <iomanip>
#include <sstream>
#include <algorithm>
#include <limits>

// Safe input reading helper functions
static std::string simReadLine(const std::string& prompt) {
    std::cout << prompt;
    std::string line;
    if (!std::getline(std::cin, line)) {
        std::cin.clear();
        return "";
    }
    return line;
}

static std::string simTrim(const std::string& s) {
    size_t a = s.find_first_not_of(" \t\r\n");
    if (a == std::string::npos) return "";
    size_t b = s.find_last_not_of(" \t\r\n");
    return s.substr(a, b - a + 1);
}

static int simReadInt(const std::string& prompt, int minValue, int maxValue, int defaultValue = 0) {
    while (true) {
        std::string line = simTrim(simReadLine(prompt));
        if (line.empty()) {
            return defaultValue;
        }
        std::istringstream iss(line);
        long long value = 0;
        char extra = 0;
        if (!(iss >> value) || (iss >> extra)) {
            std::cout << "  '" << line << "' is not a whole number. Please try again.\n";
            continue;
        }
        if (value < minValue || value > maxValue) {
            std::cout << "  Please enter a value between " << minValue << " and " << maxValue << ".\n";
            continue;
        }
        return static_cast<int>(value);
    }
}

SimProcess::SimProcess(const Process& p, int ioAfter, int ioTime)
    : process(p), ioAfter(ioAfter), ioTime(ioTime) {
    process.resetRuntimeStats();
    programCounter = 100;
    regAx = (p.pid * 17 + 0x10) & 0xFFFF;
    regBx = (p.priority * 31 + 0x20) & 0xFFFF;
    regCx = (p.burstTime * 7 + 0x30) & 0xFFFF;
}

void SimProcess::updateRegisters(int contextSwitchId) {
    regAx = (regAx + 0x101 + cpuUsed) & 0xFFFF;
    regBx = (regBx + 0x053 + contextSwitchId) & 0xFFFF;
    regCx = (process.remainingTime * 4 + 0x07) & 0xFFFF;
}

void StepSimulator::initialize(const std::vector<PresetProcess>& initialData) {
    processes.clear();
    readyQueue.clear();
    waitingQueue.clear();
    stateManager.clear();
    timeline.clear();
    clock = 0;
    contextSwitches = 0;
    runningIdx = -1;
    lastRunningPid = -1;
    currentSlice = 0;

    for (const PresetProcess& pp : initialData) {
        processes.emplace_back(pp.process, pp.ioAfter, pp.ioTime);
    }
}

bool StepSimulator::isCompleted() const {
    if (processes.empty()) return true;
    for (const SimProcess& sp : processes) {
        if (sp.process.state != ProcessState::TERMINATED) return false;
    }
    return true;
}

void StepSimulator::printPcb(int pid) const {
    const SimProcess* target = nullptr;
    for (const SimProcess& sp : processes) {
        if (sp.process.pid == pid) {
            target = &sp;
            break;
        }
    }

    if (!target) {
        std::cout << "\n  [PCB View] No process found with PID " << pid << ".\n";
        return;
    }

    std::cout << "\n================ EDUCATIONAL PCB VIEW ================\n";
    std::cout << "  Process Control Block (PCB) for PID " << target->process.pid
              << " (" << target->process.name << ")\n";
    std::cout << "  [Educational representation of OS kernel data structure]\n";
    std::cout << "  " << std::string(52, '-') << "\n";
    std::cout << "  Process State      : " << stateToString(target->process.state) << "\n";
    std::cout << "  Program Counter    : 0x" << std::hex << std::uppercase << target->programCounter
              << std::dec << " (" << target->programCounter << ")\n";
    std::cout << "  Registers (Context):\n";
    std::cout << "    AX (Accumulator) : 0x" << std::hex << std::uppercase << std::setw(4) << std::setfill('0')
              << target->regAx << std::dec << std::setfill(' ') << "\n";
    std::cout << "    BX (Base)        : 0x" << std::hex << std::uppercase << std::setw(4) << std::setfill('0')
              << target->regBx << std::dec << std::setfill(' ') << "\n";
    std::cout << "    CX (Counter)     : 0x" << std::hex << std::uppercase << std::setw(4) << std::setfill('0')
              << target->regCx << std::dec << std::setfill(' ') << "\n";
    std::cout << "  Priority           : " << target->process.priority << "\n";
    std::cout << "  Arrival Time       : " << target->process.arrivalTime << "\n";
    std::cout << "  CPU Burst Total    : " << target->process.burstTime << "\n";
    std::cout << "  CPU Time Used      : " << target->cpuUsed << "\n";
    std::cout << "  Remaining Time     : " << target->process.remainingTime << "\n";
    std::cout << "  I/O Configuration  : ";
    if (target->ioAfter > 0 && target->ioTime > 0) {
        if (target->process.state == ProcessState::WAITING) {
            int left = std::max(0, target->ioDoneTime - clock);
            std::cout << "Blocked in I/O (" << left << " ticks remaining)";
        } else if (target->ioTriggered) {
            std::cout << "I/O burst completed (" << target->ioTime << " ticks total)";
        } else {
            std::cout << "Requests " << target->ioTime << "-tick I/O after " << target->ioAfter << " CPU units";
        }
    } else {
        std::cout << "None (pure CPU-bound)";
    }
    std::cout << "\n";
    std::cout << "  State Transitions  : " << target->process.transitionCount << "\n";
    std::cout << "======================================================\n";
}

void StepSimulator::printSnapshot(const std::vector<std::pair<std::string, std::string>>& tickEvents) const {
    std::cout << "\n" << std::string(75, '=') << "\n";
    std::cout << " Clock: t = " << clock << "\n";

    // CPU Box
    std::cout << " [CPU] ";
    if (runningIdx >= 0) {
        std::cout << "RUNNING: " << processes[runningIdx].process.name
                  << " (PID " << processes[runningIdx].process.pid << ")\n";
    } else {
        std::cout << "IDLE\n";
    }

    // Ready Queue
    std::cout << " READY QUEUE: ";
    if (readyQueue.empty()) {
        std::cout << "(empty)";
    } else {
        for (size_t i = 0; i < readyQueue.size(); ++i) {
            if (i > 0) std::cout << " -> ";
            std::cout << "[" << processes[readyQueue[i]].process.name << "]";
        }
    }
    std::cout << "\n";

    // Waiting Queue
    std::cout << " WAITING / I/O QUEUE: ";
    if (waitingQueue.empty()) {
        std::cout << "(empty)";
    } else {
        for (size_t i = 0; i < waitingQueue.size(); ++i) {
            if (i > 0) std::cout << ", ";
            const SimProcess& wp = processes[waitingQueue[i]];
            int left = std::max(0, wp.ioDoneTime - clock);
            std::cout << "[" << wp.process.name << " (I/O left: " << left << ")]";
        }
    }
    std::cout << "\n\n";

    // Process Table
    std::cout << " PROCESS TABLE:\n";
    std::cout << "  " << std::left
              << std::setw(6) << "PID"
              << std::setw(12) << "NAME"
              << std::setw(13) << "STATE"
              << std::setw(9) << "ARRIVAL"
              << std::setw(8) << "BURST"
              << std::setw(11) << "REMAINING"
              << std::setw(10) << "PRIORITY"
              << std::setw(10) << "CPU USED" << "\n";
    std::cout << "  " << std::string(75, '-') << "\n";

    for (const SimProcess& sp : processes) {
        std::cout << "  " << std::left
                  << std::setw(6) << sp.process.pid
                  << std::setw(12) << sp.process.name
                  << std::setw(13) << stateToString(sp.process.state)
                  << std::setw(9) << sp.process.arrivalTime
                  << std::setw(8) << sp.process.burstTime
                  << std::setw(11) << sp.process.remainingTime
                  << std::setw(10) << sp.process.priority
                  << std::setw(10) << sp.cpuUsed << "\n";
    }

    // Events of this tick
    if (!tickEvents.empty()) {
        std::cout << "\n EVENTS AT t = " << clock << ":\n";
        for (const auto& ev : tickEvents) {
            std::cout << "  • " << ev.first << "\n";
            std::cout << "    Explanation: " << ev.second << "\n";
        }
    }
    std::cout << std::string(75, '=') << "\n";
}

void StepSimulator::executeTick(std::vector<std::pair<std::string, std::string>>& tickEvents) {
    tickEvents.clear();
    int t = clock;

    // Step 1: Admissions at clock t (NEW -> READY)
    for (size_t i = 0; i < processes.size(); ++i) {
        SimProcess& sp = processes[i];
        if (sp.process.state == ProcessState::NEW && sp.process.arrivalTime <= t) {
            stateManager.changeState(sp.process, ProcessState::READY, "Process Admitted", t, false);
            readyQueue.push_back(static_cast<int>(i));
            std::string ev = sp.process.name + " (PID " + std::to_string(sp.process.pid) + "): NEW -> READY";
            std::string exp = Explain::transition(ProcessState::NEW, ProcessState::READY, sp.process.name);
            tickEvents.push_back({ev, exp});
        }
    }

    // Step 2: I/O Wakeups at clock t (WAITING -> READY)
    std::vector<int> nextWaiting;
    for (int widx : waitingQueue) {
        SimProcess& wp = processes[widx];
        if (wp.ioDoneTime <= t) {
            stateManager.changeState(wp.process, ProcessState::READY, "I/O Completed", t, false);
            readyQueue.push_back(widx);
            std::string ev = wp.process.name + " (PID " + std::to_string(wp.process.pid) + "): WAITING -> READY";
            std::string exp = Explain::transition(ProcessState::WAITING, ProcessState::READY, wp.process.name);
            tickEvents.push_back({ev, exp});
        } else {
            nextWaiting.push_back(widx);
        }
    }
    waitingQueue = nextWaiting;

    // Step 3: Check SRTF Preemption if currently running
    if (algorithm == StepAlgorithm::SRTF && runningIdx >= 0 && !readyQueue.empty()) {
        int bestIdx = -1;
        for (int qidx : readyQueue) {
            if (bestIdx == -1 || processes[qidx].process.remainingTime < processes[bestIdx].process.remainingTime) {
                bestIdx = qidx;
            }
        }
        if (bestIdx >= 0 && processes[bestIdx].process.remainingTime < processes[runningIdx].process.remainingTime) {
            SimProcess& cur = processes[runningIdx];
            stateManager.changeState(cur.process, ProcessState::READY, "Preempted by shorter job", t, false);
            readyQueue.push_back(runningIdx);
            std::string ev = cur.process.name + ": RUNNING -> READY (Preempted by shorter job)";
            std::string exp = Explain::transition(ProcessState::RUNNING, ProcessState::READY, cur.process.name);
            tickEvents.push_back({ev, exp});
            runningIdx = -1;
            currentSlice = 0;
        }
    }

    // Step 4: Dispatch if CPU is idle
    if (runningIdx < 0 && !readyQueue.empty()) {
        int chosenQueuePos = 0;
        if (algorithm == StepAlgorithm::SRTF) {
            int bestPos = 0;
            for (size_t i = 1; i < readyQueue.size(); ++i) {
                int idxA = readyQueue[i];
                int idxB = readyQueue[bestPos];
                const Process& pa = processes[idxA].process;
                const Process& pb = processes[idxB].process;
                if (pa.remainingTime < pb.remainingTime) {
                    bestPos = static_cast<int>(i);
                } else if (pa.remainingTime == pb.remainingTime) {
                    if (pa.arrivalTime < pb.arrivalTime || (pa.arrivalTime == pb.arrivalTime && pa.pid < pb.pid)) {
                        bestPos = static_cast<int>(i);
                    }
                }
            }
            chosenQueuePos = bestPos;
        }

        runningIdx = readyQueue[chosenQueuePos];
        readyQueue.erase(readyQueue.begin() + chosenQueuePos);

        SimProcess& chosen = processes[runningIdx];
        stateManager.changeState(chosen.process, ProcessState::RUNNING, "CPU Allocated", t, false);

        if (chosen.process.responseTime < 0) {
            chosen.process.responseTime = t - chosen.process.arrivalTime;
        }

        if (lastRunningPid != -1 && lastRunningPid != chosen.process.pid) {
            contextSwitches++;
            std::string csMsg = "Context switch (" + std::to_string(contextSwitches) + "): Save previous context -> Load " + chosen.process.name + " context";
            tickEvents.push_back({csMsg, "Operating system performs context switch: saving CPU registers and restoring target process PCB."});
        }
        chosen.updateRegisters(contextSwitches);
        lastRunningPid = chosen.process.pid;
        currentSlice = 0;

        std::string ev = chosen.process.name + " (PID " + std::to_string(chosen.process.pid) + "): READY -> RUNNING";
        std::string exp = Explain::transition(ProcessState::READY, ProcessState::RUNNING, chosen.process.name);
        tickEvents.push_back({ev, exp});
    }

    // Step 5: Execute 1 CPU cycle in [t, t+1)
    int preemptPending = -1;
    if (runningIdx >= 0) {
        SimProcess& cur = processes[runningIdx];
        cur.process.remainingTime--;
        cur.cpuUsed++;
        cur.cpuRunBeforeIo++;
        cur.programCounter += 4;
        currentSlice++;

        if (!timeline.empty() && timeline.back().pid == cur.process.pid && timeline.back().end == t) {
            timeline.back().end = t + 1;
        } else {
            timeline.push_back({cur.process.pid, cur.process.name, t, t + 1});
        }
    } else {
        if (!timeline.empty() && timeline.back().pid == -1 && timeline.back().end == t) {
            timeline.back().end = t + 1;
        } else {
            timeline.push_back({-1, "IDLE", t, t + 1});
        }
    }

    // Step 6: Advance clock to t+1
    clock = t + 1;

    // Step 7: Handle termination, I/O request, or quantum expiration at t+1
    if (runningIdx >= 0) {
        SimProcess& cur = processes[runningIdx];
        if (cur.process.remainingTime == 0) {
            stateManager.changeState(cur.process, ProcessState::TERMINATED, "Process Completed", clock, false);
            cur.process.completionTime = clock;
            cur.process.turnaroundTime = cur.process.completionTime - cur.process.arrivalTime;
            cur.process.waitingTime = cur.process.turnaroundTime - cur.process.burstTime - cur.totalIoTimeSpent;
            std::string ev = cur.process.name + " (PID " + std::to_string(cur.process.pid) + "): RUNNING -> TERMINATED";
            std::string exp = Explain::transition(ProcessState::RUNNING, ProcessState::TERMINATED, cur.process.name);
            tickEvents.push_back({ev, exp});
            runningIdx = -1;
            currentSlice = 0;
        } else if (cur.ioAfter > 0 && !cur.ioTriggered && cur.cpuRunBeforeIo >= cur.ioAfter) {
            stateManager.changeState(cur.process, ProcessState::WAITING, "I/O Request", clock, false);
            cur.ioTriggered = true;
            cur.ioDoneTime = clock + cur.ioTime;
            cur.totalIoTimeSpent += cur.ioTime;
            waitingQueue.push_back(runningIdx);
            std::string ev = cur.process.name + " (PID " + std::to_string(cur.process.pid) + "): RUNNING -> WAITING (I/O Request for " + std::to_string(cur.ioTime) + " ticks)";
            std::string exp = Explain::transition(ProcessState::RUNNING, ProcessState::WAITING, cur.process.name);
            tickEvents.push_back({ev, exp});
            runningIdx = -1;
            currentSlice = 0;
        } else if (algorithm == StepAlgorithm::ROUND_ROBIN && currentSlice >= quantum) {
            stateManager.changeState(cur.process, ProcessState::READY, "CPU Preemption (quantum expired)", clock, false);
            std::string ev = cur.process.name + " (PID " + std::to_string(cur.process.pid) + "): RUNNING -> READY (Quantum Expired)";
            std::string exp = Explain::transition(ProcessState::RUNNING, ProcessState::READY, cur.process.name);
            tickEvents.push_back({ev, exp});
            preemptPending = runningIdx;
            runningIdx = -1;
            currentSlice = 0;
        }
    }

    // Step 8: Admissions & Wakeups that occur at the boundary clock = t+1
    for (size_t i = 0; i < processes.size(); ++i) {
        SimProcess& sp = processes[i];
        if (sp.process.state == ProcessState::NEW && sp.process.arrivalTime <= clock) {
            stateManager.changeState(sp.process, ProcessState::READY, "Process Admitted", clock, false);
            readyQueue.push_back(static_cast<int>(i));
            std::string ev = sp.process.name + " (PID " + std::to_string(sp.process.pid) + "): NEW -> READY";
            std::string exp = Explain::transition(ProcessState::NEW, ProcessState::READY, sp.process.name);
            tickEvents.push_back({ev, exp});
        }
    }

    std::vector<int> remWaiting;
    for (int widx : waitingQueue) {
        SimProcess& wp = processes[widx];
        if (wp.ioDoneTime <= clock) {
            stateManager.changeState(wp.process, ProcessState::READY, "I/O Completed", clock, false);
            readyQueue.push_back(widx);
            std::string ev = wp.process.name + " (PID " + std::to_string(wp.process.pid) + "): WAITING -> READY";
            std::string exp = Explain::transition(ProcessState::WAITING, ProcessState::READY, wp.process.name);
            tickEvents.push_back({ev, exp});
        } else {
            remWaiting.push_back(widx);
        }
    }
    waitingQueue = remWaiting;

    // Put preempted RR process at tail of ready queue
    if (preemptPending >= 0) {
        readyQueue.push_back(preemptPending);
    }
}

void StepSimulator::printFinalSummary() const {
    std::cout << "\n================ SIMULATION FINISHED ================\n\n";

    // Gantt Chart
    ScheduleResult res;
    res.timeline = timeline;
    Scheduler::printGanttChart(res);

    // Metrics Table
    std::cout << "\n================ PERFORMANCE METRICS ================\n\n";
    std::cout << "  " << std::left
              << std::setw(6) << "PID"
              << std::setw(12) << "NAME"
              << std::setw(10) << "ARRIVAL"
              << std::setw(8) << "BURST"
              << std::setw(8) << "I/O"
              << std::setw(12) << "COMPLETION"
              << std::setw(10) << "WAITING"
              << std::setw(12) << "TURNAROUND"
              << std::setw(10) << "RESPONSE" << "\n";
    std::cout << "  " << std::string(88, '-') << "\n";

    double totalWaiting = 0, totalTurnaround = 0, totalResponse = 0;
    int totalBusy = 0;
    int n = static_cast<int>(processes.size());

    for (const SimProcess& sp : processes) {
        std::cout << "  " << std::left
                  << std::setw(6) << sp.process.pid
                  << std::setw(12) << sp.process.name
                  << std::setw(10) << sp.process.arrivalTime
                  << std::setw(8) << sp.process.burstTime
                  << std::setw(8) << sp.totalIoTimeSpent
                  << std::setw(12) << sp.process.completionTime
                  << std::setw(10) << sp.process.waitingTime
                  << std::setw(12) << sp.process.turnaroundTime
                  << std::setw(10) << sp.process.responseTime << "\n";

        totalWaiting += sp.process.waitingTime;
        totalTurnaround += sp.process.turnaroundTime;
        totalResponse += (sp.process.responseTime < 0 ? 0 : sp.process.responseTime);
        totalBusy += sp.cpuUsed;
    }

    std::cout << "\n---------------- OVERALL STATISTICS ----------------\n";
    std::cout << std::fixed << std::setprecision(2);
    if (n > 0) {
        std::cout << "  Average Waiting Time    : " << (totalWaiting / n) << "\n";
        std::cout << "  Average Turnaround Time : " << (totalTurnaround / n) << "\n";
        std::cout << "  Average Response Time   : " << (totalResponse / n) << "\n";
    }
    if (clock > 0) {
        std::cout << "  CPU Utilization         : " << (100.0 * totalBusy / clock) << "%\n";
        std::cout << "  Throughput              : " << (static_cast<double>(n) / clock) << " processes/unit time\n";
    }
    std::cout << "  Context Switches        : " << contextSwitches << "\n";
    std::cout << "  Total Elapsed Clock     : " << clock << " units\n";
    std::cout << "=====================================================\n";
    std::cout.unsetf(std::ios::floatfield);
}

void StepSimulator::runInteractive(const std::vector<Process>& existingProcesses) {
    std::cout << "\n======================================================\n";
    std::cout << "        STEP-BY-STEP PROCESS STATE SIMULATOR\n";
    std::cout << "======================================================\n";

    std::vector<PresetProcess> inputData;

    // Choice of initial process workload
    std::cout << "  Select workload source:\n";
    std::cout << "    1. Use existing created processes (" << existingProcesses.size() << " available)\n";
    std::cout << "    2. Load an Educational Scenario Preset\n";
    std::cout << "    0. Cancel\n";

    int sourceChoice = simReadInt("  Choice: ", 0, 2, 1);
    if (sourceChoice == 0) return;

    if (sourceChoice == 2) {
        Presets::printScenarioList();
        int sId = simReadInt("  Select scenario ID (1 - 5): ", 1, 5, 1);
        Scenario sc = Presets::getScenario(sId);
        std::cout << "\n  Loaded Scenario: " << sc.title << "\n";
        std::cout << "  " << sc.description << "\n";
        inputData = sc.processes;
    } else {
        if (existingProcesses.empty()) {
            std::cout << "\n  No existing processes available. Please load a preset or create processes first.\n";
            return;
        }
        std::cout << "\n  Configure I/O burst parameters for existing processes (default: 0 = no I/O):\n";
        for (const Process& p : existingProcesses) {
            std::cout << "  Process PID " << p.pid << " (" << p.name << ", Burst " << p.burstTime << "):\n";
            int ioAfter = simReadInt("    CPU units before requesting I/O (0 for none): ", 0, p.burstTime, 0);
            int ioTime = 0;
            if (ioAfter > 0) {
                ioTime = simReadInt("    I/O wait duration in ticks: ", 1, 100, 2);
            }
            inputData.push_back({p, ioAfter, ioTime});
        }
    }

    if (inputData.empty()) {
        std::cout << "  No processes to simulate.\n";
        return;
    }

    // Algorithm selection
    std::cout << "\n  Select CPU Scheduling Algorithm:\n";
    std::cout << "    1. FCFS (First Come First Serve)\n";
    std::cout << "    2. Round Robin\n";
    std::cout << "    3. SRTF (Shortest Remaining Time First, Preemptive)\n";
    std::cout << "    0. Cancel\n";

    int algoChoice = simReadInt("  Choice: ", 0, 3, 1);
    if (algoChoice == 0) return;

    StepSimulator sim;
    if (algoChoice == 1) {
        sim.algorithm = StepAlgorithm::FCFS;
    } else if (algoChoice == 2) {
        sim.algorithm = StepAlgorithm::ROUND_ROBIN;
        sim.quantum = simReadInt("  Enter time quantum for Round Robin (>= 1): ", 1, 100, 2);
    } else {
        sim.algorithm = StepAlgorithm::SRTF;
    }

    sim.initialize(inputData);

    std::cout << "\n  Simulator initialized. Starting step-by-step clock.\n";

    int autoTicksRemaining = 0;
    bool runToEnd = false;

    // Initial state check / display before first tick
    std::vector<std::pair<std::string, std::string>> initialEvents;
    sim.printSnapshot(initialEvents);

    while (!sim.isCompleted()) {
        if (!runToEnd && autoTicksRemaining <= 0) {
            std::cout << "\n Controls: [N] Next tick | [A] Auto-run N ticks | [R] Run to end | [P] View PCB | [Q] Quit\n";
            std::string cmd = simTrim(simReadLine(" Command [N]: "));
            if (cmd.empty() || cmd == "n" || cmd == "N") {
                // Single step
            } else if (cmd == "a" || cmd == "A") {
                autoTicksRemaining = simReadInt(" Enter number of ticks to auto-run: ", 1, 10000, 5);
            } else if (cmd == "r" || cmd == "R") {
                runToEnd = true;
            } else if (cmd == "p" || cmd == "P") {
                int pid = simReadInt(" Enter PID to view PCB: ", 1, 999999, 1);
                sim.printPcb(pid);
                continue; // Do not advance clock when inspecting PCB
            } else if (cmd == "q" || cmd == "Q") {
                std::cout << "\n  Simulation aborted by user.\n";
                return;
            } else {
                std::cout << "  Unrecognized command. Stepping 1 tick.\n";
            }
        }

        if (autoTicksRemaining > 0) {
            autoTicksRemaining--;
        }

        std::vector<std::pair<std::string, std::string>> tickEvents;
        sim.executeTick(tickEvents);
        sim.printSnapshot(tickEvents);
    }

    sim.printFinalSummary();
}
