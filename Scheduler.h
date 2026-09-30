#pragma once
#include <string>
#include <vector>
#include "Process.h"
#include "StateManager.h"

// One CPU time slice shown in the Gantt chart.
struct GanttSlice {
    int pid;            // -1 means the CPU was idle
    std::string label;  // process name or "IDLE"
    int start;
    int end;
};

// Result of running one scheduling algorithm on a *copy* of the process list,
// so the user's original data is never modified.
struct ScheduleResult {
    std::string algorithm;
    std::vector<Process> processes;   // copies carrying the computed statistics
    std::vector<GanttSlice> timeline;
    StateManager transitions;         // transitions performed during the run
    int busyTime = 0;
    int startTime = 0;
    int endTime = 0;
    bool valid = false;
};

// ---------------------------------------------------------------------------
// CPU scheduling algorithms. Each one drives the state machine:
// NEW -> READY on arrival, READY -> RUNNING on dispatch,
// RUNNING -> READY on preemption, RUNNING -> TERMINATED on completion.
// ---------------------------------------------------------------------------
class Scheduler {
public:
    static ScheduleResult fcfs(const std::vector<Process>& input);
    static ScheduleResult sjf(const std::vector<Process>& input);
    static ScheduleResult priorityScheduling(const std::vector<Process>& input, bool smallerIsHigher);
    static ScheduleResult roundRobin(const std::vector<Process>& input, int quantum);

    static void printGanttChart(const ScheduleResult& result);
    static void printResultTable(const ScheduleResult& result);
};
