#include "menu.h"
#include "lua.h"
#include "payloads.h"
#include "config.h"
#include "auth.h"
#include <cstdio>
#include <deque>
#include <cmath>

namespace {
    bool g_open, g_unload, g_mouse = true, g_capture;
    int g_page, g_cursor;
    std::string g_key, g_out;
    float g_vals[64]; int g_valn;

    struct Note { std::string m; int t; float life; };
    std::deque<Note> g_notes;

    struct Esp { float x, y; std::string l; int d; };
    std::vector<Esp> g_esp;
    struct Plr { int id; std::string name; int d; };
    std::vector<Plr> g_players;
    int g_selPlayer = -1;

    bool s_noclip, s_god, s_norag, s_jump, s_stam, s_fast, s_invis,
        s_killall, s_voice, s_autoloot, s_espp;
    float s_speed = 3.f, s_espdist = 500.f;
    int sel_veh, sel_wep;
    std::vector<const char*> v_veh = { "adder","zentorno","sultan","kuruma","bati" };
    std::vector<const char*> v_wep = { "WEAPON_PISTOL","WEAPON_CARBINERIFLE","WEAPON_HEAVYSNIPER" };

    float* Val() { return &g_vals[g_valn++ % 64]; }

    struct Tab { const char* n; std::vector<Item> i; };
    struct Page { const char* n; std::vector<Tab> t; };
    std::vector<Page> g_pages;

    Item Btn(const char* l, const char* p) { return { l,T::Btn,p,nullptr,0,0,nullptr,nullptr,nullptr,nullptr }; }
    Item Chk(const char* l, const char* v, const char* p = nullptr) { return { l,T::Chk,p,v,0,0,nullptr,nullptr,nullptr,nullptr }; }
    Item Sld(const char* l, float mn, float mx, float* v) { return { l,T::Sld,nullptr,nullptr,mn,mx,v,nullptr,nullptr,nullptr }; }
    Item Cmb(const char* l, std::vector<const char*>* o, int* s, const char* p) { return { l,T::Cmb,p,nullptr,0,0,nullptr,o,s,nullptr }; }
    Item Sep(const char* l) { return { l,T::Sep,nullptr,nullptr,0,0,nullptr,nullptr,nullptr,nullptr }; }

    std::string Subst(const char* p, int id, const char* str, float f) {
        std::string s = p; char b[32];
        auto rep = [&](const char* tok, const std::string& v) {
            size_t i; while ((i = s.find(tok)) != std::string::npos) s.replace(i, strlen(tok), v);
            };
        rep("@ID@", std::to_string(id));
        rep("@STR@", str ? str : "");
        snprintf(b, sizeof b, "%.1f", f); rep("@FLT@", b);
        return s;
    }
}

void Menu::Notify(const std::string& m, int t) { g_notes.push_back({ m,t,4.f }); }
void Menu::Toggle() { g_open = !g_open; }
void Menu::RequestUnload() { g_unload = true; }
bool Menu::Open() { return g_open; }
int Menu::SelPlayer() { return g_selPlayer; }

void Menu::LoadFont() {
    ImGuiIO& io = ImGui::GetIO();
    ImFontConfig c; c.OversampleH = 2;
    io.Fonts->AddFontFromFileTTF("assets\\Montserrat-SemiBold.ttf", 17.f, &c);
    if (io.Fonts->Fonts.Size == 0) io.Fonts->AddFontDefault();
}

