#include <windows.h>
#include <tlhelp32.h>
#include <string>
#include <cstdio>

static DWORD Find() {
    HANDLE snap = CreateToolhelp32Snapshot(TH32CS_SNAPPROCESS, 0);
    PROCESSENTRY32W pe{ sizeof pe };
    DWORD pid = 0;
    if (Process32FirstW(snap, &pe))
        do {
            if (wcsstr(pe.szExeFile, L"GTAProcess") || wcsstr(pe.szExeFile, L"FiveM")) pid = pe.th32ProcessID;
        } while (Process32NextW(snap, &pe));
    CloseHandle(snap);
    return pid;
}

int wmain(int argc, wchar_t** argv) {
    if (argc < 2) { printf("usage: AryaInjector <dll>\n"); return 1; }

    wchar_t full[MAX_PATH];
    GetFullPathNameW(argv[1], MAX_PATH, full, nullptr);

    DWORD pid = Find();
    if (!pid) { printf("[!] FiveM مش شغال\n"); getchar(); return 1; }

    HANDLE p = OpenProcess(PROCESS_ALL_ACCESS, FALSE, pid);
    if (!p) { printf("[!] OpenProcess فشل — شغّل كـ Admin\n"); getchar(); return 1; }

    size_t bytes = (wcslen(full) + 1) * sizeof(wchar_t);
    void* mem = VirtualAllocEx(p, nullptr, bytes, MEM_COMMIT | MEM_RESERVE, PAGE_READWRITE);
    WriteProcessMemory(p, mem, full, bytes, nullptr);

    HMODULE k32 = GetModuleHandleW(L"kernel32.dll");
    auto load = (LPTHREAD_START_ROUTINE)GetProcAddress(k32, "LoadLibraryW");
    HANDLE th = CreateRemoteThread(p, nullptr, 0, load, mem, 0, nullptr);

    if (th) { WaitForSingleObject(th, 8000); printf("[OK] injected -> %lu\n", pid); }
    else printf("[!] CreateRemoteThread فشل\n");

    CloseHandle(th); CloseHandle(p);
    return 0;
}