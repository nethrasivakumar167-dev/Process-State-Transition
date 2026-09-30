#pragma once
#include <vector>
#include "Scheduler.h"

// ---------------------------------------------------------------------------
// Performance metrics used to compare scheduling algorithms.
//   Turnaround = completion - arrival
//   Waiting    = turnaround - burst
//   Response   = first time on the CPU - arrival
//   CPU util.  = busy time / total elapsed time
//   Throughput = processes finished / total elapsed time
// ---------------------------------------------------------------------------
struct PerformanceSummary {
    double averageWaiting = 0.0;
    double averageTurnaround = 0.0;
    double averageResponse = 0.0;
    double cpuUtilization = 0.0;
    double throughput = 0.0;
    int processCount = 0;
};

class Statistics {
public:
    static PerformanceSummary summarize(const ScheduleResult& result);
    static void printDashboard(const ScheduleResult& result);
};
