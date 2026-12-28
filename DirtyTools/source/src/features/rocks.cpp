#include "multiplayer.h"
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
#include <vector>
#include <algorithm>
#include <cmath>

namespace rocks {
namespace {
bool localSite() {
    return mp::authority(mp::role()) && game::B().rocks;
}

struct RockEditor : Feature {
    World world{};
    placement::Aim aim{};
    bool moveOnPick=false;
    uint64_t key=0;
    long long site=0;
    bool active=false, placing=false, wasDown=false;
    bool brush=false;          // the destroy brush: every boulder in the circle, no selection and no confirmation
    static constexpr size_t kShowMost=400;     // rocks outlined in the preview; the count is never capped
    static constexpr size_t kRemoveMost=256;   // removals a frame while the button is held
    float radius=5.f;
    int brushGone=0, brushHeld=0;
    Action pendingAction=Select;
    char status[144]{};
    const char* Name() override { return "Individual rocks"; }
    const char* Page() override { return "Boulders"; }
    const char* Tab() override { return "Creative"; }
    bool HasPage() override { return false; }
    int Order() override { return 25; }
    void Reset() override { active=false; placing=false; key=0; wasDown=false; moveOnPick=false; brush=false; pendingAction=Select; aim.begin(); }
    void Tick() override {
        if (active && (!menu::Visible() || !localSite() || world.session!=game::Session() || site!=mp::editSite())) Reset();
    }
    void Draw() override {
        if (!localSite()) { ui::Hint("Only the host can edit existing rocks."); return; }
        ui::Hint("Click a rock to select it. Move places it on the ground, Break uses the crusher, and Destroy removes it.");
        if (ui::Button("Select a rock") && !start(false)) ui::Warn("Rock physics unavailable.");
        ui::Hint("Destroy brush: hold the left button to delete every boulder inside the circle at once. No confirmation.");
        if (ui::Button("Destroy brush") && !startBrush()) ui::Warn("Rock physics unavailable.");
    }
    bool startBrush() {
        if (!start(false)) return false;
        brush=true; brushGone=0; brushHeld=0;
        std::snprintf(status,sizeof status,"Hold the left button over the boulders to delete. Wheel adjusts radius.");
        return true;
    }
    bool start(bool move) {
        menu::DeselectTools();
        Reset();
        site=mp::editSite();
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
        outline(view,rock,matrix);
    }
    void outline(const earth::View& view,const Rock& rock,const Pose& matrix) {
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
    void controls() {
        if (brush) {
            ui::Sub("Boulder destroy brush (Esc to deselect)");
            // Ctrl-click accepts free text, including NaN. Disarm before any canvas input.
            float requested=radius;
            ImGui::SliderFloat("Radius (m)",&requested,1.f,50.f,"%.1f");
            if (!World::validRadius(requested)) {
                Reset();
                ui::Toast("Brush deselected. Enter a radius from 1 to 50 m.");
                return;
            }
            radius=requested;
            ImGui::TextUnformatted("Hold LMB: deletes every boulder in the circle. Wheel adjusts radius.");
            ImGui::Text("Deleted this session: %d",brushGone);
            if (brushHeld) ImGui::Text("Left %d held by a machine, belt or chain.",brushHeld);
            ImGui::TextUnformatted(status);
            if (ImGui::Button("Deselect tool (Esc)")) Reset();
            return;
        }
        ui::Sub("Selected rock tool (Esc to deselect)");
        if (key) ImGui::Text("Rock %016llX",key);
        if (placing) ImGui::Text("Hold R + move mouse to rotate (%.0f deg). Click to place.",aim.yaw*57.29578f);
        else ImGui::TextUnformatted(status);
        ImGui::BeginDisabled(!key || !input::GameFocused() || menu::Mouse()!=menu::MouseMode::Cursor);
        if (ImGui::Button(placing?"Cancel move":"Move")) { placing=!placing; aim.begin(); }
        ImGui::SameLine(); if (ImGui::Button("Break")) pendingAction=Break;
        ImGui::SameLine(); if (ImGui::Button("Destroy")) pendingAction=Destroy;
        ImGui::EndDisabled();
        if (ImGui::Button("Deselect tool (Esc)")) Reset();
    }
    void brushCanvas(const earth::View& view,Vec3 eye,bool down,bool focused);
    void canvas() {
        auto& io=ImGui::GetIO();
        bool focused=input::GameFocused();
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
        if (brush) { brushCanvas(view,eye,down,focused); return; }
        if (key) outline(view,rock);

        if (pendingAction!=Select) {
            const auto action=pendingAction;
            pendingAction=Select;
            if (focused && key) command(action);
            return;
        }
        if (!focused || !menu::ToolPointer()) { aim.rotating=false; return; }
        const auto mouse=menu::ToolMouse();
        if (!placing && !click) return;
        const Vec3 ray=view.ray(mouse.x,mouse.y);
        Vec3 hit{};
        bool hold=ImGui::IsKeyDown(ImGuiKey_R);
        bool ground=!(placing && hold && aim.valid) && tp::GroundRay(eye,ray,hit);
        if (placing) {
            const float turn=menu::Mouse()==menu::MouseMode::Camera ? 0 : io.MouseDelta.x;
            if (!aim.update(hold,turn,mouse.x,mouse.y,ground?&hit:nullptr)) return;
            Pose preview{};
            Points points{};
            if (!world.editorPose(rock,preview)) return;
            if (const char* reason=world.fit(rock,preview,aim.target,aim.yaw,points)) {
                ImGui::GetForegroundDrawList()->AddText({mouse.x+11,mouse.y},IM_COL32(255,160,100,255),reason);
                return;
            }
            placement::Ghost ghost{view};
            ghost.hull(preview,points);
            ghost.direction(preview,rock.half[0]);
            if (click) command(Move,aim.target);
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
void RockEditor::brushCanvas(const earth::View& view,Vec3 eye,bool down,bool focused) {
    if (!focused || !menu::ToolPointer()) return;
    auto& io=ImGui::GetIO();
    const float requested=radius+io.MouseWheel*0.5f;
    if (!std::isfinite(requested)) { Reset(); return; }
    radius=std::clamp(requested,1.f,50.f);
    const auto mouse=menu::ToolMouse();
    Vec3 hit{};
    if (!tp::GroundRay(eye,view.ray(mouse.x,mouse.y),hit) || !finite(hit)) {
        ImGui::GetForegroundDrawList()->AddText({mouse.x+11,mouse.y},IM_COL32(255,160,100,255),"Aim at the ground.");
        return;
    }
    // One scan a frame: the preview's outlines and count, and what a held button removes, are the same rocks.
    World::Circle circle;
    const bool scanned=world.scan(hit,radius,circle,kShowMost);
    if (scanned) for (auto& [rock,matrix]:circle.shown) outline(view,rock,matrix);
    auto draw=ImGui::GetBackgroundDrawList();
    ImVec2 prev{}; bool visible=false;
    const int n=std::clamp(int(radius*4),32,160);
    for (int i=0;i<=n;++i) {
        const double a=i*6.283185307179586/n, x=hit.x+radius*std::cos(a), z=hit.z+radius*std::sin(a);
        float y=float(hit.y); ImVec2 point{};
        if (!game::GroundHeight(x,z,y)) y=float(hit.y);
        const bool next=view.project({x,y+0.05,z},point.x,point.y);
        if (visible && next) draw->AddLine(prev,point,IM_COL32(255,90,70,255),2.5f);
        visible=next; prev=point;
    }
    auto text=ImGui::GetForegroundDrawList();
    if (!scanned) {
        text->AddText({mouse.x+14,mouse.y+6},IM_COL32(255,160,100,255),"Could not read the boulders.");
        return;
    }
    // The count is every rock the brush will remove; held rocks are neither outlined nor counted in it.
    char label[128];
    const size_t count=circle.removable.size();
    int len=std::snprintf(label,sizeof label,"%zu boulder%s to remove  |  %.1f m",count,count==1?"":"s",radius);
    if (count>circle.shown.size() && len>0 && size_t(len)<sizeof label)
        len+=std::snprintf(label+len,sizeof label-len,"\n(outlining the first %zu)",circle.shown.size());
    if (circle.held && len>0 && size_t(len)<sizeof label)
        std::snprintf(label+len,sizeof label-len,"\n%zu held by a machine, belt or chain: left",circle.held);
    text->AddText({mouse.x+14,mouse.y+6},IM_COL32(255,255,255,255),label);
    brushHeld=int(circle.held);
    if (!down || circle.removable.empty()) return;
    int held=0;
    const int gone=world.destroy(circle.removable,kRemoveMost,held);
    brushHeld+=held;
    if (gone) {
        brushGone+=gone;
        std::snprintf(status,sizeof status,"Deleted %d boulder%s.",gone,gone==1?"":"s");
        Log("rocks: destroy brush removed %d at X %.1f Z %.1f radius %.1f",gone,hit.x,hit.z,radius);
    }
}
REGISTER_FEATURE(RockEditor);
}
bool StartMove() { return g_feature_RockEditor.start(true); }
void DrawTools() { g_feature_RockEditor.Draw(); }
bool CanvasActive() { return g_feature_RockEditor.active; }
bool BackFromCanvas() {
    auto& tool=g_feature_RockEditor;
    if (!tool.active) return false;
    tool.Reset();
    return true;
}
void DrawToolControls() { if (CanvasActive()) g_feature_RockEditor.controls(); }
bool DrawCanvas() {
    auto& tool=g_feature_RockEditor;
    if (!tool.active) return false;
    if (!game::OnMainThread()) return true;
    if (!localSite() || tool.world.session!=game::Session() || tool.site!=mp::editSite()) { tool.Reset(); return false; }
    __try { tool.canvas(); }
    __except(EXCEPTION_EXECUTE_HANDLER) {
        tool.Reset();
        Log("rocks: native rock access failed, closing editor");
        ui::Toast("Rock access failed. Editor closed.");
    }
    return true;
}
}
