// Game tab, Keys: every hotkey of the trainer, each changeable. Click a key, press the new one.
#include "../feature.h"
#include "../keys.h"
#include "../../../../DirtyLib/sdk/actions.h"
#include "../ui.h"
#include "imgui.h"
#include <cstdio>
#include <cstring>
#include <string>
#include <windows.h>

struct Keybinds : Feature {
    struct Action {
        std::string owner, key, label;
        int state;
    };
    std::vector<Action> actions;
    ULONGLONG nextRefresh = 0;

    void DrawModActions() {
        auto lib = GetModuleHandleW(L"DirtyLib.dll");
        auto get = lib ? reinterpret_cast<DirtyGetActionApi>(GetProcAddress(lib, "DirtyLib_GetActionAPI")) : nullptr;
        auto api = get ? get(1) : nullptr;
        if (!api || api->version != 1 || api->size < sizeof(*api)) return;
        // Read saved switches only while this page is visible, off the per-frame path.
        auto now = GetTickCount64();
        if (now >= nextRefresh) {
            nextRefresh = now + 250;
            actions.clear();
            api->visit([](void* context, const char* owner, const char* key, const char* label, int state) {
                static_cast<Keybinds*>(context)->actions.push_back({owner, key, label, state});
            }, this);
        }
        const char* group = "";
        for (const auto& action : actions) {
            if (action.owner != group) {
                group = action.owner.c_str();
                ui::Sub(group);
            }
            ImGui::PushID(group);
            ImGui::PushID(action.key.c_str());
            bool on = action.state > 0;
            bool selected = action.state < 0 ? ui::Button(action.label.c_str(), ImVec2(-1, 0))
                                             : ui::Toggle(action.label.c_str(), &on);
            if (selected && !api->queue(group, action.key.c_str())) ui::Toast("Mod action unavailable");
            ImGui::PopID();
            ImGui::PopID();
        }
    }

    const char* Name() override { return "Keys"; }
    const char* Tab() override { return "Game"; }
    int Order() override { return 80; }

    void Draw() override {
        const float k = ui::S(), gap = 5 * k;
        const float kw = 118 * k, xw = ui::ButtonWidth("X");
        const char* group = "";
        bool on = keys::On();
        if (ui::Toggle("Use hotkeys", &on)) { keys::SetOn(on); ui::Toast(on ? "Hotkeys on" : "Hotkeys off"); }
        if (ImGui::IsItemHovered())
            ImGui::SetTooltip("Off: only the menu key and the hotkeys on / off key work (and the fly keys while flying).");
        // fifteen rows on one page: tighter than the other pages, so it is still read without scrolling
        ImGui::PushStyleVar(ImGuiStyleVar_FramePadding, ImVec2(ImGui::GetStyle().FramePadding.x, float(int(3 * k + 0.5f))));
        ImGui::PushStyleVar(ImGuiStyleVar_ItemSpacing, ImVec2(ImGui::GetStyle().ItemSpacing.x, float(int(3 * k + 0.5f))));
        for (int i = 0; i < keys::Count; ++i) {
            keys::Id id = keys::Id(i);
            if (strcmp(group, keys::Group(id))) { group = keys::Group(id); ui::Sub(group); }
            ImGui::PushID(i);
            bool choosing = keys::Capturing() == i;
            ui::Row(keys::What(id), kw + gap + xw);
            char label[48]; snprintf(label, sizeof label, "%s###key", choosing ? "press a key" : keys::Name(id));
            if (ui::Button(label, ImVec2(kw, 0), choosing)) { if (!choosing) keys::Capture(id); }
            if (ImGui::IsItemHovered()) ImGui::SetTooltip(choosing ? "Press the new key. Esc leaves it as it was." : "Click, then press the new key. Right-click: back to %s.", keys::VkName(keys::Default(id)));
            if (ImGui::IsItemClicked(ImGuiMouseButton_Right)) keys::Set(id, keys::Default(id));
            ImGui::SameLine(0, gap);
            ImGui::BeginDisabled(keys::Vk(id) == 0 || id == keys::Menu);     // without a menu key the trainer could not be opened again
            if (ui::Button("X")) keys::Set(id, 0);
            if (ImGui::IsItemHovered(ImGuiHoveredFlags_AllowWhenDisabled))
                ImGui::SetTooltip(id == keys::Menu ? "The menu always needs a key." : "No key for this.");
            ImGui::EndDisabled();
            ImGui::PopID();
        }
        ImGui::PopStyleVar(2);
        ImGui::Dummy(ImVec2(0, 3 * k));
        if (ui::Button("All keys back to default", ImVec2(-1, 0))) { keys::Defaults(); ui::Toast("Keys back to default"); }
        ui::Hint("A key can do one thing: giving it to another line takes it from the first. Flying moves with W A S D; Q and E turn a machine. Keys are kept between game starts.");
        DrawModActions();
    }
};

REGISTER_FEATURE(Keybinds);
