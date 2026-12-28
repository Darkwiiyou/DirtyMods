#include "multiplayer.h"
#include "creative.h"
#include "creative_placement.h"
#include "tree_brush.h"
#include "destroy_brush_ui.h"
#include "placement_ghost.h"
#include "placement_aim.h"
#include "rocks.h"
#include "trees.h"
#include <iterator>
#include "earthworks_rain.h"
#include "teleport.h"
#include "../feature.h"
#include "../input.h"
#include "../menu.h"
#include "../settings.h"
#include "../ui.h"
#include "../log.h"
#include <cstdio>

namespace creative {
namespace {
bool localSite() {
    return mp::authority(mp::role());
}

struct Creative : Feature {
    int category = 2, kind = 0, item = 0;
    float scale = 1.f, half = 0.6f;
    uintptr_t session = 0;
    long long site = 0;
    enum class Action { Place, MovePipe, MoveTree, DeleteTree, BrushTrees, DeleteShop };
    Action action=Action::Place;
    mp::Role started=mp::Role::None;
    bool reviewed=false;
    mp::Kind requestKind() const {
        return category==0 ? mp::Kind::Tree : category==1 ? mp::Kind::Boulder : mp::Kind::Delivery;
    }
    bool released=false, pickedTree=false;
    Tree sourceTree{};
    TreeBrush treeBrush{};
    float brushRadius=5.f;
    int brushGone=0;
    ShopTarget shop{};
    Transplant transplant{};
    HWND editWindow{};
    bool finishPosted=false;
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
    void LoadSettings() override { category=int(settings::F("creative.category",2,0,2)); }
    void SaveSettings() override { settings::Set("creative.category",float(category)); }
    void Reset() override { reviewed=false; session = 0; site = 0; released = false; action=Action::Place; pickedTree=false; shop={}; sourcePipe={}; aim.begin(); ticket = 0; status = ""; }
    void Shutdown() override { finishEdit(edit, status, true); Reset(); }
    void Tick() override {
        if (!game::OnMainThread()) return;
        finishEdit(edit, status);
        if (transplant.session && (!localSite() || transplant.session!=game::Session() || transplant.site!=mp::editSite())) {
            transplant={}; finishPosted=false;
        }
        if (transplant.session && !edit.row && !finishPosted && editReady())
            finishPosted=PostMessageW(editWindow,DeliveryMessage(),0,0)!=0;
        if (ticket && GetTickCount64()-posted>2000) { if (reviewed) Reset(); ticket=0; status="Edit timed out. Click to retry."; }
        if (session && (!menu::Visible() || session != game::Session() || site != mp::editSite() ||
            mp::role()!=started || (!localSite() && (action!=Action::Place || !mp::allowed(requestKind()))))) Reset();
    }
    void receive(UINT_PTR message, bool duringPresent) {
        if (!message && finishPosted) {
            finishPosted=false;
            if (!transplant.session || duringPresent) return;
            game::Update();
            if (localSite() && !editReady()) return;
            status=localSite() ? transplant.finish() : "Tree move cancelled after site change.";
            transplant={}; pickedTree=false;
            Log("Creative tree move: %s",status);
            return;
        }
        if (!ticket || message!=ticket) return;
        ticket=0;
        game::Update();
        if (duringPresent || GetTickCount64()-posted>2000 || !menu::Visible() ||
            !input::GameFocused() || !localSite() || started!=mp::role() || session!=game::Session() || site!=mp::editSite()) {
            if (reviewed) Reset();
            status="Edit cancelled."; return;
        }
        switch (action) {
        case Action::MoveTree:
            status=transplant.begin(edit,sourceTree,destination);
            break;
        case Action::DeleteTree:
            status=eraseTree(sourceTree)==TreeRemoval::Removed?"Selected tree deleted.":"Deletion unconfirmed. Check the tree and its attachments.";
            pickedTree=false;
            break;
        case Action::BrushTrees: {
            bool stopped;
            const size_t gone=treeBrush.apply(stopped);
            brushGone+=int(gone);
            Log("trees: destroy brush removed %zu at X %.1f Z %.1f radius %.1f",gone,destination.x,destination.z,brushRadius);
            if (stopped) {
                Reset();
                ui::Toast("Tree removal unconfirmed. Brush deselected.");
            } else status=gone ? "" : "Trees changed or unavailable. Aim again.";
            return;
        }
        case Action::DeleteShop:
            status=eraseShopItem(shop); shop={};
            break;
        case Action::MovePipe:
            status=placement::movePipe(sourcePipe,pipeTarget,heading);
            sourcePipe={}; aim.begin();
            break;
        case Action::Place:
            status=deliver(item,destination,heading);
            break;
        }
        Log("Creative edit: %s",status);
        if (reviewed) { ui::Toast("%s",status); Reset(); }
    }
    void post(game::Vec3 point) {
        if (ticket || edit.row || transplant.session) { status="Waiting for the previous edit."; return; }
        editWindow=static_cast<HWND>(ImGui::GetMainViewport()->PlatformHandleRaw);
        UINT msg=DeliveryMessage();
        if (!editWindow || GetWindowThreadProcessId(editWindow,nullptr)!=GetCurrentThreadId() || !msg) {
            status="The game window is unavailable."; return;
        }
        destination=point; heading=aim.yaw; posted=GetTickCount64();
        if (++serial==0) ++serial;
        ticket=serial;
        if (!PostMessageW(editWindow,msg,ticket,0)) { ticket=0; status="Could not request the edit."; }
        else status="Edit requested.";
    }
    void Draw() override {
        if (reviewed) { ui::Hint("Waiting for station delivery."); return; }
        const char* categories[] = {"Trees", "Boulders", "Shop materials"};
        int pick = ui::Pick("Place", categories, 3, category);
        if (pick >= 0 && pick != category) { menu::DeselectTools(); category = pick; }
        DrawPlacement();
        if (!localSite()) return;
        if (category==0 && action!=Action::BrushTrees) trees::DrawTools();
        if (category==1) { ui::Sub("Existing boulders"); rocks::DrawTools(); }
    }
    void DrawPlacement() {
        if (!localSite()) {
            if (mp::role()!=mp::Role::Guest) { ui::Hint("Load a supported site to place objects."); return; }
            if (!mp::allowed(requestKind())) { ui::Hint("Ask the host to grant requests in Game > Multiplayer."); return; }
            ui::Hint("Click to request a new object. Only the host can move or delete existing objects.");
        }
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
        if (ui::Button("Pick placement on ground")) start(Action::Place);
        if (!localSite()) return;
        if (category==2 && ui::Button("Move an existing pipe")) start(Action::MovePipe);
        if (category==0) {
            ui::Sub("Existing trees");
            if (ui::Button("Move an existing tree")) start(Action::MoveTree);
            if (ui::Button("Delete an existing tree")) start(Action::DeleteTree);
            if (ui::Button("Destroy brush")) start(Action::BrushTrees);
            if (action!=Action::BrushTrees) ui::Hint("Hold to remove standing trees in a circle without confirmation. Fallen trees and logs stay.");
        }
        if (category==2 && ui::Button("Delete an existing shop item")) start(Action::DeleteShop);
    }
    void start(Action choice) {
        menu::DeselectTools();
        Reset();
        started=mp::role();
        if (!localSite() && (choice!=Action::Place || !mp::allowed(requestKind()))) return;
        site=mp::editSite(); session=site ? game::Session() : 0;
        if (!session) return;
        if (category==1 && !world.bind()) { Reset(); ui::Warn("Rock shape unavailable."); return; }
        action=choice;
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
        if (action==Action::BrushTrees) { brushGone=0; treeBrush.count=0; }
        else if (action==Action::MoveTree || action==Action::DeleteTree) status="Click the ground at the base of a standing tree.";
        else if (action==Action::DeleteShop) status="Click a pipe or attachment to select it.";
        else if (action==Action::MovePipe) status="Click the pipe you want to move.";
        else status="Click to place. Esc to finish.";
    }