void Menu::Init() {
    for (auto& v : g_vals) v = 0.f;

    g_pages = {
    { "Player", {
        { "Player", {
            Chk("NoClip", "noClipOn", L::Noclip),
            Sld("NoClip Speed", 1.f, 20.f, &s_speed),
            Btn("Health", "SetEntityHealth(PlayerPedId(),200)"),
            Btn("Armor", "SetPedArmour(PlayerPedId(),100)"),
            Btn("Revive", L::Revive),
            Chk("Godmode", "godmodeOn", L::Godmode),
            Sep("Teleport"),
            Btn("Waypoint", L::TpWaypoint),
        }},
        { "Misc", {
            Btn("Clear Tasks", L::ClearTasks),
            Chk("No Ragdoll", "noRagOn", "CreateThread(function() while noRagOn do Wait(0) SetPedCanRagdoll(PlayerPedId(),false) end end)"),
            Chk("Super Jump", "superJumpOn", "CreateThread(function() while superJumpOn do SetSuperJumpThisFrame(PlayerId()) Wait(0) end end)"),
            Chk("Stamina", "stamOn", "CreateThread(function() while stamOn do ResetPlayerStamina(PlayerId()) Wait(0) end end)"),
            Chk("Fast Run", "fastOn", "CreateThread(function() while fastOn do SetRunSprintMultiplierForPlayer(PlayerId(),10.0) Wait(0) end end)"),
            Chk("Invisible", "invisOn", "SetEntityVisible(PlayerPedId(), invisOn)"),
        }},
    }},
    { "Online", {
        { "Safe", {
            Btn("Spectate", L::Spectate),
            Btn("Teleport To", L::TpToPlayer),
            Btn("Explode", L::ExplodePlayer),
            Btn("Kill", L::KillPlayer),
            Btn("Cage", L::CagePlayer),
            Btn("Steal Inv", L::StealInv),
        }},
    }},
    { "Server", {
        { "General", {
            Btn("Explode Nearby", L::ExplodeNearby),
            Chk("Kill All", "killAllOn", L::KillAll),
            Chk("Voice Proximity", "voiceProxOn", L::VoiceProx),
            Chk("Auto Loot", "autoLootOn", L::AutoLoot),
        }},
    }},
    { "Weapons", {
        { "Spawner", {
            Btn("Loadout", "for _,w in ipairs({'WEAPON_PISTOL','WEAPON_CARBINERIFLE','WEAPON_PUMPSHOTGUN'}) do GiveWeaponToPed(PlayerPedId(),GetHashKey(w),250,false,true) end"),
            Btn("Remove All", "RemoveAllPedWeapons(PlayerPedId(),true)"),
            Sep("List"),
            Cmb("Weapon", &v_wep, &sel_wep, L::GiveWeapon),
        }},
    }},
    { "Vehicle", {
        { "Spawner", {
            Sep("List"),
            Cmb("Vehicle", &v_veh, &sel_veh, L::SpawnVehicle),
        }},
        { "Custom", {
            Btn("Repair", L::Repair),
            Btn("Clean", "if IsPedInAnyVehicle(PlayerPedId(),false) then SetVehicleDirtLevel(GetVehiclePedIsUsing(PlayerPedId()),0.0) end"),
        }},
    }},
    { "Visuals", {
        { "ESP", {
            Chk("Player ESP", nullptr, nullptr),
            Sld("ESP Distance", 50.f, 1500.f, &s_espdist),
        }},
    }},
    { "Settings", {
        { "Config", {
            Btn("Save Config", "__save"),
            Btn("Load Config", "__load"),
            Btn("Rescan Lua", "__rescan"),
            Sep("Info"),
        }},
    }},
    };
}

void Menu::Tick() {
    static float acc = 0.f;
    acc += ImGui::GetIO().DeltaTime;
    if (acc < 0.25f) return;
    acc = 0.f;

    if (!Lua::Ready()) { Lua::Refresh(); return; }

    if (Lua::Exec(L::Tick)) {
        std::string e = Lua::GetGlobal("_aryaEsp");
        g_esp.clear();
        size_t s = 0;
        while (s < e.size()) {
            size_t end = e.find(';', s); if (end == std::string::npos) break;
            std::string rec = e.substr(s, end - s); s = end + 1;
            float x, y; char name[64]{}; int d;
            if (sscanf_s(rec.c_str(), "%f,%f,%63[^,],%d", &x, &y, name, (unsigned)sizeof name, &d) == 4)
                g_esp.push_back({ x, y, name, d });
        }
        std::string p = Lua::GetGlobal("_aryaPlayers");
        g_players.clear();
        s = 0;
        while (s < p.size()) {
            size_t end = p.find(';', s); if (end == std::string::npos) break;
            std::string rec = p.substr(s, end - s); s = end + 1;
            int id, d; char name[64]{};
            if (sscanf_s(rec.c_str(), "%d|%63[^|]|%d", &id, name, (unsigned)sizeof name, &d) == 3)
                g_players.push_back({ id, name, d });
        }
        g_out = Lua::GetGlobal("_aryaOut");
        if (!g_out.empty()) { Notify(g_out, 1); Lua::Exec("_aryaOut = \"\""); }
    }
}

