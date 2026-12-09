#include "creative.h"
#include "creative_placement.h"
#include "placement_ghost.h"
#include "placement_aim.h"
#include "rocks.h"
#include <iterator>
#include "earthworks_rain.h"
#include "teleport.h"
#include "../feature.h"
#include "../input.h"
#include "../menu.h"
#include "../ui.h"
#include "../log.h"
#include <cstdio>

namespace creative {
namespace {
bool localSite() {
    const auto& b = game::B();
    unsigned char net = 1, guest = 1;
    int player = -1;
    return game::FullRuntimeSupported() && game::Session() &&
           game::Read(b.networked, net) && !net && game::Read(b.guest, guest) && !guest &&
           game::Read(b.local_player, player) && player == 0;
}

struct Creative : Feature {
    int category = 2, kind = 0, item = 0;
    float scale = 1.f, half = 0.6f;
    uintptr_t session = 0;
    long long site = 0;
    bool released = false, movingPipe=false;
    placement::Aim aim{};
    placement::Pipe sourcePipe{};
    placement::PipeTarget pipeTarget{};
    rocks::World world{};
    placement::PipeSize pipeSize{};
    Edit edit{};
    game::Vec3 destination{};
    float heading{};
    UINT_PTR serial{}, ticket{};
    ULONGLONG posted{};
    const char* status = "";
    const char* Name() override { return "Place objects and shop materials"; }
    const char* Tab() override { return "Creative"; }
    void Reset() override { session = 0; site = 0; released = false; movingPipe=false; sourcePipe={}; aim.begin(); ticket = 0; status = ""; }
    void Shutdown() override { finishEdit(edit, status, true); Reset(); }
    void Tick() override {
        if (!game::OnMainThread()) return;
        finishEdit(edit, status);
        if (ticket && GetTickCount64()-posted>2000) { ticket=0; status="Delivery timed out. Click to retry."; }
        if (session && (!menu::Visible() || session != game::Session() || site != tp::SiteKey() || !localSite())) Reset();
    }
    void receive(UINT_PTR message, bool duringPresent) {
        if (!ticket || message!=ticket) return;
        ticket=0;
        game::Update();
        if (duringPresent || GetTickCount64()-posted>2000 || !menu::Visible() || category!=2 ||
            !input::GameFocused() || menu::Mouse()!=menu::MouseMode::Cursor || !localSite() || session!=game::Session() || site!=tp::SiteKey()) {
            status="Delivery cancelled."; return;
        }
        status=movingPipe ? placement::movePipe(sourcePipe,pipeTarget,heading) : deliver(item,destination,heading);
        if (movingPipe) { sourcePipe={}; aim.begin(); }
        Log("Creative %s at X %.2f Z %.2f: %s",shopItems[item].id,destination.x,destination.z,status);
    }
    void Draw() override {
        const char* categories[] = {"Trees", "Boulders", "Shop materials"};
        int pick = ui::Pick("Place", categories, 3, category);
        if (pick >= 0) category = pick;
        if (!localSite()) { ui::Hint("Load a local site to place objects."); return; }
        if (!game::B().creative_schedule) { ui::Hint("Creative placement requires a supported staging build."); return; }
        if (category == 0) {
            ImGui::Combo("Species", &kind, species, 3);
            ui::Slider("Tree scale", &scale, 0.5f, 2.f, "%.2fx");
        } else if (category==1) ui::Slider("Boulder half-size", &half, 0.25f, 3.f, "%.2f m");
        else {
            if (ImGui::BeginCombo("Shop item",shopItems[item].label)) {
                for (int i=0;i<int(std::size(shopItems));++i)
                    if (ImGui::Selectable(shopItems[i].label,i==item)) item=i;
                ImGui::EndCombo();
            }
            ui::Hint("Place on foot. Each click requests a free station delivery.");
        }
        if (ui::Button("Pick placement on ground")) start(false);
        if (category==2 && ui::Button("Move an existing pipe")) start(true);
        if (category==1 && ui::Button("Move an existing boulder") && !rocks::StartMove())
            ui::Warn("Rock physics unavailable.");
    }
    void start(bool move) {
        Reset();
        site=tp::SiteKey(); session=site ? game::Session() : 0;
        if (!session) return;
        if (category==1 && !world.bind()) { Reset(); ui::Warn("Rock shape unavailable."); return; }
        movingPipe=move;
        if (category==2 && item<2) {
            pipeSize=placement::stockPipe[item];
            unsigned char ready=0;
            const auto& b=game::B();
            placement::PipeSize configured{};
            if (game::Read(b.creative_pipe_config_ready,ready) && ready &&
                game::Read(b.creative_pipe_configs+item*b.creative_pipe_config_stride,configured) && configured.valid())
                pipeSize=configured;
        }
        aim.begin();
        status=move ? "Click the pipe you want to move." : "Click to place. Right-click to finish.";
    }

