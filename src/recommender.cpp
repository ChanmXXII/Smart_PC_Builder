#include "recommender.h"
#include <cmath>
#include <cstdio>
#include <cstdlib>

static std::string money(double v) {
    char buf[32];
    std::snprintf(buf, sizeof buf, "$%.2f", std::fabs(v));
    return buf;
}

bool Recommender::stillValid(const PCBuild& b) {
    return CompatibilityChecker::problems(b).empty();
}

void Recommender::warnings(const PCBuild& b, std::vector<Suggestion>& out) {
    int gap = b.cpu->perfTier - b.gpu->perfTier;
    if (gap >= 40)
        out.push_back({"warning", "GPU is holding this build back",
                       "Your CPU is much stronger than your GPU (tier " + std::to_string(b.cpu->perfTier) + " vs " +
                       std::to_string(b.gpu->perfTier) + "). For gaming, a cheaper CPU and a better GPU would be faster."});
    else if (gap <= -40)
        out.push_back({"warning", "CPU is holding this build back",
                       "Your GPU is much stronger than your CPU (tier " + std::to_string(b.gpu->perfTier) + " vs " +
                       std::to_string(b.cpu->perfTier) + "). A better CPU will let the GPU reach its full speed."});

    if (b.cooler->capacityW < b.cpu->powerDraw)
        out.push_back({"warning", "Cooler is too weak for this CPU",
                       "The CPU can draw " + std::to_string(b.cpu->powerDraw) + " W but the cooler handles about " +
                       std::to_string(b.cooler->capacityW) + " W, so the CPU will slow down under heavy load."});
}

void Recommender::savings(const PCBuild& b, const Database& db, std::vector<Suggestion>& out) {
    // Cheaper motherboard: same CPU performance, maybe fewer features.
    const Motherboard* bestBoard = nullptr;
    for (const Motherboard& m : db.boards) {
        if (m.price >= b.board->price - 20) continue;
        PCBuild t = b; t.board = &m;
        if (stillValid(t) && (!bestBoard || m.price < bestBoard->price)) bestBoard = &m;
    }
    if (bestBoard)
        out.push_back({"save", "Cheaper motherboard: " + bestBoard->name,
                       "Saves " + money(b.board->price - bestBoard->price) + ". Same CPU performance, with a " +
                       bestBoard->chipset + " chipset instead of " + b.board->chipset + " (fewer extras).",
                       bestBoard->price - b.board->price, StepBoard, bestBoard->id});

    // Cheaper RAM with the same or more capacity and at least the same speed.
    const RAM* bestRam = nullptr;
    for (const RAM& r : db.rams) {
        if (r.price > b.ram->price - 10 || r.capacityGb < b.ram->capacityGb || r.perfTier < b.ram->perfTier) continue;
        PCBuild t = b; t.ram = &r;
        if (stillValid(t) && (!bestRam || r.price < bestRam->price)) bestRam = &r;
    }
    if (bestRam)
        out.push_back({"save", "Cheaper RAM: " + bestRam->name,
                       "Saves " + money(b.ram->price - bestRam->price) + " with the same capacity and speed.",
                       bestRam->price - b.ram->price, StepRAM, bestRam->id});

    // Smaller power supply that still has 25% headroom.
    const PSU* bestPsu = nullptr;
    for (const PSU& p : db.psus) {
        if (p.price >= b.psu->price - 20) continue;
        PCBuild t = b; t.psu = &p;
        if (stillValid(t) && (!bestPsu || p.price < bestPsu->price)) bestPsu = &p;
    }
    if (bestPsu)
        out.push_back({"save", "Smaller power supply: " + bestPsu->name,
                       "Saves " + money(b.psu->price - bestPsu->price) + ". Your build needs about " +
                       std::to_string(b.recommendedPsuWatts()) + " W including headroom.",
                       bestPsu->price - b.psu->price, StepPSU, bestPsu->id});
}

void Recommender::upgrades(const PCBuild& b, const Database& db, std::vector<Suggestion>& out) {
    // Biggest CPU jump for $100 or less that still fits the board and the PSU.
    const CPU* bestCpu = nullptr;
    for (const CPU& c : db.cpus) {
        double diff = c.price - b.cpu->price;
        if (diff <= 0 || diff > 100 || c.perfTier <= b.cpu->perfTier) continue;
        PCBuild t = b; t.cpu = &c;
        if (stillValid(t) && (!bestCpu || c.perfTier > bestCpu->perfTier)) bestCpu = &c;
    }
    if (bestCpu) {
        std::string note = bestCpu->powerDraw > b.cooler->capacityW ? " It would also need a stronger cooler." : "";
        out.push_back({"upgrade", "CPU upgrade: " + bestCpu->name,
                       "+" + money(bestCpu->price - b.cpu->price) + " raises the CPU tier from " +
                       std::to_string(b.cpu->perfTier) + " to " + std::to_string(bestCpu->perfTier) + "." + note,
                       bestCpu->price - b.cpu->price, StepCPU, bestCpu->id});
    }

    // Biggest GPU jump for $100 or less that still fits the case and the PSU.
    const GPU* bestGpu = nullptr;
    for (const GPU& g : db.gpus) {
        double diff = g.price - b.gpu->price;
        if (diff <= 0 || diff > 100 || g.perfTier <= b.gpu->perfTier) continue;
        PCBuild t = b; t.gpu = &g;
        if (stillValid(t) && (!bestGpu || g.perfTier > bestGpu->perfTier)) bestGpu = &g;
    }
    if (bestGpu)
        out.push_back({"upgrade", "GPU upgrade: " + bestGpu->name,
                       "+" + money(bestGpu->price - b.gpu->price) + " raises the GPU tier from " +
                       std::to_string(b.gpu->perfTier) + " to " + std::to_string(bestGpu->perfTier) + ".",
                       bestGpu->price - b.gpu->price, StepGPU, bestGpu->id});
}

std::vector<Suggestion> Recommender::analyze(const PCBuild& build, const Database& db) {
    std::vector<Suggestion> out;
    warnings(build, out);
    savings(build, db, out);
    upgrades(build, db, out);
    return out;
}