void Menu::Render() {
    ImGui::SetNextWindowSize({ 430, 620 }, ImGuiCond_FirstUseEver);
    ImGui::Begin("##arya", nullptr, ImGuiWindowFlags_NoCollapse | ImGuiWindowFlags_NoTitleBar);

    ImGui::TextColored({ 0.72f,0.42f,1.f,1.f }, "ARYA");
    ImGui::SameLine();
    ImGui::TextDisabled("| lua: %s | key: %s", Lua::Ready() ? "OK" : "OFF", g_key.c_str());
    ImGui::Separator();

    if (ImGui::BeginTabBar("pages")) {
        for (int p = 0; p < (int)g_pages.size(); ++p) {
            if (ImGui::BeginTabItem(g_pages[p].n)) {
                g_page = p;
                if (ImGui::BeginTabBar("tabs")) {
                    for (auto& tab : g_pages[p].t) {
                        if (ImGui::BeginTabItem(tab.n)) {
                            ImGui::BeginChild("scroll", { 0, -60 });
                            for (int i = 0; i < (int)tab.i.size(); ++i) {
                                auto& it = tab.i[i];
                                if (it.type == T::Sep) { ImGui::SeparatorText(it.label); continue; }
                                ImGui::PushID(i * 97 + p);
                                switch (it.type) {
                                case T::Btn: {
                                    if (ImGui::Button(it.label, { -1,0 })) {
                                        std::string lua = Subst(it.payload ? it.payload : "", SelPlayer(),
                                            it.sel ? (*it.opts)[*it.sel] : nullptr, s_speed);
                                        if (lua == "__save") { Config::Save(); Notify("Saved", 1); }
                                        else if (lua == "__load") { Config::Load(); Notify("Loaded", 1); }
                                        else if (lua == "__rescan") { Lua::Refresh(); Notify("Rescanned", 1); }
                                        else if (Lua::Exec(lua)) Notify(std::string(it.label) + " done", 1);
                                        else Notify(std::string(it.label) + " failed", 2);
                                    }
                                } break;
                                case T::Chk: {
                                    bool v = it.state ? *it.state : (it.label[0] == 'P');
                                    if (ImGui::Checkbox(it.label, &v)) {
                                        if (it.state) *it.state = v;
                                        if (it.var) Lua::Exec(std::string(it.var) + " = " + (v ? "true" : "false"));
                                        if (v && it.payload) Lua::Exec(Subst(it.payload, SelPlayer(), nullptr, s_speed));
                                        Notify(std::string(it.label) + (v ? " ON" : " OFF"), v ? 1 : 3);
                                    }
                                } break;
                                case T::Sld: {
                                    if (it.val) ImGui::SliderFloat(it.label, it.val, it.min, it.max, "%.1f");
                                } break;
                                case T::Cmb: {
                                    if (ImGui::BeginCombo(it.label, (*it.opts)[*it.sel])) {
                                        for (int o = 0; o < (int)it.opts->size(); ++o)
                                            if (ImGui::Selectable((*it.opts)[o], o == *it.sel)) *it.sel = o;
                                        ImGui::EndCombo();
                                    }
                                    if (ImGui::Button(("Apply##" + std::to_string(i)).c_str(), { -1,0 }))
                                        Lua::Exec(Subst(it.payload, SelPlayer(), (*it.opts)[*it.sel], s_speed));
                                } break;
                                }
                                ImGui::PopID();
                            }
                            ImGui::EndChild();

                            ImGui::Separator();
                            ImGui::TextDisabled("Target: %s", g_selPlayer > 0 ? std::to_string(g_selPlayer).c_str() : "none");
                            if (ImGui::BeginCombo("##target", g_selPlayer > 0 ? std::to_string(g_selPlayer).c_str() : "select")) {
                                for (auto& pl : g_players)
                                    if (ImGui::Selectable((pl.name + "  [" + std::to_string(pl.d) + "m]##" + std::to_string(pl.id)).c_str(),
                                        g_selPlayer == pl.id))
                                        g_selPlayer = pl.id;
                                ImGui::EndCombo();
                            }
                            ImGui::EndTabItem();
                        }
                    }
                    ImGui::EndTabBar();
                }
                ImGui::EndTabItem();
            }
        }
        ImGui::EndTabBar();
    }
    ImGui::End();
}

void Menu::RenderOverlay() {
    ImDrawList* dl = ImGui::GetBackgroundDrawList();
    ImVec2 sz = ImGui::GetIO().DisplaySize;

    for (auto& e : g_esp) {
        ImVec2 p{ e.x * sz.x, e.y * sz.y };
        if (p.x < 0 || p.y < 0 || p.x > sz.x || p.y > sz.y) continue;
        dl->AddRect({ p.x - 14, p.y - 22 }, { p.x + 14, p.y + 6 }, IM_COL32(190, 120, 255, 220), 0, 0, 1.4f);
        dl->AddText({ p.x - 14, p.y + 8 }, IM_COL32(255, 255, 255, 255), e.l.c_str());
        char d[16]; snprintf(d, sizeof d, "%dm", e.d);
        dl->AddText({ p.x - 14, p.y + 22 }, IM_COL32(180, 180, 180, 255), d);
    }

    float y = 60.f;
    for (auto it = g_notes.begin(); it != g_notes.end();) {
        ImU32 c = it->t == 1 ? IM_COL32(120, 230, 140, 255)
            : it->t == 2 ? IM_COL32(240, 90, 90, 255) : IM_COL32(210, 210, 210, 255);
        dl->AddText({ sz.x - 340, y }, c, it->m.c_str());
        y += 19.f; it->life -= ImGui::GetIO().DeltaTime;
        if (it->life <= 0) it = g_notes.erase(it); else ++it;
    }
}