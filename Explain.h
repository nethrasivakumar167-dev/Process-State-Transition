#pragma once
#include <string>
#include "Process.h"

// ---------------------------------------------------------------------------
// Beginner-friendly explanations of process state transitions for students
// and educational demonstrations.
// ---------------------------------------------------------------------------
class Explain {
public:
    static std::string transition(ProcessState from, ProcessState to, const std::string& processName = "");
};
