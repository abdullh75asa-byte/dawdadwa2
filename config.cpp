#include "config.h"
#include "menu.h"
#include <nlohmann/json.hpp>
#include <fstream>

namespace Config {
    void Save() {
        nlohmann::json j; j["key"] = "saved";
        std::ofstream f("arya_cfg.json"); if (!f) return;
        f << j.dump(2);
    }
    void Load() {
        std::ifstream f("arya_cfg.json"); if (!f) return;
        try { auto j = nlohmann::json::parse(f); (void)j; }
        catch (...) {}
    }
}