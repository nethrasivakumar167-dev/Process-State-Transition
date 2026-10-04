// ===========================================================================
// Process State Transition Simulator
// Operating Systems mini-project (C++17, standard library only)
//
// The program keeps a list of Process Control Blocks and moves them through
// the five classic process states. Every state change goes through the
// StateManager, which rejects transitions the OS model does not allow.
// ===========================================================================
#include <algorithm>
#include <iomanip>
#include <iostream>
#include <limits>
#include <sstream>
#include <string>
#include <vector>

#include "Process.h"
#include "Scheduler.h"
#include "Simulation.h"
#include "StateManager.h"
#include "Statistics.h"
#include "Presets.h"
#include "StepSimulator.h"

// --------------------------- input helpers ---------------------------------
// All user input goes through these functions so bad input can never crash
// the program or leave the stream in a failed state.

static std::string readLine(const std::string& prompt) {
    std::cout << prompt;
    std::string line;
    if (!std::getline(std::cin, line)) {
        std::cin.clear();
        return "";
    }
    return line;
}

static std::string trim(const std::string& s) {
    size_t a = s.find_first_not_of(" \t\r\n");
    if (a == std::string::npos) return "";
    size_t b = s.find_last_not_of(" \t\r\n");
    return s.substr(a, b - a + 1);
}

