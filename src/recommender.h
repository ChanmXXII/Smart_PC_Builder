// Looks at a finished build and suggests changes. Every suggested swap is
// checked with CompatibilityChecker, so it never suggests a part that won't fit.
#pragma once
#include "compatibility.h"
#include <string>
#include <vector>

struct Suggestion {
    std::string kind;        // "warning", "save" or "upgrade"
    std::string title;       // short line
    std::string detail;      // one sentence
    double priceChange = 0;  // negative = cheaper
    int step = -1;           // step to change for "Apply" (-1 = nothing to apply)
    int partId = 0;          // part to put in that step
};

class Recommender {
public:
    static std::vector<Suggestion> analyze(const PCBuild& build, const Database& db);

private:
    static void warnings(const PCBuild& b, std::vector<Suggestion>& out);
    static void savings(const PCBuild& b, const Database& db, std::vector<Suggestion>& out);
    static void upgrades(const PCBuild& b, const Database& db, std::vector<Suggestion>& out);
    static bool stillValid(const PCBuild& b);
};
