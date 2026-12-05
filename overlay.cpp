#include "overlay.h"
#include "menu.h"
#include <d3d11.h>
#include <dxgi.h>
#include <imgui.h>
#include <imgui_impl_win32.h>
#include <imgui_impl_dx11.h>
#include <MinHook.h>

#pragma comment(lib, "d3d11.lib")

typedef HRESULT(__stdcall* tPresent)(IDXGISwapChain*, UINT, UINT);
typedef HRESULT(__stdcall* tResize)(IDXGISwapChain*, UINT, UINT, UINT, UINT, UINT);

static tPresent oPresent; static tResize oResize;
static ID3D11Device* g_dev; static ID3D11DeviceContext* g_ctx;
static ID3D11RenderTargetView* g_rtv;
static HWND g_hwnd; static bool g_init, g_open, g_click;

extern IMGUI_IMPL_API LRESULT ImGui_ImplWin32_WndProcHandler(HWND, UINT, WPARAM, LPARAM);
static WNDPROC oWndProc;

static LRESULT CALLBACK WndProc(HWND h, UINT m, WPARAM w, LPARAM l) {
    if (ImGui_ImplWin32_WndProcHandler(h, m, w, l)) return true;
    if (m == WM_SIZE && g_dev) {
        if (g_rtv) { g_rtv->Release(); g_rtv = nullptr; }
        if (w != 0 && l != 0) {
            ID3D11Texture2D* bb = nullptr;
            if (SUCCEEDED(*(IDXGISwapChain**)nullptr ? S_OK : E_FAIL)) {}
        }
    }
    return CallWindowProc(oWndProc, h, m, w, l);
}

static void CreateRT(IDXGISwapChain* sc) {
    ID3D11Texture2D* bb = nullptr;
    if (SUCCEEDED(sc->GetBuffer(0, IID_PPV_ARGS(&bb)))) {
        g_dev->CreateRenderTargetView(bb, nullptr, &g_rtv);
        bb->Release();
    }
}

static HRESULT __stdcall hkResize(IDXGISwapChain* sc, UINT a, UINT b, UINT c, UINT d, UINT e) {
    if (g_rtv) { g_rtv->Release(); g_rtv = nullptr; }
    HRESULT hr = oResize(sc, a, b, c, d, e);
    if (SUCCEEDED(hr)) CreateRT(sc);
    return hr;
}

static void Draw() {
    ImGui_ImplDX11_NewFrame();
    ImGui_ImplWin32_NewFrame();
    ImGui::NewFrame();
    if (g_open) Menu::Render();
    Menu::RenderOverlay();
    ImGui::Render();
    g_ctx->OMSetRenderTargets(1, &g_rtv, nullptr);
    ImGui_ImplDX11_RenderDrawData(ImGui::GetDrawData());
}

static HRESULT __stdcall hkPresent(IDXGISwapChain* sc, UINT sync, UINT flags) {
    if (!g_init) {
        if (FAILED(sc->GetDevice(__uuidof(ID3D11Device), (void**)&g_dev))) return oPresent(sc, sync, flags);
        g_dev->GetImmediateContext(&g_ctx);
        DXGI_SWAP_CHAIN_DESC d{}; sc->GetDesc(&d);
        g_hwnd = d.OutputWindow;
        CreateRT(sc);

        IMGUI_CHECKVERSION(); ImGui::CreateContext();
        ImGuiIO& io = ImGui::GetIO();
        io.IniFilename = nullptr;
        io.ConfigFlags |= ImGuiConfigFlags_NavEnableKeyboard;
        io.MouseDrawCursor = true;
        Menu::LoadFont();
        ImGui_ImplWin32_Init(g_hwnd);
        ImGui_ImplDX11_Init(g_dev, g_ctx);
        Menu::Init();

        oWndProc = (WNDPROC)SetWindowLongPtrW(g_hwnd, GWLP_WNDPROC, (LONG_PTR)WndProc);
        g_init = true;
    }

    if (GetAsyncKeyState(VK_INSERT) & 1) Menu::Toggle();
    if (GetAsyncKeyState(VK_END) & 1) Menu::RequestUnload();

    Menu::Tick();
    Draw();
    return oPresent(sc, sync, flags);
}

bool Overlay::Install() {
    WNDCLASSEXW wc{ sizeof wc };
    wc.lpfnWndProc = DefWindowProcW; wc.hInstance = GetModuleHandleW(nullptr);
    wc.lpszClassName = L"aryaDummy";
    RegisterClassExW(&wc);
    HWND h = CreateWindowExW(0, wc.lpszClassName, L"", WS_POPUP, 0, 0, 8, 8, nullptr, nullptr, wc.hInstance, nullptr);

    DXGI_SWAP_CHAIN_DESC d{};
    d.BufferCount = 1; d.BufferDesc.Format = DXGI_FORMAT_R8G8B8A8_UNORM;
    d.BufferUsage = DXGI_USAGE_RENDER_TARGET_OUTPUT;
    d.OutputWindow = h; d.SampleDesc.Count = 1; d.Windowed = TRUE;
    d.SwapEffect = DXGI_SWAP_EFFECT_DISCARD;

    IDXGISwapChain* sc = nullptr; ID3D11Device* dev = nullptr; ID3D11DeviceContext* ctx = nullptr;
    D3D_FEATURE_LEVEL lvl;
    if (FAILED(D3D11CreateDeviceAndSwapChain(nullptr, D3D_DRIVER_TYPE_HARDWARE, nullptr, 0, nullptr, 0,
        D3D11_SDK_VERSION, &d, &sc, &dev, &lvl, &ctx))) return false;

    void** vt = *(void***)sc;
    MH_Initialize();
    MH_CreateHook(vt[8], &hkPresent, (void**)&oPresent);
    MH_CreateHook(vt[13], &hkResize, (void**)&oResize);
    MH_EnableHook(MH_ALL_HOOKS);

    sc->Release(); dev->Release(); ctx->Release();
    DestroyWindow(h);
    return true;
}

void Overlay::Remove() { MH_DisableHook(MH_ALL_HOOKS); MH_Uninitialize(); }
void Overlay::ToggleMenu() { Menu::Toggle(); }
bool Overlay::MenuOpen() { return g_open; }
void Overlay::SetClickThrough(bool) {}