#include "report.h"
#include <cstdio>
#include <sstream>

namespace {

std::string esc(const std::string& s) {
    std::string o = "\"";
    for (char c : s) {
        switch (c) {
            case '"': o += "\\\""; break;
            case '\\': o += "\\\\"; break;
            case '\n': o += "\\n"; break;
            case '\t': o += "\\t"; break;
            default:
                if ((unsigned char)c < 0x20) { char b[8]; std::snprintf(b, sizeof b, "\\u%04x", c); o += b; }
                else o += c;
        }
    }
    return o + "\"";
}

std::string num(double v) {
    char b[32];
    std::snprintf(b, sizeof b, "%.2f", v);
    return b;
}

std::string money(double v) { return "$" + num(v); }

bool complete(const PCBuild& b) {
    for (int s = 0; s < StepCount; ++s)
        if (!getPart(b, (Step)s)) return false;
    return true;
}

}  // namespace

std::string infoJson(const Database& db) {
    std::ostringstream o;
    o << "{\"pricesDate\":" << esc(db.pricesDate) << ",\"steps\":[";
    for (int s = 0; s < StepCount; ++s) o << (s ? "," : "") << esc(stepName((Step)s));
    o << "]}";
    return o.str();
}

std::string optionsJson(const Database& db, Step step, const PCBuild& earlier) {
    std::ostringstream o;
    o << "{\"step\":" << esc(stepName(step)) << ",\"parts\":[";
    bool first = true;
    for (const Component* p : partsForStep(db, step)) {
        Check c = CompatibilityChecker::check(step, *p, earlier);
        o << (first ? "" : ",") << "{\"id\":" << p->id << ",\"name\":" << esc(p->name)
          << ",\"price\":" << num(p->price) << ",\"power\":" << p->powerDraw << ",\"tier\":" << p->perfTier
          << ",\"details\":" << esc(p->details()) << ",\"locked\":" << (c.ok ? "false" : "true")
          << ",\"reason\":" << esc(c.reason) << "}";
        first = false;
    }
    o << "]}";
    return o.str();
}

std::string evaluateJson(const Database& db, const PCBuild& b) {
    std::vector<std::string> problems = CompatibilityChecker::problems(b);
    bool full = complete(b);
    std::ostringstream o;
    o << "{\"complete\":" << (full ? "true" : "false") << ",\"ok\":" << (problems.empty() ? "true" : "false")
      << ",\"totalPrice\":" << num(b.totalPrice()) << ",\"load\":" << b.totalPowerDraw()
      << ",\"recommendedPsu\":" << b.recommendedPsuWatts() << ",\"psu\":" << (b.psu ? b.psu->wattage : 0)
      << ",\"score\":" << (b.cpu && b.gpu && b.ram && b.ssd ? b.performanceScore() : 0)
      << ",\"pricesDate\":" << esc(db.pricesDate) << ",\"problems\":[";
    for (size_t i = 0; i < problems.size(); ++i) o << (i ? "," : "") << esc(problems[i]);
    o << "],\"suggestions\":[";
    if (full && problems.empty()) {
        std::vector<Suggestion> s = Recommender::analyze(b, db);
        for (size_t i = 0; i < s.size(); ++i)
            o << (i ? "," : "") << "{\"kind\":" << esc(s[i].kind) << ",\"title\":" << esc(s[i].title)
              << ",\"detail\":" << esc(s[i].detail) << ",\"priceChange\":" << num(s[i].priceChange) << ",\"step\":" << s[i].step
              << ",\"partId\":" << s[i].partId << "}";
    }
    o << "]}";
    return o.str();
}

void printReport(std::ostream& out, const Database& db, const PCBuild& b) {
    const std::string line(72, '=');
    out << "\n" << line << "\n  YOUR BUILD\n" << line << "\n";
    for (int s = 0; s < StepCount; ++s) {
        const Component* p = getPart(b, (Step)s);
        if (!p) continue;
        char buf[256];
        std::snprintf(buf, sizeof buf, "  %-12s %-46.46s %10s\n", stepName((Step)s), p->name.c_str(), money(p->price).c_str());
        out << buf;
    }
    out << std::string(72, '-') << "\n";
    out << "  Total price:        " << money(b.totalPrice()) << "  (prices as of " << db.pricesDate << ")\n";
    out << "  Power at full load: " << b.totalPowerDraw() << " W  (PSU " << (b.psu ? b.psu->wattage : 0)
        << " W, recommended " << b.recommendedPsuWatts() << " W)\n";
    out << "  Performance score:  " << b.performanceScore() << "/100  (your weakest of CPU, GPU, RAM, SSD)\n";

    std::vector<std::string> problems = CompatibilityChecker::problems(b);
    for (const std::string& p : problems) out << "  PROBLEM: " << p << "\n";
    if (!problems.empty() || !complete(b)) { out << line << "\n"; return; }

    std::vector<Suggestion> sugg = Recommender::analyze(b, db);
    out << line << "\n  SUGGESTIONS\n" << line << "\n";
    if (sugg.empty()) out << "  Nothing to change: this build is well balanced for the price.\n";
    for (const Suggestion& s : sugg) {
        const char* tag = s.kind == "warning" ? "[!]" : s.kind == "save" ? "[$]" : "[+]";
        out << "  " << tag << " " << s.title << "\n      " << s.detail << "\n";
    }
    out << line << "\n";
}
