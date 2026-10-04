#pragma once
#include <string>
#include <vector>
#include "Process.h"

// ---------------------------------------------------------------------------
// A process definition within a scenario preset, including optional I/O timing
// used by the step-by-step simulator.
// ---------------------------------------------------------------------------
struct PresetProcess {
    Process process;
    int ioAfter = 0;  // CPU units run before blocking for I/O (0 = no I/O)
    int ioTime = 0;   // duration spent in WAITING state
};

// ---------------------------------------------------------------------------
// A curated educational scenario for live demonstrations and testing.
// ---------------------------------------------------------------------------
struct Scenario {
    int id;
    std::string title;
    std::string description;
    std::vector<PresetProcess> processes;
};

class Presets {
public:
    static std::vector<Scenario> getAllScenarios();
    static Scenario getScenario(int scenarioId);
    static void printScenarioList();
    static std::vector<Process> extractProcesses(const Scenario& scenario);
};
