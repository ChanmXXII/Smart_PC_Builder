#include "components.h"
#include <algorithm>
#include <cmath>
#include <sstream>

std::string toString(FormFactor f) {
    switch (f) {
        case FormFactor::ATX: return "ATX";
        case FormFactor::MicroATX: return "Micro-ATX";
        default: return "Mini-ITX";
    }
}
std::string toString(RamGen g) { return g == RamGen::DDR4 ? "DDR4" : "DDR5"; }
std::string toString(PsuSize s) { return s == PsuSize::SFX ? "SFX" : "ATX"; }

FormFactor parseFormFactor(const std::string& s) {
    if (s == "MINI_ITX") return FormFactor::MiniITX;
    if (s == "MICRO_ATX") return FormFactor::MicroATX;
    return FormFactor::ATX;
}
RamGen parseRamGen(const std::string& s) { return s == "DDR4" ? RamGen::DDR4 : RamGen::DDR5; }
PsuSize parsePsuSize(const std::string& s) { return s == "SFX" ? PsuSize::SFX : PsuSize::ATX; }

std::string CPU::details() const {
    std::ostringstream o;
    o << socket << " | " << cores << " cores | " << architecture << " | " << powerDraw << " W";
    return o.str();
}
std::string Motherboard::details() const {
    return socket + " | " + chipset + " | " + toString(ramGen) + " | " + toString(formFactor);
}
std::string RAM::details() const {
    std::ostringstream o;
    o << capacityGb << " GB | " << toString(gen) << "-" << speedMhz << " | CL" << casLatency;
    return o.str();
}
std::string SSD::details() const {
    std::ostringstream o;
    if (capacityGb >= 1000) o << capacityGb / 1000 << " TB"; else o << capacityGb << " GB";
    o << " | NVMe " << interface;
    return o.str();
}
std::string GPU::details() const {
    std::ostringstream o;
    o << vramGb << " GB | " << lengthMm << " mm long | " << powerDraw << " W";
    return o.str();
}
std::string Cooler::details() const {
    std::ostringstream o;
    if (isLiquid()) o << radiatorMm << " mm liquid"; else o << "Air";
    o << " | handles ~" << capacityW << " W";
    return o.str();
}
std::string Case::details() const {
    std::ostringstream o;
    o << "Up to " << toString(maxBoard) << " | GPU up to " << maxGpuMm << " mm | ";
    if (maxRadiatorMm > 0) o << "radiator up to " << maxRadiatorMm << " mm"; else o << "no liquid coolers";
    o << " | " << toString(psuSize) << " PSU";
    return o.str();
}
std::string PSU::details() const {
    std::ostringstream o;
    o << wattage << " W | " << toString(size);
    return o.str();
}

double PCBuild::totalPrice() const {
    double t = 0;
    for (const Component* c : {(const Component*)cpu, (const Component*)board, (const Component*)ram,
                               (const Component*)ssd, (const Component*)gpu, (const Component*)cooler,
                               (const Component*)pcCase, (const Component*)psu})
        if (c) t += c->price;
    return t;
}

int PCBuild::totalPowerDraw() const {
    int t = 0;
    for (const Component* c : {(const Component*)cpu, (const Component*)board, (const Component*)ram,
                               (const Component*)ssd, (const Component*)gpu, (const Component*)cooler})
        if (c) t += c->powerDraw;
    return t;
}

int PCBuild::recommendedPsuWatts() const {
    return (int)std::ceil(totalPowerDraw() * 1.25);
}

int PCBuild::performanceScore() const {
    int s = 100;
    for (const Component* c : {(const Component*)cpu, (const Component*)gpu, (const Component*)ram, (const Component*)ssd})
        if (c) s = std::min(s, c->perfTier);
    return s;
}
