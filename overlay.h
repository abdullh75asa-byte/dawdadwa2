#pragma once
#include <windows.h>

namespace Overlay {
    bool Install();
    void Remove();
    void ToggleMenu();
    bool MenuOpen();
    void SetClickThrough(bool on);
}