#include <iostream>
#include <vector>
#include <string>
#include <iomanip>
#include <algorithm>
#include <fstream>
#include <sstream>
#include <cmath>

using namespace std;

// 1. Enumerations for Structural Filtering
enum FormFactor { MINI_ITX, MICRO_ATX, ATX };
enum RamGen { DDR4, DDR5 };
enum StorageType { NVMe, SATA };
enum CoolingType { AIR, LIQUID };

string formFactorToString(FormFactor f) {
    if (f == ATX) return "ATX";
    if (f == MICRO_ATX) return "Micro-ATX";
    return "Mini-ITX";
}

// 2. Component Class Hierarchy
class Component {
public:
    string name;
    double price;
    int powerDraw;
    int perfTier; // 1 to 100
    virtual ~Component() {}
};

class CPU : public Component {
public:
    string socket;
    CPU(string n, double p, int pw, string s, int pt) {
        name = n; price = p; powerDraw = pw; socket = s; perfTier = pt;
    }
};

class Motherboard : public Component {
public:
    string socket;
    FormFactor formFactor;
    RamGen ramGeneration;
    Motherboard(string n, double p, string s, FormFactor ff, RamGen rg) {
        name = n; price = p; powerDraw = 40; socket = s; formFactor = ff; ramGeneration = rg; perfTier = 50; 
    }
};

class RAM : public Component {
public:
    RamGen generation;
    RAM(string n, double p, RamGen gen, int pt) {
        name = n; price = p; powerDraw = 10; generation = gen; perfTier = pt;
    }
};

class SSD : public Component {
public:
    StorageType type;
    SSD(string n, double p, StorageType t, int pt) {
        name = n; price = p; powerDraw = 5; type = t; perfTier = pt;
    }
};

class GPU : public Component {
public:
    int length; // mm
    GPU(string n, double p, int pw, int len, int pt) {
        name = n; price = p; powerDraw = pw; length = len; perfTier = pt;
    }
};

class Cooling : public Component {
public:
    CoolingType type;
    int size; // mm
    Cooling(string n, double p, int pw, CoolingType t, int sz) {
        name = n; price = p; powerDraw = pw; type = t; size = sz; perfTier = 50;
    }
};

class Case : public Component {
public:
    FormFactor maxMoboSize;
    int maxGpuLength;
    bool supportsLiquid;
    Case(string n, double p, FormFactor mf, int maxGpu, bool liq) {
        name = n; price = p; powerDraw = 0; maxMoboSize = mf; maxGpuLength = maxGpu; supportsLiquid = liq; perfTier = 50;
    }
};

class PSU : public Component {
public:
    int wattage;
    PSU(string n, double p, int watt) {
        name = n; price = p; powerDraw = 0; wattage = watt; perfTier = 50;
    }
};

// 3. Main Build Config
class PCBuild {
public:
    CPU* cpu = nullptr;
    Motherboard* mobo = nullptr;
    RAM* ram = nullptr;
    SSD* ssd = nullptr;
    GPU* gpu = nullptr;
    Cooling* cooling = nullptr;
    Case* casing = nullptr;
    PSU* psu = nullptr;

    double getTotalPrice() const {
        double total = 0;
        if (cpu) total += cpu->price;
        if (mobo) total += mobo->price;
        if (ram) total += ram->price;
        if (ssd) total += ssd->price;
        if (gpu) total += gpu->price;
        if (cooling) total += cooling->price;
        if (casing) total += casing->price;
        if (psu) total += psu->price;
        return total;
    }

    int getTotalPowerDraw() const {
        int total = 0;
        if (cpu) total += cpu->powerDraw;
        if (mobo) total += mobo->powerDraw;
        if (ram) total += ram->powerDraw;
        if (ssd) total += ssd->powerDraw;
        if (gpu) total += gpu->powerDraw;
        if (cooling) total += cooling->powerDraw;
        return total;
    }

    int getSystemMinTier() const {
        int minTier = 100;
        if (cpu) minTier = min(minTier, cpu->perfTier);
        if (gpu) minTier = min(minTier, gpu->perfTier);
        if (ram) minTier = min(minTier, ram->perfTier);
        if (ssd) minTier = min(minTier, ssd->perfTier);
        return minTier;
    }
};

// 4. The Hardware Database
struct Database {
    vector<CPU> cpus;
    vector<Motherboard> mobos;
    vector<RAM> rams;
    vector<SSD> ssds;
    vector<GPU> gpus;
    vector<Cooling> coolings;
    vector<Case> cases;
    vector<PSU> psus;

