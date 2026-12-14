#include "database.h"
#include <fstream>
#include <map>
#include <stdexcept>

namespace {

using Row = std::map<std::string, std::string>;

// Splits one CSV line, handling "quoted, fields".
std::vector<std::string> splitCsvLine(const std::string& line) {
    std::vector<std::string> out;
    std::string cur;
    bool quoted = false;
    for (size_t i = 0; i < line.size(); ++i) {
        char ch = line[i];
        if (quoted) {
            if (ch == '"' && i + 1 < line.size() && line[i + 1] == '"') { cur += '"'; ++i; }
            else if (ch == '"') quoted = false;
            else cur += ch;
        } else if (ch == '"') quoted = true;
        else if (ch == ',') { out.push_back(cur); cur.clear(); }
        else cur += ch;
    }
    out.push_back(cur);
    return out;
}

std::string stripLineEnd(std::string s) {
    while (!s.empty() && (s.back() == '\r' || s.back() == '\n')) s.pop_back();
    return s;
}

// Reads a CSV into rows keyed by column name, so column order doesn't matter.
bool readCsv(const std::string& path, std::vector<Row>& rows, std::string& error) {
    std::ifstream f(path);
    if (!f) { error = "Cannot open " + path; return false; }
    std::string line;
    if (!std::getline(f, line)) { error = path + " is empty"; return false; }
    std::vector<std::string> header = splitCsvLine(stripLineEnd(line));
    if (!header.empty() && header[0].rfind("\xEF\xBB\xBF", 0) == 0) header[0] = header[0].substr(3);  // Excel BOM
    int lineNo = 1;
    while (std::getline(f, line)) {
        ++lineNo;
        line = stripLineEnd(line);
        if (line.empty()) continue;
        std::vector<std::string> cells = splitCsvLine(line);
        if (cells.size() != header.size()) {
            error = path + " line " + std::to_string(lineNo) + ": expected " + std::to_string(header.size()) +
                    " columns, found " + std::to_string(cells.size());
            return false;
        }
        Row r;
        for (size_t i = 0; i < header.size(); ++i) r[header[i]] = cells[i];
        rows.push_back(r);
    }
    return true;
}

int toInt(const Row& r, const std::string& key) { return std::stoi(r.at(key)); }

}  // namespace

bool Database::load(const std::string& dataDir, std::string& error) {
    const std::string parts = dataDir + "/parts/";
    std::vector<Row> rows;

    // Prices first: "category,id" -> price
    std::map<std::string, double> prices;
    if (!readCsv(dataDir + "/prices.csv", rows, error)) return false;
    for (const Row& r : rows) prices[r.at("category") + "," + r.at("id")] = std::stod(r.at("price"));

    std::ifstream dateFile(dataDir + "/prices_date.txt");
    std::getline(dateFile, pricesDate);
    pricesDate = stripLineEnd(pricesDate);

    // Fills the fields every part has, including its price from prices.csv.
    auto base = [&](Component& c, const Row& r, const std::string& cat) -> bool {
        c.id = toInt(r, "id");
        c.name = r.at("name");
        auto it = prices.find(cat + "," + r.at("id"));
        if (it == prices.end()) { error = "No price in prices.csv for " + cat + " id " + r.at("id"); return false; }
        c.price = it->second;
        if (r.count("power")) c.powerDraw = toInt(r, "power");
        if (r.count("tier")) c.perfTier = toInt(r, "tier");
        return true;
    };

    try {
        rows.clear(); if (!readCsv(parts + "cpus.csv", rows, error)) return false;
        for (const Row& r : rows) {
            CPU c; if (!base(c, r, "cpus")) return false;
            c.socket = r.at("socket"); c.cores = toInt(r, "cores"); c.architecture = r.at("arch");
            cpus.push_back(c);
        }
        rows.clear(); if (!readCsv(parts + "motherboards.csv", rows, error)) return false;
        for (const Row& r : rows) {
            Motherboard m; if (!base(m, r, "motherboards")) return false;
            m.socket = r.at("socket"); m.chipset = r.at("chipset");
            m.ramGen = parseRamGen(r.at("ram")); m.formFactor = parseFormFactor(r.at("size"));
            boards.push_back(m);
        }
        rows.clear(); if (!readCsv(parts + "rams.csv", rows, error)) return false;
        for (const Row& r : rows) {
            RAM m; if (!base(m, r, "rams")) return false;
            m.gen = parseRamGen(r.at("gen")); m.speedMhz = toInt(r, "speed");
            m.capacityGb = toInt(r, "capacity"); m.casLatency = toInt(r, "cas");
            rams.push_back(m);
        }
        rows.clear(); if (!readCsv(parts + "ssds.csv", rows, error)) return false;
        for (const Row& r : rows) {
            SSD s; if (!base(s, r, "ssds")) return false;
            s.capacityGb = toInt(r, "capacity"); s.interface = r.at("interface");
            ssds.push_back(s);
        }
        rows.clear(); if (!readCsv(parts + "gpus.csv", rows, error)) return false;
        for (const Row& r : rows) {
            GPU g; if (!base(g, r, "gpus")) return false;
            g.chipset = r.at("chipset"); g.vramGb = toInt(r, "vram"); g.lengthMm = toInt(r, "length");
            gpus.push_back(g);
        }
        rows.clear(); if (!readCsv(parts + "coolers.csv", rows, error)) return false;
        for (const Row& r : rows) {
            Cooler c; if (!base(c, r, "coolers")) return false;
            c.radiatorMm = toInt(r, "radiator"); c.capacityW = toInt(r, "capacity");
            coolers.push_back(c);
        }
        rows.clear(); if (!readCsv(parts + "cases.csv", rows, error)) return false;
        for (const Row& r : rows) {
            Case c; if (!base(c, r, "cases")) return false;
            c.maxBoard = parseFormFactor(r.at("max_board")); c.maxGpuMm = toInt(r, "max_gpu");
            c.maxRadiatorMm = toInt(r, "max_radiator"); c.psuSize = parsePsuSize(r.at("psu_size"));
            cases.push_back(c);
        }
        rows.clear(); if (!readCsv(parts + "psus.csv", rows, error)) return false;
        for (const Row& r : rows) {
            PSU p; if (!base(p, r, "psus")) return false;
            p.wattage = toInt(r, "wattage"); p.size = parsePsuSize(r.at("size"));
            psus.push_back(p);
        }
    } catch (const std::exception& e) {
        error = std::string("Bad value in the data files (") + e.what() + ")";
        return false;
    }
    if (cpus.empty() || boards.empty() || rams.empty() || ssds.empty() || gpus.empty() ||
        coolers.empty() || cases.empty() || psus.empty()) {
        error = "A parts file has no parts";
        return false;
    }
    return true;
}
