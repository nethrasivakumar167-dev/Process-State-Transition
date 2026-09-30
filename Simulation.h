#pragma once
#include <vector>
#include "Process.h"
#include "StateManager.h"

// ---------------------------------------------------------------------------
// Automatic lifecycle simulation: a round-robin dispatcher plus deterministic
// I/O behaviour, so the user can watch processes move between all five states
// as the simulation clock advances.
// ---------------------------------------------------------------------------
class Simulation {
public:
    // Runs the whole lifecycle on copies of the processes and prints a
    // chronological trace, a status panel and the ready queue at each step.
    static void runAutomaticSimulation(const std::vector<Process>& input,
                                       StateManager& log,
                                       int quantum = 2);

    // Helper panels reused by the menu.
    static void printStatusPanel(const std::vector<Process>& processes, int clock);
    static void printReadyQueue(const std::vector<Process>& processes,
                                const std::vector<int>& queue);
    static void printStateDiagram();
};
