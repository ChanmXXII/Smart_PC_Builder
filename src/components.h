// Part classes. Every part is a Component; each type adds the specs that matter
// for compatibility and describes itself for the UI (details()).
#pragma once
#include <string>

enum class FormFactor { MiniITX = 0, MicroATX = 1, ATX = 2 };   // ordered small -> large
enum class RamGen { DDR4, DDR5 };
enum class PsuSize { ATX, SFX };

std::string toString(FormFactor f);
std::string toString(RamGen g);
std::string toString(PsuSize s);
FormFactor parseFormFactor(const std::string& s);
RamGen parseRamGen(const std::string& s);
PsuSize parsePsuSize(const std::string& s);

class Component {
public:
    int id = 0;
    std::string name;
    double price = 0.0;
    int powerDraw = 0;   // W at full load
    int perfTier = 0;    // 1-100, 0 = not rated
    virtual ~Component() = default;
    virtual std::string category() const = 0;
    virtual std::string details() const = 0;   // one line shown under the name
};

class CPU : public Component {
public:
    std::string socket, architecture;
    int cores = 0;
    std::string category() const override { return "CPU"; }
    std::string details() const override;
};

class Motherboard : public Component {
public:
    std::string socket, chipset;
    RamGen ramGen = RamGen::DDR5;
    FormFactor formFactor = FormFactor::ATX;
    std::string category() const override { return "Motherboard"; }
    std::string details() const override;
};

class RAM : public Component {
public:
    RamGen gen = RamGen::DDR5;
    int speedMhz = 0, capacityGb = 0, casLatency = 0;
    std::string category() const override { return "RAM"; }
    std::string details() const override;
};

class SSD : public Component {
public:
    int capacityGb = 0;
    std::string interface;
    std::string category() const override { return "SSD"; }
    std::string details() const override;
};

class GPU : public Component {
public:
    std::string chipset;
    int vramGb = 0, lengthMm = 0;
    std::string category() const override { return "GPU"; }
    std::string details() const override;
};

class Cooler : public Component {
public:
    int radiatorMm = 0;      // 0 = air cooler
    int capacityW = 0;       // roughly how much CPU heat it handles
    bool isLiquid() const { return radiatorMm > 0; }
    std::string category() const override { return "Cooler"; }
    std::string details() const override;
};

class Case : public Component {
public:
    FormFactor maxBoard = FormFactor::ATX;
    int maxGpuMm = 0, maxRadiatorMm = 0;   // 0 radiator = no AIO support
    PsuSize psuSize = PsuSize::ATX;
    std::string category() const override { return "Case"; }
    std::string details() const override;
};

class PSU : public Component {
public:
    int wattage = 0;
    PsuSize size = PsuSize::ATX;
    std::string category() const override { return "PSU"; }
    std::string details() const override;
};

// The build being put together, one pointer per step (nullptr = not picked yet).
class PCBuild {
public:
    const CPU* cpu = nullptr;
    const Motherboard* board = nullptr;
    const RAM* ram = nullptr;
    const SSD* ssd = nullptr;
    const GPU* gpu = nullptr;
    const Cooler* cooler = nullptr;
    const Case* pcCase = nullptr;
    const PSU* psu = nullptr;

    double totalPrice() const;
    int totalPowerDraw() const;          // everything that draws power
    int recommendedPsuWatts() const;     // load + 25% headroom
    int performanceScore() const;        // weakest of CPU, GPU, RAM, SSD
};
