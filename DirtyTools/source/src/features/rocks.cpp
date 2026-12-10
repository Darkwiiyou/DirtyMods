#include "rocks.h"
#include "placement_ghost.h"
#include "placement_aim.h"
#include "earthworks_rain.h"
#include "teleport.h"
#include "../feature.h"
#include "../menu.h"
#include "../input.h"
#include "../ui.h"
#include "../log.h"
#include <cstdio>

namespace rocks {
namespace {
bool localSite() {
    unsigned char network=1,guest=1;
    int player=-1;
    const auto& b=game::B();
    return game::FullRuntimeSupported() && b.rocks && game::Read(b.networked,network) && !network &&
           game::Read(b.guest,guest) && !guest && game::Read(b.local_player,player) && player==0;
}

struct RockEditor : Feature {
    World world{};
    placement::Aim aim{};
    bool moveOnPick=false;
    uint64_t key=0;
    long long site=0;
    bool active=false, placing=false, wasDown=false;
    char status[144]{};
    const char* Name() override { return "Individual rocks"; }
    const char* Page() override { return "Rocks"; }
    const char* Tab() override { return "World"; }
    int Order() override { return 25; }
    void Reset() override { active=false; placing=false; key=0; wasDown=false; moveOnPick=false; aim.begin(); }
    void Tick() override {
        if (active && (!menu::Visible() || !localSite() || world.session!=game::Session() || site!=tp::SiteKey())) Reset();
    }
    void Draw() override {
        if (!localSite()) { ui::Hint("Open a local site on a supported staging build to edit rocks."); return; }
        ui::Hint("Click a rock to select it. Move places it on the ground, Break uses the crusher, and Destroy removes it.");
        if (ui::Button("Select a rock") && !start(false)) ui::Warn("Rock physics unavailable.");
    }
    bool start(bool move) {
        Reset();
        site=tp::SiteKey();
        if (!localSite() || !site || !world.bind()) return false;
        active=true; wasDown=true; moveOnPick=move;
        std::snprintf(status,sizeof status,"Click the rock you want to edit.");
        return true;
    }
    void command(Action action,Vec3 target={}) {
        int pieces=0;
        const char* result=world.act(key,action,target,pieces,aim.yaw);
        std::snprintf(status,sizeof status,"%s",result);
        if (pieces) std::snprintf(status,sizeof status,"%s %d fragments queued.",result,pieces);
        Log("rocks: %016llX - %s",key,status);
        placing=false;
        if (world.find(world.session,key)<0) key=0;
    }

