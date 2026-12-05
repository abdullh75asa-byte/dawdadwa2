#include <windows.h>
#include <string>
#include "lua.h"
#include "overlay.h"
#include "menu.h"
#include "payloads.h"
#include "auth.h"

static std::string ReadKey() {
    std::string k; if (FILE* f = fopen("key.txt", "rb")) {
        char b[256]{}; fread(b, 1, sizeof b - 1, f); fclose(f); k = b;
        while (!k.empty() && (k.back() == '\n' || k.back() == '\r' || k.back() == ' ')) k.pop_back();
    }
    return k;
}

static DWORD WINAPI Boot(LPVOID) {
    Sleep(1500);
    std::string key = ReadKey();

    for (int i = 0; i < 60; ++i) { if (Lua::Init()) break; Sleep(1000); }

    if (Lua::Ready()) {
        Lua::Exec(L::Bootstrap);
        if (!key.empty()) Lua::Exec("key = [[" + key + "]]");
        AuthResult ar = Auth(key);
        Menu::Notify(ar.ok ? "Auth OK: " + ar.user : "Auth: " + ar.err, ar.ok ? 1 : 2);
    }
    else Menu::Notify("lua not found — features off", 2);

    Overlay::Install();
    return 0;
}

BOOL APIENTRY DllMain(HMODULE mod, DWORD reason, LPVOID) {
    if (reason == DLL_PROCESS_ATTACH) {
        DisableThreadLibraryCalls(mod);
        CreateThread(nullptr, 0, Boot, nullptr, 0, nullptr);
    }
    return TRUE;
}