    void controls() {
        if (action==Action::BrushTrees) {
            ui::Sub("Tree destroy brush (Esc to deselect)");
            if (!removal::controls(brushRadius,brushGone)) { Reset(); return; }
            if (*status) ImGui::TextUnformatted(status);
            if (ImGui::Button("Deselect tool (Esc)")) Reset();
            return;
        }
        ui::Sub("Selected tool (Esc to deselect)");
        const bool movingPipe=action==Action::MovePipe;
        const bool treeTool=action==Action::MoveTree || action==Action::DeleteTree;
        if (treeTool) ImGui::TextUnformatted(action==Action::MoveTree?"Move standing tree":"Delete standing tree");
        else if (action==Action::DeleteShop) ImGui::TextUnformatted("Delete shop item");
        else if (movingPipe) ImGui::TextUnformatted(sourcePipe.machine ? "Move selected pipe" : "Select a pipe");
        else if (category == 0) ImGui::Text("Plant %s  |  %.2fx", species[kind], scale);
        else if (category==2) ImGui::Text("Place %s",shopItems[item].label);
        else ImGui::Text("Place boulder  |  %.2f m across", half * 2);
        ImGui::TextUnformatted(status);
        if ((action==Action::DeleteTree && pickedTree) || (action==Action::DeleteShop && shop.machine)) {
            if (shop.machine) ImGui::Text("%s | slot %zu",shopItems[shop.item].label,shop.slot);
            else ImGui::Text("Tree at X %.1f, Z %.1f",sourceTree.root.x,sourceTree.root.z);
            ImGui::BeginDisabled(ticket || !input::GameFocused() || menu::Mouse()!=menu::MouseMode::Cursor);
            if (ImGui::Button("Confirm deletion")) post({});
            ImGui::EndDisabled();
        }
        if (action==Action::Place || (movingPipe && sourcePipe.machine))
            ImGui::Text("Hold R + move mouse to rotate  |  %.0f deg",aim.yaw*57.29578f);
        if (ImGui::Button("Deselect tool (Esc)")) Reset();
    }
    void canvas() {
        auto& io=ImGui::GetIO();
        const bool movingPipe=action==Action::MovePipe;
        const bool treeTool=action==Action::MoveTree || action==Action::DeleteTree;
        if (!menu::ToolPointer()) { released=false; aim.rotating=false; return; }
        if (!io.MouseDown[0]) released=true;
        const auto mouse=menu::ToolMouse();
        game::Vec3 eye{},hit{}; float yaw,pitch,fov;
        double x0,z0,x1,z1;
        if (!game::Camera(eye,yaw,pitch,&fov) || !game::MapRect(x0,z0,x1,z1) || io.DisplaySize.y<=0) return;
        auto view=earth::View::camera(eye,yaw,pitch,fov,io.DisplaySize.x,io.DisplaySize.y);
        placement::Ghost ghost{view};
        const bool hold=ImGui::IsKeyDown(ImGuiKey_R);
        auto ray=view.ray(mouse.x,mouse.y);
        bool ground=!(hold && aim.valid && (action==Action::Place || movingPipe)) && tp::GroundRay(eye,ray,hit) &&
            hit.x>=x0 && hit.x<x1 && hit.z>=z0 && hit.z<z1;
        const bool click=released && ImGui::IsMouseClicked(ImGuiMouseButton_Left);
        if (action==Action::BrushTrees) {
            if (ticket || transplant.session || edit.row) return;
            if (!removal::scroll(brushRadius,io.MouseWheel)) { Reset(); return; }
            auto draw=ImGui::GetForegroundDrawList();
            if (!ground || !rocks::finite(hit)) {
                draw->AddText({mouse.x+11,mouse.y},IM_COL32(255,160,100,255),"Aim at the ground.");
                return;
            }
            removal::ring(view,hit,brushRadius);
            if (!treeBrush.scan(hit,brushRadius)) {
                draw->AddText({mouse.x+11,mouse.y},IM_COL32(255,160,100,255),"Tree editing unavailable.");
                return;
            }
            for (size_t i=0;i<treeBrush.visible();++i) {
                const auto& root=treeBrush.shown[i].tree.root;
                ImVec2 marker;
                if (ghost.screen(root,marker)) ghost.draw->AddCircle(marker,6.f,placement::Ghost::edge,12,2.f);
                ghost.line(root,{root.x,root.y+3.,root.z});
            }
            removal::label(mouse,"tree",brushRadius,treeBrush.count,treeBrush.held);
            if (released && io.MouseDown[0] && treeBrush.count) post(hit);
            return;
        }
        if (treeTool) {
            if (pickedTree) {
                const int treeKind=speciesKind(sourceTree.speciesIndex);
                if (treeKind>=0) {
                    ghost.tree(treePose(sourceTree,sourceTree.root),treeKind,sourceTree.scale);
                    if (action==Action::MoveTree && ground)
                        ghost.tree(treePose(sourceTree,hit),treeKind,sourceTree.scale);
                }
            }
            if (!click || !ground || ticket || transplant.session || edit.row) return;
            released=false;
            if (pickedTree && action==Action::MoveTree) { post(hit); return; }
            TreeList list;
            if (!list.read() || !list.nearest(hit,2.0,sourceTree,pickedTree) || !pickedTree) {
                pickedTree=false; status="No single standing tree at that point."; return;
            }
            status=action==Action::MoveTree?"Click clear ground for the new root.":"Check the selected tree, then confirm deletion.";
            return;
        }
        if (action==Action::DeleteShop) {
            if (shop.machine) {
                auto m=placement::upright(shop.pos,0);
                placement::Pipe pipe;
                if (shop.item<2 && placement::readPipe(shop.slot,game::Fn(game::B().creative_pipe_setter),pipe))
                    ghost.pipe(pipe.pose,pipe.size);
                else if (shop.item>=2) ghost.attachment(m,shop.item);
            }
            if (!click || ticket) return;
            released=false; shop={};
            double nearest=ground?rocks::dot(rocks::subtract(hit,eye),ray)+0.05:1500.0;
            for (size_t i=0,n=game::MachineCount();i<n;++i) {
                ShopTarget candidate;
                if (!shopAt(i,candidate)) continue;
                if (candidate.item<2) {
                    placement::Pipe pipe;
                    if (!placement::readPipe(i,game::Fn(game::B().creative_pipe_setter),pipe) ||
                        !placement::hitPipe(pipe,eye,ray,nearest)) continue;
                } else {
                    auto offset=rocks::subtract(candidate.pos,eye);
                    double along=rocks::dot(offset,ray);
                    double miss2=rocks::dot(offset,offset)-along*along;
                    if (miss2>1.5*1.5 || along<0) continue;
                    double entry=std::max(0.0,along-std::sqrt(std::max(0.0,1.5*1.5-miss2)));
                    if (entry>=nearest) continue;
                    nearest=entry;
                }
                shop=candidate;
            }
            status=shop.machine?"Check the selected item, then confirm deletion.":"No shop item under the pointer.";
            return;
        }
        if (movingPipe && !sourcePipe.machine) {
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
        const float turn=menu::Mouse()==menu::MouseMode::Camera ? 0 : io.MouseDelta.x;
        if (!aim.update(hold,turn,mouse.x,mouse.y,ground?&hit:nullptr)) return;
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
            ImGui::GetForegroundDrawList()->AddText({mouse.x+12,mouse.y},IM_COL32(255,160,100,255),reason);
            return;
        }
        if (click) {
            released = false;
            if (ticket || edit.row || transplant.session) { status="Waiting for the previous placement."; return; }
            if (started==mp::Role::Guest) {
                status=mp::send({requestKind(),category==0?kind:category==2?item:0,aim.target.x,aim.target.z,
                                 category==0?scale:category==1?half:0.f,aim.yaw});
                return;
            }
            if (!localSite()) return;
            if (category==2) {
                post(hit);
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
bool CanvasActive() { return g_feature_Creative.session != 0 && !g_feature_Creative.reviewed; }
void SetCategory(int category) {
    if (category>=0 && category<3) g_feature_Creative.category=category;
}
bool BackFromCanvas() {
    if (!CanvasActive()) return false;
    g_feature_Creative.Reset();
    return true;
}
void DrawToolControls() { if (CanvasActive()) g_feature_Creative.controls(); }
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

const char* mp::applyCreative(const Request& r,game::Vec3 ground) {
    auto& tool=creative::g_feature_Creative;
    if (role()!=Role::Host || !game::OnMainThread() || tool.session || tool.edit.row || tool.transplant.session)
        return "Busy. Deselect the host's Creative tool and try again.";
    if (r.kind==Kind::Delivery) {
        if (game::Seat()>=0) return "The host must be on foot for a delivery.";
        if (r.item<2) {
            auto size=placement::stockPipe[r.item];
            const auto& b=game::B();
            unsigned char ready=0;
            placement::PipeSize configured{};
            if (game::Read(b.creative_pipe_config_ready,ready) && ready &&
                game::Read(b.creative_pipe_configs+r.item*b.creative_pipe_config_stride,configured) && configured.valid())
                size=configured;
            placement::PipeTarget target{};
            if (!placement::fitPipe(size,ground,r.yaw,target)) return "Pipe footprint unavailable.";
            ground=target.anchor;
        } else ground.y+=1.5;
        // Reuse the ordinary game-window dispatch, never deliver inside Present.
        tool.Reset();
        tool.session=game::Session(); tool.site=editSite(); tool.started=Role::Host;
        tool.item=r.item; tool.aim.yaw=r.yaw; tool.reviewed=true;
        tool.post(ground);
        if (!tool.ticket) { tool.Reset(); return "Could not queue delivery."; }
        return "Delivery requested. Watch for the station result.";
    }
    if (r.kind==Kind::Boulder) {
        rocks::World world{};
        if (!world.bind()) return "Rock physics unavailable.";
        rocks::Rock rock{}; rock.shape=creative::boulderVariant;
        rock.half[0]=rock.half[1]=rock.half[2]=r.size;
        auto matrix=placement::upright(ground,0);
        rocks::Points points{};
        if (auto why=world.fit(rock,matrix,ground,r.yaw,points)) return why;
        ground=matrix.center();
    }
    return creative::scheduleEdit(tool.edit,r.kind==Kind::Tree?creative::Object::Tree:creative::Object::Rock,
                                  r.item,r.size,ground,r.yaw);
}
