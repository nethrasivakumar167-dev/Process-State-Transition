#include "Explain.h"

std::string Explain::transition(ProcessState from, ProcessState to, const std::string& processName) {
    std::string prefix = processName.empty() ? "Process" : processName;

    if (from == ProcessState::NEW && to == ProcessState::READY) {
        return prefix + " was admitted by the Long-Term Scheduler and placed into the Ready Queue in main memory.";
    }
    if (from == ProcessState::READY && to == ProcessState::RUNNING) {
        return "CPU dispatcher selected and allocated the CPU to " + prefix + "; it begins executing instructions.";
    }
    if (from == ProcessState::RUNNING && to == ProcessState::READY) {
        return prefix + " was preempted (time quantum expired or higher-priority job arrived). It is returned to the Ready Queue.";
    }
    if (from == ProcessState::RUNNING && to == ProcessState::WAITING) {
        return prefix + " requested an I/O operation. The CPU cannot wait for slow I/O, so the OS moves it to the WAITING queue.";
    }
    if (from == ProcessState::WAITING && to == ProcessState::READY) {
        return prefix + " finished its I/O operation. It is now ready to compute again and re-enters the Ready Queue.";
    }
    if (from == ProcessState::RUNNING && to == ProcessState::TERMINATED) {
        return prefix + " completed all CPU execution. The OS deallocates its memory and marks it TERMINATED.";
    }

    return prefix + " transitioned from " + stateToString(from) + " to " + stateToString(to) + ".";
}
