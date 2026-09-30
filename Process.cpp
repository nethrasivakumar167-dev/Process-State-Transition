#include "Process.h"

std::string stateToString(ProcessState state) {
    switch (state) {
        case ProcessState::NEW:        return "NEW";
        case ProcessState::READY:      return "READY";
        case ProcessState::RUNNING:    return "RUNNING";
        case ProcessState::WAITING:    return "WAITING";
        case ProcessState::TERMINATED: return "TERMINATED";
    }
    return "UNKNOWN";
}

Process::Process(int pid, const std::string& name, int priority, int arrivalTime, int burstTime)
    : pid(pid),
      name(name),
      state(ProcessState::NEW),   // every process starts in NEW
      priority(priority),
      arrivalTime(arrivalTime),
      burstTime(burstTime),
      remainingTime(burstTime),
      completionTime(0),
      waitingTime(0),
      turnaroundTime(0),
      responseTime(-1),
      transitionCount(0) {}

void Process::resetRuntimeStats() {
    state = ProcessState::NEW;
    remainingTime = burstTime;
    completionTime = 0;
    waitingTime = 0;
    turnaroundTime = 0;
    responseTime = -1;
    transitionCount = 0;
}
