#pragma once
#include <string>
#include <vector>
#include <imgui.h>

enum class T : uint8_t { Btn, Chk, Sld, Cmb, Sep };

struct Item {
    const char* label; T type; const char* payload; const char* var;
    float min, max; float* val;
    std::vector<const char*>* opts; int* sel; bool* state;
};

namespace Menu {
    void Init(); void LoadFont(); void Render(); void RenderOverlay();
    void Tick(); void Toggle(); void RequestUnload(); bool Open();
    void Notify(const std::string&, int);
    int  SelPlayer();
}