    void canvas() {
        auto& io = ImGui::GetIO();
        ImGui::SetNextWindowPos(ui::HudAnchor(), ImGuiCond_Always, {0,1});
        ImGui::Begin("##creative_place", nullptr, ImGuiWindowFlags_NoDecoration |
                     ImGuiWindowFlags_AlwaysAutoResize | ImGuiWindowFlags_NoMove);
        if (movingPipe) ImGui::TextUnformatted(sourcePipe.machine ? "Move selected pipe" : "Select a pipe");
        else if (category == 0) ImGui::Text("Plant %s  |  %.2fx", species[kind], scale);
        else if (category==2) ImGui::Text("Place %s",shopItems[item].label);
        else ImGui::Text("Place boulder  |  %.2f m across", half * 2);
        ImGui::TextUnformatted(status);
        if (!movingPipe || sourcePipe.machine)
            ImGui::Text("Hold R + move mouse to rotate  |  %.0f deg",aim.yaw*57.29578f);
        bool back = ImGui::Button("Back (RMB)");
        auto pos = ImGui::GetWindowPos(), sz = ImGui::GetWindowSize(), mouse = io.MousePos;
        ui::ReserveHud(sz.y);
        ImGui::End();
        if (back) { Reset(); return; }
        if (!input::GameFocused() || menu::Mouse() != menu::MouseMode::Cursor) { released = false; aim.rotating=false; return; }
        if (ImGui::IsKeyPressed(ImGuiKey_Escape) || ImGui::IsMouseClicked(ImGuiMouseButton_Right)) { Reset(); return; }
        if (!io.MouseDown[0]) released = true;
        bool inWorld=mouse.x>=0 && mouse.y>=0 && mouse.x<io.DisplaySize.x && mouse.y<io.DisplaySize.y &&
            !(mouse.x>=pos.x && mouse.y>=pos.y && mouse.x<pos.x+sz.x && mouse.y<pos.y+sz.y);
        game::Vec3 eye{},hit{}; float yaw,pitch,fov;
        double x0,z0,x1,z1;
        if (!game::Camera(eye,yaw,pitch,&fov) || !game::MapRect(x0,z0,x1,z1) || io.DisplaySize.y<=0) return;
        auto view=earth::View::camera(eye,yaw,pitch,fov,io.DisplaySize.x,io.DisplaySize.y);
        placement::Ghost ghost{view};
        const bool hold=ImGui::IsKeyDown(ImGuiKey_R);
        auto ray=view.ray(mouse.x,mouse.y);
        bool ground=inWorld && !(hold && aim.valid) && tp::GroundRay(eye,ray,hit) &&
            hit.x>=x0 && hit.x<x1 && hit.z>=z0 && hit.z<z1;
        const bool click=inWorld && released && ImGui::IsMouseClicked(ImGuiMouseButton_Left);
        if (movingPipe && !sourcePipe.machine) {
            if (!inWorld) return;
            double nearest=ground ? rocks::dot(rocks::subtract(hit,eye),ray) : 1500.;
            placement::Pipe picked{};
            const auto setter=game::Fn(game::B().creative_pipe_setter);
            for(size_t i=0,n=game::MachineCount();i<n;++i) {
                placement::Pipe candidate{};
                if (placement::readPipe(i,setter,candidate) && placement::hitPipe(candidate,eye,ray,nearest)) picked=candidate;
            }
            if (picked.machine) {
                ghost.pipe(picked.pose,picked.size);
                if (click && !ticket) {
                    released=false; sourcePipe=picked;
                    aim.begin(placement::pipeHeading(picked.pose));
                    status="Click the ground to move this pipe.";
                }
            }
            return;
        }
        if (!aim.update(hold,io.MouseDelta.x,mouse.x,mouse.y,ground?&hit:nullptr)) return;
        hit=aim.target;
        auto matrix=placement::upright(hit,aim.yaw);
        const char* reason=nullptr;
        if (category==0) ghost.tree(matrix,kind,scale);
        else if (category==1) {
            rocks::Rock rock{}; rock.shape=boulderVariant;
            rock.half[0]=rock.half[1]=rock.half[2]=half;
            rocks::Points points{};
            matrix=placement::upright(hit,0);
            reason=world.fit(rock,matrix,hit,aim.yaw,points);
            if (!reason) { ghost.hull(matrix,points); ghost.direction(matrix,half); hit=matrix.center(); }
        } else if (movingPipe || item<2) {
            auto size=movingPipe ? sourcePipe.size : pipeSize;
            placement::PipeTarget preview{};
            if (!placement::fitPipe(size,hit,aim.yaw,preview)) reason="Pipe footprint crosses unavailable terrain.";
            else { ghost.pipe(preview.pose,size); hit=preview.anchor;
                   if (click && !ticket) pipeTarget=preview; }
        } else {
            hit.y+=1.5;
            matrix=placement::upright(hit,aim.yaw);
            ghost.attachment(matrix,item);
        }
        if (reason) {
            if(inWorld) ImGui::GetForegroundDrawList()->AddText({mouse.x+12,mouse.y},IM_COL32(255,160,100,255),reason);
            return;
        }
        if (click) {
            released = false;
            if (ticket || edit.row) { status="Waiting for the previous placement."; return; }
            if (category==2) {
                auto wnd=static_cast<HWND>(ImGui::GetMainViewport()->PlatformHandleRaw);
                UINT msg=DeliveryMessage();
                if (!wnd || GetWindowThreadProcessId(wnd,nullptr)!=GetCurrentThreadId() || !msg) {
                    status="The game window is unavailable."; return;
                }
                destination=hit; heading=aim.yaw; posted=GetTickCount64();
                if (++serial==0) ++serial;
                ticket=serial;
                if (!PostMessageW(wnd,msg,ticket,0)) { ticket=0; status="Could not request delivery."; }
                else status="Requesting station delivery.";
            } else status=scheduleEdit(edit, category==0 ? Object::Tree : Object::Rock,
                                       kind, category==0 ? scale : half, hit,aim.yaw);
            Log("Creative at X %.2f Z %.2f: %s", hit.x, hit.z, status);
        }
    }
};
REGISTER_FEATURE(Creative);
}
unsigned DeliveryMessage() {
    static const UINT message=RegisterWindowMessageW(L"DirtyTools.Creative.Delivery.27236198");
    return message;
}
void ReceiveDelivery(unsigned long long ticket, bool duringPresent) {
    g_feature_Creative.receive(ticket,duringPresent);
}
bool CanvasActive() { return g_feature_Creative.session != 0; }
bool DrawCanvas() {
    auto& tool = g_feature_Creative;
    if (!CanvasActive()) return false;
    if (!game::OnMainThread()) return true;
    tool.Tick();
    if (!CanvasActive()) return false;
    tool.canvas();
    return true;
}
}
