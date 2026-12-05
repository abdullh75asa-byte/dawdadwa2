#pragma once
#pragma once
#include <string>
#include <cstdint>

namespace Lua {
    bool Init();                        // يلاقي الموديول والدوال والحالة
    bool Ready();
    void Refresh();                     // إعادة محاولة اللقطة
    const char* Status();
    bool Exec(const std::string& code);
    std::string GetGlobal(const char* name);
    void Shutdown();
}