    void loadFromCSVs() {
        string line, cell;
        
        ifstream cpuFile("cpus.csv");
        if (getline(cpuFile, line)) {
            while (getline(cpuFile, line)) {
                stringstream ss(line);
                string id, name, price, socket, power, tier;
                getline(ss, id, ','); getline(ss, name, ','); getline(ss, price, ',');
                getline(ss, socket, ','); getline(ss, power, ','); getline(ss, tier, ',');
                cpus.push_back(CPU(name, stod(price), stoi(power), socket, stoi(tier)));
            }
        }

        ifstream moboFile("motherboards.csv");
        if (getline(moboFile, line)) {
            while (getline(moboFile, line)) {
                stringstream ss(line);
                string id, name, price, socket, ram, sizeStr, power, tier;
                getline(ss, id, ','); getline(ss, name, ','); getline(ss, price, ',');
                getline(ss, socket, ','); getline(ss, ram, ','); getline(ss, sizeStr, ','); 
                getline(ss, power, ','); getline(ss, tier, ',');
                
                FormFactor ff = ATX;
                if (sizeStr == "MICRO_ATX") ff = MICRO_ATX;
                if (sizeStr == "MINI_ITX") ff = MINI_ITX;
                RamGen rg = (ram == "DDR5") ? DDR5 : DDR4;
                
                mobos.push_back(Motherboard(name, stod(price), socket, ff, rg));
            }
        }

        ifstream ramFile("rams.csv");
        if (getline(ramFile, line)) {
            while (getline(ramFile, line)) {
                stringstream ss(line);
                string id, name, price, gen, power, tier;
                getline(ss, id, ','); getline(ss, name, ','); getline(ss, price, ',');
                getline(ss, gen, ','); getline(ss, power, ','); getline(ss, tier, ',');
                RamGen rg = (gen == "DDR5") ? DDR5 : DDR4;
                rams.push_back(RAM(name, stod(price), rg, stoi(tier)));
            }
        }

        ifstream ssdFile("ssds.csv");
        if (getline(ssdFile, line)) {
            while (getline(ssdFile, line)) {
                stringstream ss(line);
                string id, name, price, power, tier;
                getline(ss, id, ','); getline(ss, name, ','); getline(ss, price, ',');
                getline(ss, power, ','); getline(ss, tier, ',');
                ssds.push_back(SSD(name, stod(price), NVMe, stoi(tier)));
            }
        }

        ifstream gpuFile("gpus.csv");
        if (getline(gpuFile, line)) {
            while (getline(gpuFile, line)) {
                stringstream ss(line);
                string id, name, price, len, power, tier;
                getline(ss, id, ','); getline(ss, name, ','); getline(ss, price, ',');
                getline(ss, len, ','); getline(ss, power, ','); getline(ss, tier, ',');
                gpus.push_back(GPU(name, stod(price), stoi(power), stoi(len), stoi(tier)));
            }
        }

        ifstream coolFile("coolings.csv");
        if (getline(coolFile, line)) {
            while (getline(coolFile, line)) {
                stringstream ss(line);
                string id, name, price, liquid, power;
                getline(ss, id, ','); getline(ss, name, ','); getline(ss, price, ',');
                getline(ss, liquid, ','); getline(ss, power, ',');
                CoolingType ct = (liquid == "1") ? LIQUID : AIR;
                coolings.push_back(Cooling(name, stod(price), stoi(power), ct, 240));
            }
        }

        ifstream caseFile("cases.csv");
        if (getline(caseFile, line)) {
            while (getline(caseFile, line)) {
                stringstream ss(line);
                string id, name, price, maxSize, maxGpu, liqOk;
                getline(ss, id, ','); getline(ss, name, ','); getline(ss, price, ',');
                getline(ss, maxSize, ','); getline(ss, maxGpu, ','); getline(ss, liqOk, ',');
                
                FormFactor ff = ATX;
                if (maxSize == "MICRO_ATX") ff = MICRO_ATX;
                if (maxSize == "MINI_ITX") ff = MINI_ITX;
                
                cases.push_back(Case(name, stod(price), ff, stoi(maxGpu), (liqOk == "1")));
            }
        }

        ifstream psuFile("psus.csv");
        if (getline(psuFile, line)) {
            while (getline(psuFile, line)) {
                stringstream ss(line);
                string id, name, price, watt;
                getline(ss, id, ','); getline(ss, name, ','); getline(ss, price, ',');
                getline(ss, watt, ',');
                psus.push_back(PSU(name, stod(price), stoi(watt)));
            }
        }
    }
}; 

