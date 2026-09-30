#include "StateManager.h"
#include <iostream>

bool StateManager::isValidTransition(ProcessState from, ProcessState to) {
    // The transition table of the classic five-state process model.
    switch (from) {
        case ProcessState::NEW:
            return to == ProcessState::READY;                 // admitted
        case ProcessState::READY:
            return to == ProcessState::RUNNING;               // dispatched
        case ProcessState::RUNNING:
            return to == ProcessState::READY ||               // preempted
                   to == ProcessState::WAITING ||             // I/O request
                   to == ProcessState::TERMINATED;            // finished
        case ProcessState::WAITING:
            return to == ProcessState::READY;                 // I/O completed
        case ProcessState::TERMINATED:
            return false;                                     // final state
    }
    return false;
}

std::string StateManager::defaultReason(ProcessState from, ProcessState to) {
    if (from == ProcessState::NEW && to == ProcessState::READY)          return "Process Admitted";
    if (from == ProcessState::READY && to == ProcessState::RUNNING)      return "CPU Allocated";
    if (from == ProcessState::RUNNING && to == ProcessState::READY)      return "CPU Preemption";
    if (from == ProcessState::RUNNING && to == ProcessState::WAITING)    return "I/O Request";
    if (from == ProcessState::WAITING && to == ProcessState::READY)      return "I/O Completed";
    if (from == ProcessState::RUNNING && to == ProcessState::TERMINATED) return "Process Completed";
    return "State Change";
}

bool StateManager::changeState(Process& process,
                              ProcessState to,
                              const std::string& reason,
                              int time,
                              bool verbose) {
    ProcessState from = process.state;

    if (from == to) {
        if (verbose) {
            std::cout << "  [REJECTED] PID " << process.pid << " is already in state "
                      << stateToString(to) << ".\n";
        }
        return false;
    }

    if (!isValidTransition(from, to)) {
        if (verbose) {
            std::cout << "  [INVALID TRANSITION] PID " << process.pid << ": "
                      << stateToString(from) << " -> " << stateToString(to) << "\n";
            if (from == ProcessState::TERMINATED) {
                std::cout << "  Reason: TERMINATED is a final state; the process no longer exists.\n";
            } else {
                std::cout << "  Reason: the OS state model does not allow this move.\n";
            }
        }
        return false;
    }

    std::string text = reason.empty() ? defaultReason(from, to) : reason;

    process.state = to;
    process.transitionCount++;
    records.push_back({process.pid, process.name, from, to, text, time});

    if (verbose) {
        std::cout << "  PID " << process.pid << ": " << stateToString(from)
                  << " -> " << stateToString(to) << "\n"
                  << "  Reason: " << text << "\n";
    }
    return true;
}

void StateManager::printHistory() const {
    std::cout << "\n================ TRANSITION HISTORY ================\n\n";
    if (records.empty()) {
        std::cout << "  No transitions recorded yet.\n";
    }
    for (const TransitionRecord& r : records) {
        std::cout << "  PID " << r.pid << " (" << r.name << ") | "
                  << stateToString(r.from) << " -> " << stateToString(r.to)
                  << " | " << r.reason;
        if (r.time >= 0) std::cout << " | t=" << r.time;
        std::cout << "\n";
    }
    std::cout << "\n===================================================\n";
}
