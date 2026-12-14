// Loads every part from data/parts/*.csv and the prices from data/prices.csv.
#pragma once
#include "components.h"
#include <string>
#include <vector>

class Database {
public:
    std::vector<CPU> cpus;
    std::vector<Motherboard> boards;
    std::vector<RAM> rams;
    std::vector<SSD> ssds;
    std::vector<GPU> gpus;
    std::vector<Cooler> coolers;
    std::vector<Case> cases;
    std::vector<PSU> psus;
    std::string pricesDate;   // e.g. "2025-07-23"

    // Returns false and fills `error` if a file is missing or broken.
    bool load(const std::string& dataDir, std::string& error);

    template <class T>
    static const T* findById(const std::vector<T>& list, int id) {
        for (const T& item : list)
            if (item.id == id) return &item;
        return nullptr;
    }
};