// 5. UI Filtering Logic 
class MenuFilter {
public:
    static bool isMoboCompatible(const Motherboard& m, const PCBuild& b) {
        if (b.cpu && m.socket != b.cpu->socket) return false;
        if (b.casing && m.formFactor > b.casing->maxMoboSize) return false;
        return true;
    }

    static bool isCpuCompatible(const CPU& c, const PCBuild& b) {
        if (b.mobo && c.socket != b.mobo->socket) return false;
        return true;
    }

    static bool isRamCompatible(const RAM& r, const PCBuild& b) {
        if (b.mobo && r.generation != b.mobo->ramGeneration) return false;
        return true;
    }

    static bool isGpuCompatible(const GPU& g, const PCBuild& b) {
        if (b.casing && g.length > b.casing->maxGpuLength) return false;
        return true;
    }

    static bool isCoolingCompatible(const Cooling& c, const PCBuild& b) {
        if (c.type == LIQUID && b.casing && !b.casing->supportsLiquid) return false;
        return true;
    }

    static bool isCaseCompatible(const Case& c, const PCBuild& b) {
        if (b.mobo && b.mobo->formFactor > c.maxMoboSize) return false;
        if (b.gpu && b.gpu->length > c.maxGpuLength) return false;
        if (b.cooling && b.cooling->type == LIQUID && !c.supportsLiquid) return false;
        return true;
    }

    static bool isPsuCompatible(const PSU& p, const PCBuild& b) {
        if (p.wattage < b.getTotalPowerDraw() * 1.25) return false;
        return true;
    }
};

// 6. Alternative Recommendation 
class RecommendationEngine {
public:
    static void generateSuggestions(const PCBuild& userBuild, const Database& db) {
        double userPrice = userBuild.getTotalPrice();
        int userMinTier = userBuild.getSystemMinTier();

        cout << "\n==================================================" << endl;
        cout << "     INTELLIGENT ALTERNATIVE RECOMMENDATIONS" << endl;
        cout << "==================================================" << endl;

        bool foundOptimization = false;
        
        // Bottleneck Rebalancer (Overrides the $100 rule)
        int cpuTier = userBuild.cpu->perfTier;
        int gpuTier = userBuild.gpu->perfTier;
        
        if (std::abs(cpuTier - gpuTier) >= 40) {
            cout << "\n[CRITICAL ARCHITECTURAL WARNING]" << endl;
            if (cpuTier < gpuTier) {
                cout << " -> Issue: Massive CPU Bottleneck! Your GPU is being severely limited by your CPU." << endl;
                cout << " -> Solution: Downgrade your GPU to a mid-range model and reinvest the savings into a better CPU." << endl;
            } else {
                cout << " -> Issue: Massive GPU Bottleneck! Your high-end CPU is wasting cycles waiting for your weak GPU." << endl;
                cout << " -> Solution: Downgrade your CPU and reinvest the savings into a stronger GPU." << endl;
            }
            foundOptimization = true;
        }

        // 1. Scan for Cheaper Alternatives with EQUAL or BETTER Performance
        for (const Motherboard& alternativeMobo : db.mobos) {
            if (userBuild.cpu && alternativeMobo.socket == userBuild.cpu->socket && alternativeMobo.price < userBuild.mobo->price) {
                if (userBuild.casing && alternativeMobo.formFactor <= userBuild.casing->maxMoboSize) {
                    cout << "\n[SAVINGS OPTIMIZATION FOUND]" << endl;
                    cout << " -> Swap Motherboard to: " << alternativeMobo.name << " ($" << alternativeMobo.price << ")" << endl;
                    cout << " -> Advantage: Saves $" << (userBuild.mobo->price - alternativeMobo.price) << " with identical CPU performance." << endl;
                    foundOptimization = true;
                }
            }
        }

        for (const RAM& alternativeRam : db.rams) {
            if (userBuild.mobo && alternativeRam.generation == userBuild.mobo->ramGeneration) {
                if (alternativeRam.price < userBuild.ram->price && alternativeRam.perfTier >= userBuild.ram->perfTier) {
                    cout << "\n[SAVINGS OPTIMIZATION FOUND]" << endl;
                    cout << " -> Swap Memory to: " << alternativeRam.name << " ($" << alternativeRam.price << ")" << endl;
                    cout << " -> Advantage: Saves $" << (userBuild.ram->price - alternativeRam.price) << " without decreasing RAM speed." << endl;
                    foundOptimization = true;
                }
            }
        }

        // 2. Scan for Performance Upsells (+$100 Limit)
        for (const CPU& betterCpu : db.cpus) {
            if (userBuild.mobo && betterCpu.socket == userBuild.mobo->socket && betterCpu.perfTier > userBuild.cpu->perfTier) {
                double priceDiff = betterCpu.price - userBuild.cpu->price;
                if (priceDiff > 0 && priceDiff <= 100.0) {
                    cout << "\n[PERFORMANCE UPGRADE AVAILABLE (Within $100)]" << endl;
                    cout << " -> Upgrade CPU to: " << betterCpu.name << " (+$" << priceDiff << ")" << endl;
                    cout << " -> Impact: Increases processor tier from " << userBuild.cpu->perfTier << " to " << betterCpu.perfTier << "." << endl;
                    foundOptimization = true;
                }
            }
        }

        for (const GPU& betterGpu : db.gpus) {
            if (betterGpu.perfTier > userBuild.gpu->perfTier) {
                double priceDiff = betterGpu.price - userBuild.gpu->price;
                if (priceDiff > 0 && priceDiff <= 100.0) {
                    if (!userBuild.casing || betterGpu.length <= userBuild.casing->maxGpuLength) {
                        cout << "\n[GRAPHICS UPGRADE AVAILABLE (Within $100)]" << endl;
                        cout << " -> Upgrade GPU to: " << betterGpu.name << " (+$" << priceDiff << ")" << endl;
                        cout << " -> Impact: Boosts GPU tier to " << betterGpu.perfTier << "." << endl;
                        foundOptimization = true;
                    }
                }
            }
        }

        if (!foundOptimization) {
            cout << "\nNo major optimization options within +/- $100. Your component selection is highly efficient!" << endl;
        }
        cout << "==================================================" << endl;
    }
};

