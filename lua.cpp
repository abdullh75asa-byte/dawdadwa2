#include "lua.h"
#include <windows.h>
#include <psapi.h>
#include <vector>
#include <string>
#include <fstream>
#include <sstream>
#include <unordered_map>
#include <cstdio>
#include <cstring>
#include <cstdlib>

typedef void* lua_State;
typedef int (*t_loadstring)(lua_State*, const char*);
typedef int (*t_loadbufferx)(lua_State*, const char*, size_t, const char*, const char*);
typedef int (*t_pcall)(lua_State*, int, int, int);
typedef int (*t_getglobal)(lua_State*, const char*);
typedef const char* (*t_tolstring)(lua_State*, int, size_t*);
typedef void (*t_settop)(lua_State*, int);

namespace {
    t_loadstring p_loadstring = nullptr;
    t_loadbufferx p_loadbufferx = nullptr;
    t_pcall p_pcall = nullptr;
    t_getglobal p_getglobal = nullptr;
    t_tolstring p_tolstring = nullptr;
    t_settop p_settop = nullptr;

    lua_State* g_state = nullptr;
    char g_status[192] = "init...";
    std::unordered_map<std::string, std::vector<int>> g_sigs;

    // ---- بدون أي كائنات C++ (عشان __try) ----
    bool PlausibleState(void* p) {
        if (!p || (uintptr_t)p < 0x10000) return false;
        __try {
            uint8_t tt = *(uint8_t*)p;
            if (tt > 0x20) return false;
            void* stack = *(void**)((uintptr_t)p + 0x10);
            return stack && (uintptr_t)stack > 0x10000;
        }
        __except (EXCEPTION_EXECUTE_HANDLER) { return false; }
    }

    lua_State* ReadStateSlot(void** slot) {
        __try { return (lua_State*)*slot; }
        __except (EXCEPTION_EXECUTE_HANDLER) { return nullptr; }
    }

    std::vector<int> ParseSig(const std::string& s) {
        std::vector<int> out; std::istringstream is(s); std::string tok;
        while (is >> tok) {
            if (tok == "??") out.push_back(-1);
            else out.push_back((int)strtol(tok.c_str(), nullptr, 16));
        }
        return out;
    }

    void LoadSigs() {
        std::ifstream f("sigs.ini");
        if (!f) return;
        std::string line;
        while (std::getline(f, line)) {
            auto eq = line.find('=');
            if (eq == std::string::npos) continue;
            std::string k = line.substr(0, eq), v = line.substr(eq + 1);
            if (!v.empty()) g_sigs[k] = ParseSig(v);
        }
    }

    uint8_t* Scan(uint8_t* base, size_t size, const std::vector<int>& sig) {
        if (sig.size() < 6 || size < sig.size()) return nullptr;
        for (size_t i = 0; i + sig.size() < size; ++i) {
            bool ok = true;
            for (size_t j = 0; j < sig.size(); ++j)
                if (sig[j] != -1 && base[i + j] != (uint8_t)sig[j]) { ok = false; break; }
            if (ok) return base + i;
        }
        return nullptr;
    }

    lua_State* FindBySig(HMODULE mod) {
        if (!g_sigs.count("lua_state")) return nullptr;
        MODULEINFO mi{};
        if (!GetModuleInformation(GetCurrentProcess(), mod, &mi, sizeof mi)) return nullptr;
        auto base = (uint8_t*)mi.lpBaseOfDll;
        uint8_t* hit = Scan(base, mi.SizeOfImage, g_sigs["lua_state"]);
        if (!hit) return nullptr;
        int32_t disp = *(int32_t*)(hit + 3);
        return ReadStateSlot((void**)(hit + 7 + disp));
    }

    lua_State* FindByHeuristic(HMODULE mod) {
        MODULEINFO mi{};
        if (!GetModuleInformation(GetCurrentProcess(), mod, &mi, sizeof mi)) return nullptr;
        auto base = (uint8_t*)mi.lpBaseOfDll;
        auto dos = (IMAGE_DOS_HEADER*)base;
        auto nt = (IMAGE_NT_HEADERS*)(base + dos->e_lfanew);
        auto sec = IMAGE_FIRST_SECTION(nt);
        for (int i = 0; i < nt->FileHeader.NumberOfSections; ++i) {
            if (!(sec[i].Characteristics & IMAGE_SCN_MEM_WRITE)) continue;
            auto start = base + sec[i].VirtualAddress;
            size_t n = sec[i].Misc.VirtualSize / 8;
            for (size_t k = 0; k < n; ++k) {
                void* cand = *(void**)(start + k * 8);
                if (PlausibleState(cand)) return (lua_State*)cand;
            }
        }
        return nullptr;
    }
}

const char* Lua::Status() { return g_status; }
bool Lua::Ready() { return g_state && p_pcall && (p_loadstring || p_loadbufferx); }

void Lua::Refresh() {
    g_state = nullptr;
    p_loadstring = p_loadbufferx = p_pcall = p_getglobal = p_tolstring = p_settop = nullptr;
    LoadSigs();

    HMODULE mods[512]; DWORD need = 0;
    if (!EnumProcessModules(GetCurrentProcess(), mods, sizeof mods, &need)) return;
    int count = need / sizeof(HMODULE);

    HMODULE luaMod = nullptr;
    for (int i = 0; i < count; ++i) {
        char name[MAX_PATH]{};
        GetModuleBaseNameA(GetCurrentProcess(), mods[i], name, MAX_PATH);
        if (!strstr(name, "lua")) continue;

        p_pcall = (t_pcall)GetProcAddress(mods[i], "lua_pcall");
        p_loadstring = (t_loadstring)GetProcAddress(mods[i], "luaL_loadstring");
        p_loadbufferx = (t_loadbufferx)GetProcAddress(mods[i], "luaL_loadbufferx");
        p_getglobal = (t_getglobal)GetProcAddress(mods[i], "lua_getglobal");
        p_tolstring = (t_tolstring)GetProcAddress(mods[i], "lua_tolstring");
        p_settop = (t_settop)GetProcAddress(mods[i], "lua_settop");

        if (p_pcall && (p_loadstring || p_loadbufferx)) { luaMod = mods[i]; break; }
    }

    if (!luaMod) { snprintf(g_status, sizeof g_status, "lua: NOT FOUND (no exports)"); return; }

    g_state = FindBySig(luaMod);
    if (!PlausibleState(g_state)) g_state = FindByHeuristic(luaMod);
    if (!g_state) { snprintf(g_status, sizeof g_status, "lua: state NOT FOUND"); return; }

    snprintf(g_status, sizeof g_status, "lua: OK");
}

bool Lua::Init() { Refresh(); return Ready(); }

bool Lua::Exec(const std::string& code) {
    if (!Ready()) return false;
    if (p_settop) p_settop(g_state, 0);
    int r = p_loadstring ? p_loadstring(g_state, code.c_str())
        : p_loadbufferx(g_state, code.c_str(), code.size(), "arya", "t");
    if (r != 0) { if (p_settop) p_settop(g_state, 0); return false; }
    r = p_pcall(g_state, 0, 0, 0);
    if (p_settop) p_settop(g_state, 0);
    return r == 0;
}

std::string Lua::GetGlobal(const char* name) {
    if (!Ready() || !p_getglobal || !p_tolstring) return {};
    p_settop(g_state, 0);
    p_getglobal(g_state, name);
    size_t len = 0;
    const char* s = p_tolstring(g_state, -1, &len);
    std::string out = s ? std::string(s, len) : "";
    p_settop(g_state, 0);
    return out;
}

void Lua::Shutdown() { g_state = nullptr; }