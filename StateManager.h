#pragma once
#include <string>
#include <vector>
#include "Process.h"

// One line of the transition log.
struct TransitionRecord {
    int pid;
    std::string name;
    ProcessState from;
    ProcessState to;
    std::string reason;
    int time;  // simulation clock value, -1 when transition was manual
};

// ---------------------------------------------------------------------------
// The heart of the project: the state transition engine.
// Nothing in this program is allowed to assign a state directly; every change
// must pass through changeState(), which validates it first.
// ---------------------------------------------------------------------------
class StateManager {
public:
    // Returns true only for the transitions the OS state model permits.
    static bool isValidTransition(ProcessState from, ProcessState to);

    // Human readable explanation used when the caller does not supply one.
    static std::string defaultReason(ProcessState from, ProcessState to);

    // Validates, applies and records the transition.
    // Returns false (and prints an error when verbose) for illegal moves.
    bool changeState(Process& process,
                     ProcessState to,
                     const std::string& reason = "",
                     int time = -1,
                     bool verbose = true);

    const std::vector<TransitionRecord>& history() const { return records; }
    void printHistory() const;
    void clear() { records.clear(); }

private:
    std::vector<TransitionRecord> records;
};
