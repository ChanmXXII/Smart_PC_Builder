// Turns engine results into JSON (for the desktop app) or plain text (for the console).
#pragma once
#include "recommender.h"
#include <ostream>
#include <string>

// {"pricesDate": ..., "steps": [...]}
std::string infoJson(const Database& db);

// Parts for one step, each with "locked" and "reason", checked against the earlier picks.
std::string optionsJson(const Database& db, Step step, const PCBuild& earlier);

// Totals, problems and suggestions for a build (full or partial).
std::string evaluateJson(const Database& db, const PCBuild& build);

// The same report as readable text.
void printReport(std::ostream& out, const Database& db, const PCBuild& build);
