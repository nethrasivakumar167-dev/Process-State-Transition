#pragma once
#include <vector>
#include <string>
#include <deque>
#include "Process.h"
#include "StateManager.h"
#include "Scheduler.h"
#include "Presets.h"

// ---------------------------------------------------------------------------
// Step-by-Step Interactive Simulator.
// Uses a wrapper struct for processes to hold I/O timings, simulated registers,
// program counter, and CPU usage without modifying the core Process class.
// ---------------------------------------------------------------------------
enum class StepAlgorithm { FCFS, ROUND_ROBIN, SRTF };

struct SimProcess {
    Process process;
    int ioAfter = 0;           // CPU units run before requesting I/O (0 = no I/O)
    int ioTime = 0;            // Duration spent in WAITING state
    int cpuUsed = 0;           // Total CPU units consumed so far
    int cpuRunBeforeIo = 0;    // CPU units executed in current CPU burst
    bool ioTriggered = false;  // True if I/O has already been requested
    int ioDoneTime = -1;       // Clock tick when I/O completes
    int totalIoTimeSpent = 0;  // Total time spent in WAITING state

    // Educational PCB fields
    int programCounter = 100;
    int regAx = 0;
    int regBx = 0;
    int regCx = 0;

    SimProcess(const Process& p, int ioAfter = 0, int ioTime = 0);
    void updateRegisters(int contextSwitchId);
};

class StepSimulator {
public:
    static void runInteractive(const std::vector<Process>& existingProcesses);

private:
    StepAlgorithm algorithm = StepAlgorithm::FCFS;
    int quantum = 2;
    int clock = 0;
    int contextSwitches = 0;
    int runningIdx = -1;       // Index in processes vector of currently running process (-1 = IDLE)
    int lastRunningPid = -1;   // For context switch detection
    int currentSlice = 0;      // Ticks current process has run in current slice (for RR)

    std::vector<SimProcess> processes;
    std::deque<int> readyQueue;
    std::vector<int> waitingQueue;
    StateManager stateManager;
    std::vector<GanttSlice> timeline;

    void initialize(const std::vector<PresetProcess>& initialData);
    void executeTick(std::vector<std::pair<std::string, std::string>>& tickEvents);
    void printSnapshot(const std::vector<std::pair<std::string, std::string>>& tickEvents) const;
    void printPcb(int pid) const;
    void printFinalSummary() const;
    bool isCompleted() const;
};