    void outline(const earth::View& view,const Rock& rock) {
        Pose matrix;
        if (!world.editorPose(rock,matrix)) return;
        ImVec2 corners[8];
        bool visible[8];
        for (int i=0;i<8;++i) {
            Vec3 v=matrix.worldVector((i&1?1:-1)*rock.half[0],(i&2?1:-1)*rock.half[1],(i&4?1:-1)*rock.half[2]);
            Vec3 c=matrix.center();
            visible[i]=view.project({c.x+v.x,c.y+v.y,c.z+v.z},corners[i].x,corners[i].y);
        }
        auto draw=ImGui::GetBackgroundDrawList();
        for (int i=0;i<8;++i) for (int bit:{1,2,4}) {
            int j=i|bit;
            if (i!=j && visible[i] && visible[j]) draw->AddLine(corners[i],corners[j],IM_COL32(80,240,200,245),2);
        }
    }
    void canvas() {
        auto& io=ImGui::GetIO();
        bool focused=input::GameFocused() && menu::Mouse()==menu::MouseMode::Cursor;
        const int button=GetSystemMetrics(SM_SWAPBUTTON)?VK_RBUTTON:VK_LBUTTON;
        bool down=io.MouseDown[0] || (GetAsyncKeyState(button)&0x8000);
        bool click=io.MouseClicked[0] || (down && !wasDown);
        wasDown=down;
        Vec3 eye;
        float yaw,pitch,fov;
        if (!game::Camera(eye,yaw,pitch,&fov) || io.DisplaySize.y<=0) { Reset(); return; }
        auto view=earth::View::camera(eye,yaw,pitch,fov,io.DisplaySize.x,io.DisplaySize.y);
        int index=-1;
        Rock rock{};
        if (key && !world.resolve(key,index,rock)) {
            key=0; placing=false;
            std::snprintf(status,sizeof status,"That rock is gone. Select another.");
        }
        if (key) outline(view,rock);

        ImGui::SetNextWindowPos(ui::HudAnchor(),ImGuiCond_Always,{0,1});
        ImGui::PushStyleColor(ImGuiCol_WindowBg,ui::kPaperTop);
        Action action=Select;
        ImGui::Begin("##rock_tools",nullptr,ImGuiWindowFlags_AlwaysAutoResize|ImGuiWindowFlags_NoDecoration|ImGuiWindowFlags_NoMove);
        if (key) ImGui::Text("Rock %016llX  |  %.0f kg",key,rock.mass);
        else ImGui::TextUnformatted("Individual rocks");
        if (placing) ImGui::Text("Hold R + move mouse to rotate (%.0f deg). Click to place.",aim.yaw*57.29578f);
        else ImGui::TextUnformatted(status);
        menu::FreelookHint();
        ImGui::BeginDisabled(!key || !focused);
        if (ImGui::Button(placing?"Cancel move":"Move")) { placing=!placing; aim.begin(); }
        ImGui::SameLine(); if (ImGui::Button("Break")) action=Break;
        ImGui::SameLine(); if (ImGui::Button("Destroy")) action=Destroy;
        ImGui::EndDisabled();
        ImGui::SameLine(); bool back=ImGui::Button("Back");
        auto pos=ImGui::GetWindowPos(), size=ImGui::GetWindowSize(), mouse=io.MousePos;
        ui::ReserveHud(size.y);
        bool overTools=mouse.x>=pos.x && mouse.y>=pos.y && mouse.x<pos.x+size.x && mouse.y<pos.y+size.y;
        ImGui::End();
        ImGui::PopStyleColor();
        if (!focused) { aim.rotating=false; return; }
        if (back || ImGui::IsKeyPressed(ImGuiKey_Escape) || ImGui::IsMouseClicked(ImGuiMouseButton_Right)) {
            if (placing && !back) placing=false;
            else Reset();
            return;
        }
        if (action!=Select) { command(action); return; }
        bool inWorld=!overTools && mouse.x>=0 && mouse.y>=0 && mouse.x<io.DisplaySize.x && mouse.y<io.DisplaySize.y;
        if (!placing && (!inWorld || !click)) return;
        const Vec3 ray=view.ray(mouse.x,mouse.y);
        Vec3 hit{};
        bool hold=ImGui::IsKeyDown(ImGuiKey_R);
        bool ground=inWorld && !(placing && hold && aim.valid) && tp::GroundRay(eye,ray,hit);
        if (placing) {
            if (!aim.update(hold,io.MouseDelta.x,mouse.x,mouse.y,ground?&hit:nullptr)) return;
            Pose preview{};
            Points points{};
            if (!world.editorPose(rock,preview)) return;
            if (const char* reason=world.fit(rock,preview,aim.target,aim.yaw,points)) {
                if (inWorld) ImGui::GetForegroundDrawList()->AddText({mouse.x+11,mouse.y},IM_COL32(255,160,100,255),reason);
                return;
            }
            placement::Ghost ghost{view};
            ghost.hull(preview,points);
            ghost.direction(preview,rock.half[0]);
            if (inWorld && click) command(Move,aim.target);
        } else {
            double end=ground ? std::clamp(dot(subtract(hit,eye),ray),0.,1500.) : 1500.;
            uint64_t found=0;
            bool ok=world.pick(eye,ray,end,found);
            key=ok?found:0;
            if (key && moveOnPick) { placing=true; aim.begin(); }
            std::snprintf(status,sizeof status,"%s",!ok?"Could not read the rock shapes.":
                          key?"Choose an action or click a different rock.":"No rock under the cursor.");
        }
    }
};
REGISTER_FEATURE(RockEditor);
}
bool StartMove() { return g_feature_RockEditor.start(true); }
bool CanvasActive() { return g_feature_RockEditor.active; }
bool DrawCanvas() {
    auto& tool=g_feature_RockEditor;
    if (!tool.active) return false;
    if (!game::OnMainThread()) return true;
    if (!localSite() || tool.world.session!=game::Session() || tool.site!=tp::SiteKey()) { tool.Reset(); return false; }
    __try { tool.canvas(); }
    __except(EXCEPTION_EXECUTE_HANDLER) {
        tool.Reset();
        Log("rocks: native rock access failed, closing editor");
        ui::Toast("Rock access failed. Editor closed.");
    }
    return true;
}
}
