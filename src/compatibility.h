// The only place the compatibility rules live. The console, the desktop app and
// the final check all use these functions, so they can never disagree.
#pragma once
#include "database.h"
#include <string>
#include <vector>

// The 8 steps, in the order you pick parts. A part is only checked against the steps before it.
enum Step { StepCPU, StepBoard, StepRAM, StepSSD, StepGPU, StepCooler, StepCase, StepPSU, StepCount };

const char* stepName(Step s);   // "CPU", "Motherboard", ...

struct Check {
    bool ok = true;
    std::string reason;   // why it's locked, empty when ok
};

class CompatibilityChecker {
public:
    // Can `part` (a part of the step's type) go into a build that already has the earlier steps?
    static Check check(Step step, const Component& part, const PCBuild& earlier);

    // Every problem in a full or partial build ("Motherboard: ...").
    static std::vector<std::string> problems(const PCBuild& build);

private:
    static Check board(const Motherboard& m, const PCBuild& b);
    static Check ram(const RAM& r, const PCBuild& b);
    static Check pcCase(const Case& c, const PCBuild& b);
    static Check psu(const PSU& p, const PCBuild& b);
};

// All parts for one step, as base-class pointers.
std::vector<const Component*> partsForStep(const Database& db, Step step);

// Puts the picked part into the build's slot for that step.
void setPart(PCBuild& build, Step step, const Component* part);
const Component* getPart(const PCBuild& build, Step step);

// Builds a PCBuild from part ids in step order (fewer than 8 ids = partial build).
// Returns false with an error if an id doesn't exist.
bool buildFromIds(const Database& db, const std::vector<int>& ids, PCBuild& build, std::string& error);
