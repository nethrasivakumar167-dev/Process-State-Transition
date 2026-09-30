#include "Statistics.h"
#include <iomanip>
#include <iostream>

PerformanceSummary Statistics::summarize(const ScheduleResult& result) {
    PerformanceSummary s;
    s.processCount = static_cast<int>(result.processes.size());
    if (s.processCount == 0) return s;

    long long waiting = 0, turnaround = 0, response = 0;
    for (const Process& p : result.processes) {
        waiting += p.waitingTime;
        turnaround += p.turnaroundTime;
        response += (p.responseTime < 0 ? 0 : p.responseTime);
    }

    s.averageWaiting = static_cast<double>(waiting) / s.processCount;
    s.averageTurnaround = static_cast<double>(turnaround) / s.processCount;
    s.averageResponse = static_cast<double>(response) / s.processCount;

    int elapsed = result.endTime - result.startTime;
    if (elapsed > 0) {
        s.cpuUtilization = 100.0 * result.busyTime / elapsed;
        s.throughput = static_cast<double>(s.processCount) / elapsed;
    }
    return s;
}

void Statistics::printDashboard(const ScheduleResult& result) {
    if (!result.valid) {
        std::cout << "\n  No scheduling run available. Use 'Run CPU Scheduler' first.\n";
        return;
    }

    PerformanceSummary s = summarize(result);

    Scheduler::printResultTable(result);

    std::cout << "\n================ PERFORMANCE =================\n\n";
    std::cout << std::fixed << std::setprecision(2);
    std::cout << "  Average Waiting Time    : " << s.averageWaiting << "\n";
    std::cout << "  Average Turnaround Time : " << s.averageTurnaround << "\n";
    std::cout << "  Average Response Time   : " << s.averageResponse << "\n";
    std::cout << "  CPU Utilization         : " << s.cpuUtilization << "%\n";
    std::cout << "  Throughput              : " << s.throughput << " processes/unit time\n";
    std::cout << "  Total Elapsed Time      : " << (result.endTime - result.startTime) << " units\n";
    std::cout << "  Total CPU Busy Time     : " << result.busyTime << " units\n";
    std::cout << "\n==============================================\n";
    std::cout.unsetf(std::ios::floatfield);
}