// 7. Interactive Execution
int main() {
    Database db;
    db.loadFromCSVs();
    
    PCBuild currentBuild;
    int choice;

    cout << "==================================================" << endl;
    cout << "        WELCOME TO THE SMART PC ARCHITECT         " << endl;
    cout << "==================================================" << endl;

    // STEP 1: CPU Selection
    cout << "\n[STEP 1/8] SELECT YOUR PROCESSOR (CPU):" << endl;
    for (size_t i = 0; i < db.cpus.size(); i++) {
        cout << i + 1 << ". " << db.cpus[i].name << " - $" << db.cpus[i].price << " (Tier: " << db.cpus[i].perfTier << ")" << endl;
    }
    cout << "Selection: "; cin >> choice;
    currentBuild.cpu = &db.cpus[choice - 1];

    // STEP 2: Motherboard (Adaptive Filter Active)
    cout << "\n[STEP 2/8] SELECT YOUR MOTHERBOARD:" << endl;
    for (size_t i = 0; i < db.mobos.size(); i++) {
        if (MenuFilter::isMoboCompatible(db.mobos[i], currentBuild)) {
            cout << i + 1 << ". " << db.mobos[i].name << " - $" << db.mobos[i].price << endl;
        } else {
            cout << "X. " << db.mobos[i].name << " - [LOCKED] (Reason: Incompatible with CPU Socket [" << currentBuild.cpu->socket << "])" << endl;
        }
    }
    do {
        cout << "Selection: "; cin >> choice;
        if (!MenuFilter::isMoboCompatible(db.mobos[choice - 1], currentBuild)) {
            cout << "Invalid Selection! Part is locked. Choose a compatible motherboard." << endl;
        } else break;
    } while (true);
    currentBuild.mobo = &db.mobos[choice - 1];

    // STEP 3: RAM (Filtered by Motherboard Generation)
    cout << "\n[STEP 3/8] SELECT YOUR SYSTEM MEMORY (RAM):" << endl;
    for (size_t i = 0; i < db.rams.size(); i++) {
        if (MenuFilter::isRamCompatible(db.rams[i], currentBuild)) {
            cout << i + 1 << ". " << db.rams[i].name << " - $" << db.rams[i].price << endl;
        } else {
            cout << "X. " << db.rams[i].name << " - [LOCKED] (Reason: Motherboard requires " << (currentBuild.mobo->ramGeneration == DDR5 ? "DDR5" : "DDR4") << ")" << endl;
        }
    }
    do {
        cout << "Selection: "; cin >> choice;
        if (!MenuFilter::isRamCompatible(db.rams[choice - 1], currentBuild)) {
            cout << "Locked! Select a matching RAM generation." << endl;
        } else break;
    } while (true);
    currentBuild.ram = &db.rams[choice - 1];

    // STEP 4: SSD Selection
    cout << "\n[STEP 4/8] SELECT YOUR STORAGE (SSD):" << endl;
    for (size_t i = 0; i < db.ssds.size(); i++) {
        cout << i + 1 << ". " << db.ssds[i].name << " - $" << db.ssds[i].price << endl;
    }
    cout << "Selection: "; cin >> choice;
    currentBuild.ssd = &db.ssds[choice - 1];

    // STEP 5: GPU Selection
    cout << "\n[STEP 5/8] SELECT YOUR GRAPHICS CARD (GPU):" << endl;
    for (size_t i = 0; i < db.gpus.size(); i++) {
        cout << i + 1 << ". " << db.gpus[i].name << " - $" << db.gpus[i].price << " (Perf Tier: " << db.gpus[i].perfTier << ")" << endl;
    }
    cout << "Selection: "; cin >> choice;
    currentBuild.gpu = &db.gpus[choice - 1];

    // STEP 6: Cooling Selection
    cout << "\n[STEP 6/8] SELECT YOUR SYSTEM COOLING:" << endl;
    for (size_t i = 0; i < db.coolings.size(); i++) {
        cout << i + 1 << ". " << db.coolings[i].name << " - $" << db.coolings[i].price << endl;
    }
    cout << "Selection: "; cin >> choice;
    currentBuild.cooling = &db.coolings[choice - 1];

    // STEP 7: Case Selection (Matches Mobo and GPU sizes)
    cout << "\n[STEP 7/8] SELECT YOUR COMPUTER CASE:" << endl;
    for (size_t i = 0; i < db.cases.size(); i++) {
        if (MenuFilter::isCaseCompatible(db.cases[i], currentBuild)) {
            cout << i + 1 << ". " << db.cases[i].name << " - $" << db.cases[i].price << endl;
        } else {
            cout << "X. " << db.cases[i].name << " - [LOCKED] (Reason: Size/Form Factor restriction)" << endl;
        }
    }
    do {
        cout << "Selection: "; cin >> choice;
        if (!MenuFilter::isCaseCompatible(db.cases[choice - 1], currentBuild)) {
            cout << "Locked! Case configuration structural conflict." << endl;
        } else break;
    } while (true);
    currentBuild.casing = &db.cases[choice - 1];

    // STEP 8: PSU Selection (Calculates accumulated system load)
    cout << "\n[STEP 8/8] SELECT YOUR POWER SUPPLY (PSU):" << endl;
    int systemLoad = currentBuild.getTotalPowerDraw();
    cout << "(Current System Estimated Peak Load: " << systemLoad << "W. Safe threshold recommended: " << (int)(systemLoad * 1.25) << "W)" << endl;
    for (size_t i = 0; i < db.psus.size(); i++) {
        if (MenuFilter::isPsuCompatible(db.psus[i], currentBuild)) {
            cout << i + 1 << ". " << db.psus[i].name << " (" << db.psus[i].wattage << "W) - $" << db.psus[i].price << endl;
        } else {
            cout << "X. " << db.psus[i].name << " (" << db.psus[i].wattage << "W) - [LOCKED] (Reason: Insufficient Wattage Headroom)" << endl;
        }
    }
    do {
        cout << "Selection: "; cin >> choice;
        if (!MenuFilter::isPsuCompatible(db.psus[choice - 1], currentBuild)) {
            cout << "Locked! Power capacity configuration error." << endl;
        } else break;
    } while (true);
    currentBuild.psu = &db.psus[choice - 1];

    // FINAL OUTPUT BUILD 
    cout << "\n==================================================" << endl;
    cout << "          SYSTEM CONFIGURATION SUMMARY            " << endl;
    cout << "==================================================" << endl;
    cout << fixed << setprecision(2);
    cout << " - CPU:  " << currentBuild.cpu->name << endl;
    cout << " - MOBO: " << currentBuild.mobo->name << endl;
    cout << " - RAM:  " << currentBuild.ram->name << endl;
    cout << " - SSD:  " << currentBuild.ssd->name << endl;
    cout << " - GPU:  " << currentBuild.gpu->name << endl;
    cout << " - COOL: " << currentBuild.cooling->name << endl;
    cout << " - CASE: " << currentBuild.casing->name << endl;
    cout << " - PSU:  " << currentBuild.psu->name << endl;
    cout << "--------------------------------------------------" << endl;
    cout << " CRITICAL PERFORMANCE OVERALL SCORE: " << currentBuild.getSystemMinTier() << "/100" << endl;
    cout << " COMBINED INVENTORY TRANSACTION COST: $" << currentBuild.getTotalPrice() << endl;
    cout << "==================================================" << endl;

    // Trigger the Alternative Optimization Calculations
    RecommendationEngine::generateSuggestions(currentBuild, db);

    return 0; 
}