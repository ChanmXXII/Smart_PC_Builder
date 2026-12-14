#include "compatibility.h"

const char* stepName(Step s) {
    static const char* names[] = {"CPU", "Motherboard", "RAM", "SSD", "GPU", "Cooler", "Case", "PSU"};
    return (s >= 0 && s < StepCount) ? names[s] : "?";
}

Check CompatibilityChecker::board(const Motherboard& m, const PCBuild& b) {
    if (b.cpu && m.socket != b.cpu->socket)
        return {false, "Socket " + m.socket + ", your CPU needs " + b.cpu->socket};
    return {};
}

Check CompatibilityChecker::ram(const RAM& r, const PCBuild& b) {
    if (b.board && r.gen != b.board->ramGen)
        return {false, "Your board takes " + toString(b.board->ramGen)};
    return {};
}

Check CompatibilityChecker::pcCase(const Case& c, const PCBuild& b) {
    if (b.board && b.board->formFactor > c.maxBoard)
        return {false, "Too small for an " + toString(b.board->formFactor) + " board"};
    if (b.gpu && b.gpu->lengthMm > c.maxGpuMm)
        return {false, "GPU is " + std::to_string(b.gpu->lengthMm) + " mm, case fits " + std::to_string(c.maxGpuMm) + " mm"};
    if (b.cooler && b.cooler->isLiquid() && b.cooler->radiatorMm > c.maxRadiatorMm)
        return {false, c.maxRadiatorMm == 0 ? std::string("No room for a liquid cooler")
                                            : "Fits radiators up to " + std::to_string(c.maxRadiatorMm) + " mm"};
    return {};
}

Check CompatibilityChecker::psu(const PSU& p, const PCBuild& b) {
    if (b.pcCase && b.pcCase->psuSize == PsuSize::SFX && p.size != PsuSize::SFX)
        return {false, "Your case needs an SFX power supply"};
    int need = b.recommendedPsuWatts();
    if (p.wattage < need)
        return {false, "Need at least " + std::to_string(need) + " W"};
    return {};
}

Check CompatibilityChecker::check(Step step, const Component& part, const PCBuild& earlier) {
    switch (step) {
        case StepBoard: return board(static_cast<const Motherboard&>(part), earlier);
        case StepRAM:   return ram(static_cast<const RAM&>(part), earlier);
        case StepCase:  return pcCase(static_cast<const Case&>(part), earlier);
        case StepPSU:   return psu(static_cast<const PSU&>(part), earlier);
        default:        return {};   // CPU, SSD, GPU and cooler fit anything picked before them
    }
}

std::vector<std::string> CompatibilityChecker::problems(const PCBuild& build) {
    std::vector<std::string> out;
    PCBuild earlier;
    for (int s = 0; s < StepCount; ++s) {
        const Component* part = getPart(build, (Step)s);
        if (!part) continue;
        Check c = check((Step)s, *part, earlier);
        if (!c.ok) out.push_back(std::string(stepName((Step)s)) + ": " + c.reason);
        setPart(earlier, (Step)s, part);
    }
    return out;
}

template <class T>
static std::vector<const Component*> pointers(const std::vector<T>& list) {
    std::vector<const Component*> out;
    for (const T& item : list) out.push_back(&item);
    return out;
}

std::vector<const Component*> partsForStep(const Database& db, Step step) {
    switch (step) {
        case StepCPU:    return pointers(db.cpus);
        case StepBoard:  return pointers(db.boards);
        case StepRAM:    return pointers(db.rams);
        case StepSSD:    return pointers(db.ssds);
        case StepGPU:    return pointers(db.gpus);
        case StepCooler: return pointers(db.coolers);
        case StepCase:   return pointers(db.cases);
        case StepPSU:    return pointers(db.psus);
        default:         return {};
    }
}

void setPart(PCBuild& b, Step step, const Component* p) {
    switch (step) {
        case StepCPU:    b.cpu = static_cast<const CPU*>(p); break;
        case StepBoard:  b.board = static_cast<const Motherboard*>(p); break;
        case StepRAM:    b.ram = static_cast<const RAM*>(p); break;
        case StepSSD:    b.ssd = static_cast<const SSD*>(p); break;
        case StepGPU:    b.gpu = static_cast<const GPU*>(p); break;
        case StepCooler: b.cooler = static_cast<const Cooler*>(p); break;
        case StepCase:   b.pcCase = static_cast<const Case*>(p); break;
        case StepPSU:    b.psu = static_cast<const PSU*>(p); break;
        default: break;
    }
}

const Component* getPart(const PCBuild& b, Step step) {
    switch (step) {
        case StepCPU:    return b.cpu;
        case StepBoard:  return b.board;
        case StepRAM:    return b.ram;
        case StepSSD:    return b.ssd;
        case StepGPU:    return b.gpu;
        case StepCooler: return b.cooler;
        case StepCase:   return b.pcCase;
        case StepPSU:    return b.psu;
        default:         return nullptr;
    }
}

bool buildFromIds(const Database& db, const std::vector<int>& ids, PCBuild& build, std::string& error) {
    if (ids.size() > StepCount) { error = "Too many parts (max 8)"; return false; }
    for (size_t s = 0; s < ids.size(); ++s) {
        const Component* found = nullptr;
        for (const Component* p : partsForStep(db, (Step)s))
            if (p->id == ids[s]) { found = p; break; }
        if (!found) {
            error = std::string("No ") + stepName((Step)s) + " with id " + std::to_string(ids[s]);
            return false;
        }
        setPart(build, (Step)s, found);
    }
    return true;
}
