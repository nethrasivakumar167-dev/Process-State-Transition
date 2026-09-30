#pragma once
#include <string>

// ---------------------------------------------------------------------------
// The five classic process states used by most operating systems textbooks.
// A process is "born" in NEW and always finishes in TERMINATED.
// ---------------------------------------------------------------------------
enum class ProcessState { NEW, READY, RUNNING, WAITING, TERMINATED };

std::string stateToString(ProcessState state);

// ---------------------------------------------------------------------------
// The Process Control Block (PCB). In a real kernel this structure also holds
// register contents, memory maps and open file tables.
// ---------------------------------------------------------------------------
class Process {
public:
    int pid;
    std::string name;
    ProcessState state;
    int priority;
    int arrivalTime;
    int burstTime;      // total CPU time the process needs
    int remainingTime;  // CPU time still required

    // Statistics filled in by the scheduler / simulation
    int completionTime;
    int waitingTime;
    int turnaroundTime;
    int responseTime;      // -1 until the process runs for the first time
    int transitionCount;   // how many state changes this process performed

    Process(int pid, const std::string& name, int priority, int arrivalTime, int burstTime);

    // Restore the process so a different scheduling algorithm can be tested
    // on an identical starting point.
    void resetRuntimeStats();
};
