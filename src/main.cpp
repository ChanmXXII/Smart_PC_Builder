// Smart PC Architect: pick 8 parts, every choice checked for compatibility,
// then get the total, the power budget and suggestions.
//
//   pc_architect                          interactive console
//   pc_architect info                     JSON: steps + price date
//   pc_architect options STEP [ids...]    JSON: parts for STEP (1-8), checked against the earlier ids
//   pc_architect evaluate ids...          JSON: totals, problems, suggestions
//   add --data DIR to any of them if the data folder isn't found automatically
#include "report.h"
#include <cstdlib>
#include <fstream>
#include <iostream>
#include <sstream>

namespace {

bool fileExists(const std::string& p) { std::ifstream f(p); return (bool)f; }

std::string findDataDir(const std::string& argv0) {
    std::string exeDir = ".";
    size_t slash = argv0.find_last_of("/\\");
    if (slash != std::string::npos) exeDir = argv0.substr(0, slash);
    for (const std::string& d : {std::string("data"), exeDir + "/data", exeDir + "/../data", exeDir + "/../../data"})
        if (fileExists(d + "/prices.csv")) return d;
    return "data";
}

bool parseInt(const std::string& s, int& out) {
    if (s.empty()) return false;
    char* end = nullptr;
    long v = std::strtol(s.c_str(), &end, 10);
    if (*end != '\0') return false;
    out = (int)v;
    return true;
}

int jsonError(const std::string& msg, int code) {
    std::string clean;
    for (char c : msg) clean += (c == '"' || c == '\\') ? '\'' : c;
    std::cout << "{\"error\":\"" << clean << "\"}\n";
    return code;
}

// ------------------------------------------------------------ interactive console
int runConsole(const Database& db) {
    std::cout << "============================================================\n"
              << "  SMART PC ARCHITECT  (prices as of " << db.pricesDate << ")\n"
              << "============================================================\n"
              << "Pick one part per step. Locked parts show why they don't fit.\n"
              << "Type the number, 'b' to go back a step, or 'q' to quit.\n";
    PCBuild build;
    int step = 0;
    while (step < StepCount) {
        Step s = (Step)step;
        PCBuild earlier;
        for (int i = 0; i < step; ++i) setPart(earlier, (Step)i, getPart(build, (Step)i));

        std::cout << "\n[STEP " << step + 1 << "/8] " << stepName(s);
        if (s == StepPSU) std::cout << "  (your build needs about " << earlier.recommendedPsuWatts() << " W)";
        std::cout << "\n";
        std::vector<const Component*> parts = partsForStep(db, s);
        for (const Component* p : parts) {
            Check c = CompatibilityChecker::check(s, *p, earlier);
            char buf[200];
            if (c.ok)
                std::snprintf(buf, sizeof buf, "  %2d. %-46.46s $%8.2f\n", p->id, p->name.c_str(), p->price);
            else
                std::snprintf(buf, sizeof buf, "   -  %-46.46s  locked: %s\n", p->name.c_str(), c.reason.c_str());
            std::cout << buf;
        }

        while (true) {
            std::cout << "Your pick: " << std::flush;
            std::string input;
            if (!std::getline(std::cin, input)) { std::cout << "\nBye!\n"; return 0; }
            while (!input.empty() && (input.back() == ' ' || input.back() == '\r')) input.pop_back();
            if (input == "q") { std::cout << "Bye!\n"; return 0; }
            if (input == "b") {
                if (step > 0) { --step; setPart(build, (Step)step, nullptr); }
                break;
            }
            int id;
            const Component* chosen = nullptr;
            if (parseInt(input, id))
                for (const Component* p : parts) if (p->id == id) chosen = p;
            if (!chosen) { std::cout << "Type one of the numbers above.\n"; continue; }
            Check c = CompatibilityChecker::check(s, *chosen, earlier);
            if (!c.ok) { std::cout << "That one is locked: " << c.reason << ". Pick another.\n"; continue; }
            setPart(build, s, chosen);
            ++step;
            break;
        }
    }
    printReport(std::cout, db, build);
    return 0;
}

}  // namespace

int main(int argc, char** argv) {
    std::vector<std::string> args;
    std::string dataDir;
    for (int i = 1; i < argc; ++i) {
        std::string a = argv[i];
        if (a == "--data" && i + 1 < argc) dataDir = argv[++i];
        else args.push_back(a);
    }
    if (dataDir.empty()) dataDir = findDataDir(argv[0]);

    Database db;
    std::string error;
    if (!db.load(dataDir, error)) {
        if (args.empty()) { std::cerr << "Could not load the parts data: " << error << "\n"; return 2; }
        return jsonError(error, 2);
    }

    if (args.empty()) return runConsole(db);

    const std::string mode = args[0];
    std::vector<int> ids;
    for (size_t i = 1; i < args.size(); ++i) {
        int v;
        if (!parseInt(args[i], v)) return jsonError("Not a number: " + args[i], 1);
        ids.push_back(v);
    }

    if (mode == "info") { std::cout << infoJson(db) << "\n"; return 0; }

    if (mode == "options") {
        if (ids.empty() || ids[0] < 1 || ids[0] > StepCount) return jsonError("Usage: options STEP(1-8) [earlier ids...]", 1);
        Step step = (Step)(ids[0] - 1);
        std::vector<int> earlierIds(ids.begin() + 1, ids.end());
        if ((int)earlierIds.size() != step) return jsonError("Step " + std::to_string(step + 1) + " needs " + std::to_string(step) + " earlier ids", 1);
        PCBuild earlier;
        if (!buildFromIds(db, earlierIds, earlier, error)) return jsonError(error, 3);
        std::cout << optionsJson(db, step, earlier) << "\n";
        return 0;
    }

    if (mode == "evaluate") {
        PCBuild build;
        if (!buildFromIds(db, ids, build, error)) return jsonError(error, 3);
        std::cout << evaluateJson(db, build) << "\n";
        return 0;
    }

    if (mode == "report") {   // same as evaluate, as text
        PCBuild build;
        if (!buildFromIds(db, ids, build, error)) { std::cerr << error << "\n"; return 3; }
        printReport(std::cout, db, build);
        return 0;
    }

    return jsonError("Unknown command: " + mode + " (use info, options, evaluate or report)", 1);
}