// Reads an integer in [minValue, maxValue], re-prompting on invalid input.
static int readInt(const std::string& prompt, int minValue, int maxValue) {
    while (true) {
        std::string line = trim(readLine(prompt));
        if (line.empty()) {
            std::cout << "  Input cannot be empty. Please try again.\n";
            continue;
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

static bool readYesNo(const std::string& prompt) {
    while (true) {
        std::string line = trim(readLine(prompt));
        if (line == "y" || line == "Y" || line == "yes" || line == "YES") return true;
        if (line == "n" || line == "N" || line == "no" || line == "NO") return false;
        std::cout << "  Please answer with y or n.\n";
    }
}

// --------------------------- simulator shell -------------------------------

class SimulatorApp {
public:
    void run();

private:
    std::vector<Process> processes;
    StateManager stateManager;
    ScheduleResult lastRun;

    Process* findByPid(int pid);
    void printMenu() const;
    void createProcess();
    void displayAllProcesses() const;
    void performTransition();
    void viewProcessDetails();
    void runScheduler();
    void viewGanttChart() const;
    void viewStatistics() const;
    void runSimulationMode();
    void resetSimulation();
    void runStepSimulator();
    void loadDemoScenario();
};

Process* SimulatorApp::findByPid(int pid) {
    for (Process& p : processes) {
        if (p.pid == pid) return &p;
    }
    return nullptr;
}

void SimulatorApp::printMenu() const {
    std::cout << "\n===============================================\n";
    std::cout << "     PROCESS STATE TRANSITION SIMULATOR\n";
    std::cout << "===============================================\n";
    std::cout << "   1. Create Process\n";
    std::cout << "   2. Display All Processes\n";
    std::cout << "   3. Perform State Transition\n";
    std::cout << "   4. View Process Details\n";
    std::cout << "   5. Run CPU Scheduler\n";
    std::cout << "   6. View Gantt Chart\n";
    std::cout << "   7. View Transition History\n";
    std::cout << "   8. View Performance Statistics\n";
    std::cout << "   9. Run Simulation Mode\n";
    std::cout << "  10. View Process State Diagram\n";
    std::cout << "  11. Reset Simulation\n";
    std::cout << "  12. Step-by-Step Simulator\n";
    std::cout << "  13. Load Demo Scenario\n";
    std::cout << "   0. Exit\n";
    std::cout << "===============================================\n";
    std::cout << "  Processes: " << processes.size()
              << " | Transitions logged: " << stateManager.history().size() << "\n";
}

void SimulatorApp::createProcess() {
    std::cout << "\n---------------- CREATE PROCESS ----------------\n";

    int pid;
    while (true) {
        pid = readInt("  Enter PID (positive integer): ", 1, 999999);
        if (findByPid(pid) != nullptr) {
            std::cout << "  PID " << pid << " already exists. PIDs must be unique.\n";
            continue;
        }
        break;
    }

    std::string name;
    while (true) {
        name = trim(readLine("  Enter process name: "));
        if (name.empty()) {
            std::cout << "  Process name cannot be empty.\n";
            continue;
        }
        break;
    }

    int priority = readInt("  Enter priority (0 - 100): ", 0, 100);
    int arrival = readInt("  Enter arrival time (>= 0): ", 0, 100000);
    int burst = readInt("  Enter CPU burst time (>= 1): ", 1, 100000);

    processes.emplace_back(pid, name, priority, arrival, burst);
    std::cout << "\n  Process created in state NEW:\n";
    std::cout << "  PID " << pid << " (" << name << ")  priority=" << priority
              << "  arrival=" << arrival << "  burst=" << burst << "\n";
    std::cout << "  Tip: use 'Perform State Transition' to admit it (NEW -> READY).\n";
}

void SimulatorApp::displayAllProcesses() const {
    std::cout << "\n---------------- ALL PROCESSES ----------------\n\n";
    if (processes.empty()) {
        std::cout << "  No processes created yet.\n";
        return;
    }
    std::cout << "  " << std::left << std::setw(6) << "PID" << std::setw(12) << "NAME"
              << std::setw(12) << "STATE" << std::setw(10) << "PRIORITY"
              << std::setw(10) << "ARRIVAL" << std::setw(8) << "BURST"
              << std::setw(12) << "REMAINING" << std::setw(12) << "TRANSITIONS" << "\n";
    std::cout << "  " << std::string(82, '-') << "\n";
    for (const Process& p : processes) {
        std::cout << "  " << std::left << std::setw(6) << p.pid << std::setw(12) << p.name
                  << std::setw(12) << stateToString(p.state) << std::setw(10) << p.priority
                  << std::setw(10) << p.arrivalTime << std::setw(8) << p.burstTime
                  << std::setw(12) << p.remainingTime << std::setw(12) << p.transitionCount << "\n";
    }
}

void SimulatorApp::performTransition() {
    std::cout << "\n------------- PERFORM STATE TRANSITION -------------\n";
    if (processes.empty()) {
        std::cout << "  No processes available. Create one first.\n";
        return;
    }
    displayAllProcesses();

    int pid = readInt("\n  Enter PID of the process: ", 1, 999999);
    Process* p = findByPid(pid);
    if (p == nullptr) {
        std::cout << "  No process with PID " << pid << " exists.\n";
        return;
    }

    std::cout << "\n  PID " << p->pid << " is currently in state " << stateToString(p->state) << ".\n";
    std::cout << "  Target state:\n";
    std::cout << "    1. READY\n    2. RUNNING\n    3. WAITING\n    4. TERMINATED\n    0. Cancel\n";
    int choice = readInt("  Choice: ", 0, 4);
    if (choice == 0) return;

    ProcessState target = ProcessState::READY;
    if (choice == 2) target = ProcessState::RUNNING;
    else if (choice == 3) target = ProcessState::WAITING;
    else if (choice == 4) target = ProcessState::TERMINATED;

    std::string reason = trim(readLine("  Reason (press Enter for the default): "));

    std::cout << "\n";
    bool ok = stateManager.changeState(*p, target, reason, -1, true);
    if (ok && target == ProcessState::TERMINATED) {
        p->remainingTime = 0;
    }
}

void SimulatorApp::viewProcessDetails() {
    std::cout << "\n---------------- PROCESS DETAILS ----------------\n";
    if (processes.empty()) {
        std::cout << "  No processes created yet.\n";
        return;
    }
    int pid = readInt("  Enter PID: ", 1, 999999);
    Process* p = findByPid(pid);
    if (p == nullptr) {
        std::cout << "  No process with PID " << pid << " exists.\n";
        return;
    }

    std::cout << "\n  PID               : " << p->pid << "\n";
    std::cout << "  Name              : " << p->name << "\n";
    std::cout << "  Current State     : " << stateToString(p->state) << "\n";
    std::cout << "  Priority          : " << p->priority << "\n";
    std::cout << "  Arrival Time      : " << p->arrivalTime << "\n";
    std::cout << "  CPU Burst Time    : " << p->burstTime << "\n";
    std::cout << "  Remaining Time    : " << p->remainingTime << "\n";
    std::cout << "  Waiting Time      : " << p->waitingTime << "\n";
    std::cout << "  Turnaround Time   : " << p->turnaroundTime << "\n";
    std::cout << "  Response Time     : " << (p->responseTime < 0 ? -1 : p->responseTime) << "\n";
    std::cout << "  State Transitions : " << p->transitionCount << "\n";

    std::cout << "\n  Transition history for this process:\n";
    bool any = false;
    for (const TransitionRecord& r : stateManager.history()) {
        if (r.pid != p->pid) continue;
        any = true;
        std::cout << "    " << stateToString(r.from) << " -> " << stateToString(r.to)
                  << " | " << r.reason << "\n";
    }
    if (!any) std::cout << "    (none yet)\n";
}

void SimulatorApp::runScheduler() {
    std::cout << "\n---------------- CPU SCHEDULER ----------------\n";
    if (processes.empty()) {
        std::cout << "  No processes available. Create some first.\n";
        return;
    }
    std::cout << "    1. FCFS  - First Come First Serve\n";
    std::cout << "    2. SJF   - Shortest Job First (non-preemptive)\n";
    std::cout << "    3. Round Robin\n";
    std::cout << "    4. Priority Scheduling\n";
    std::cout << "    0. Cancel\n";
    int choice = readInt("  Choice: ", 0, 4);
    if (choice == 0) return;

    // Scheduling always runs on copies, so the live process table is untouched.
    if (choice == 1) {
        lastRun = Scheduler::fcfs(processes);
    } else if (choice == 2) {
        lastRun = Scheduler::sjf(processes);
    } else if (choice == 3) {
        int quantum = readInt("  Enter time quantum (>= 1): ", 1, 10000);
        lastRun = Scheduler::roundRobin(processes, quantum);
    } else {
        bool smaller = readYesNo("  Does a SMALLER priority number mean higher priority? (y/n): ");
        lastRun = Scheduler::priorityScheduling(processes, smaller);
    }

    if (!lastRun.valid) {
        std::cout << "  The scheduler could not produce a schedule.\n";
        return;
    }

    Statistics::printDashboard(lastRun);
    Scheduler::printGanttChart(lastRun);
    std::cout << "\n  The state transitions performed during this run:\n";
    for (const TransitionRecord& r : lastRun.transitions.history()) {
        std::cout << "    t=" << r.time << " | PID " << r.pid << " | "
                  << stateToString(r.from) << " -> " << stateToString(r.to)
                  << " | " << r.reason << "\n";
    }
    std::cout << "\n  (your original process data was not modified)\n";
}

void SimulatorApp::viewGanttChart() const {
    if (!lastRun.valid) {
        std::cout << "\n  No schedule available yet. Run the CPU scheduler first.\n";
        return;
    }
    std::cout << "\n  Algorithm: " << lastRun.algorithm << "\n";
    Scheduler::printGanttChart(lastRun);
}

void SimulatorApp::viewStatistics() const {
    Statistics::printDashboard(lastRun);
}

void SimulatorApp::runSimulationMode() {
    std::cout << "\n---------------- SIMULATION MODE ----------------\n";
    if (processes.empty()) {
        std::cout << "  No processes available. Create some first.\n";
        return;
    }
    std::cout << "    1. Automatic simulation (clock driven, includes I/O)\n";
    std::cout << "    2. Manual control (you drive every transition)\n";
    std::cout << "    0. Cancel\n";
    int choice = readInt("  Choice: ", 0, 2);
    if (choice == 0) return;

    if (choice == 1) {
        int quantum = readInt("  Enter time quantum for the dispatcher (>= 1): ", 1, 1000);
        Simulation::runAutomaticSimulation(processes, stateManager, quantum);
        return;
    }

    // Manual mode: repeatedly show the panels and let the user transition.
    while (true) {
        Simulation::printStatusPanel(processes, 0);
        std::vector<int> readyIdx;
        for (size_t i = 0; i < processes.size(); ++i) {
            if (processes[i].state == ProcessState::READY) readyIdx.push_back(static_cast<int>(i));
        }
        Simulation::printReadyQueue(processes, readyIdx);

        if (!readYesNo("\n  Perform another transition? (y/n): ")) break;
        performTransition();
    }
}

void SimulatorApp::resetSimulation() {
    if (processes.empty() && stateManager.history().empty()) {
        std::cout << "\n  Nothing to reset.\n";
        return;
    }
    if (!readYesNo("\n  This deletes all processes and history. Continue? (y/n): ")) {
        std::cout << "  Reset cancelled.\n";
        return;
    }
    processes.clear();
    stateManager.clear();
    lastRun = ScheduleResult{};
    std::cout << "  Simulation reset. All processes and history cleared.\n";
}

void SimulatorApp::runStepSimulator() {
    StepSimulator::runInteractive(processes);
}

void SimulatorApp::loadDemoScenario() {
    std::cout << "\n---------------- LOAD DEMO SCENARIO ----------------\n";
    Presets::printScenarioList();
    int choice = readInt("  Select scenario ID to load (1 - 5, 0 to cancel): ", 0, 5);
    if (choice == 0) return;

    if (!processes.empty()) {
        if (!readYesNo("\n  This will replace your current process list. Continue? (y/n): ")) {
            std::cout << "  Load cancelled.\n";
            return;
        }
    }

    Scenario sc = Presets::getScenario(choice);
    processes = Presets::extractProcesses(sc);
    stateManager.clear();
    lastRun = ScheduleResult{};

    std::cout << "\n  Loaded Scenario " << sc.id << ": " << sc.title << "\n";
    std::cout << "  " << sc.description << "\n";
    std::cout << "  " << processes.size() << " processes loaded into main simulator in state NEW.\n";
}

void SimulatorApp::run() {
    std::cout << "\n  Welcome to the Process State Transition Simulator.\n";
    std::cout << "  Every state change is validated by the transition engine.\n";

    while (true) {
        printMenu();
        int choice = readInt("  Enter your choice: ", 0, 13);
        switch (choice) {
            case 1:  createProcess(); break;
            case 2:  displayAllProcesses(); break;
            case 3:  performTransition(); break;
            case 4:  viewProcessDetails(); break;
            case 5:  runScheduler(); break;
            case 6:  viewGanttChart(); break;
            case 7:  stateManager.printHistory(); break;
            case 8:  viewStatistics(); break;
            case 9:  runSimulationMode(); break;
            case 10: Simulation::printStateDiagram(); break;
            case 11: resetSimulation(); break;
            case 12: runStepSimulator(); break;
            case 13: loadDemoScenario(); break;
            case 0:
                std::cout << "\n  Exiting simulator. Goodbye!\n";
                return;
            default:
                std::cout << "  Invalid choice.\n";
        }
    }
}

int main() {
    SimulatorApp app;
    app.run();
    return 0;
}
