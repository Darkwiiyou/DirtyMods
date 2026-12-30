// DirtyTools native earthworks. Uses the same staging terrain accessors as the
// upstream Sky page. All terrain reads and commits run on the simulation thread.
#include "earthworks_math.h"
#include "earthworks_rain.h"
#include "earthworks_shape.h"
#include "earthworks_grade.h"
#include "restore_sweep.h"
#include "restore_snapshot.h"
#include "saved_ground.h"
#include "teleport.h"
#include "../menu.h"
#include "../input.h"
#include "../feature.h"
#include "../game.h"
#include "../ui.h"
#include "../log.h"
#include "imgui.h"
#ifndef DIRTYTOOLS_TEST
#include "earthworks_buttons.h"
#include "multiplayer.h"
#endif
#include <windows.h>
#include <array>
#include <chrono>
#include <cfloat>
#include <map>
#include <cstdio>
#include <cstring>

namespace {
using earth::Cell;
constexpr int replaceMode = 5;
constexpr int spreadMode=6, flattenMode=7, gradeMode=8, compactMode=9;
constexpr const char* brushNames[] = {"Pile","Circle","Excavate","Rain","Restore","Replace","Spread","Flatten","Grade","Compact"};
using ReadColumn = const Cell* (*)(uintptr_t, uint32_t);
using SetColumn = void (*)(uintptr_t, const int32_t*, const Cell*);
struct Tile { uint32_t index; int32_t local; int layer; double weight; Cell before, after; };

// 27212622 uses this call to build 0x8000 bytes of primary cells from the
// active site recipe. The three optional outputs are null in its base-only caller.
using RecipeBlock = void (*)(uintptr_t, int, int, Cell*, void*, void*, void*);
using BlockCells = std::array<Cell, 32 * 32>;
bool buildOriginal(RecipeBlock build, uintptr_t session, int bx, int bz, BlockCells& cells) {
    __try { build(session,bx,bz,cells.data(),nullptr,nullptr,nullptr); return true; }
    __except(EXCEPTION_EXECUTE_HANDLER) { return false; }
}

// Only occupied layers contribute to the terrain profile. An unused slot can
// retain a material ID, and moisture/compaction can change on untouched soil.
bool sameProfile(const Cell& a, const Cell& b) {
    if (std::memcmp(a.geometry,b.geometry,sizeof(float))) return false;
    for (int j=0;j<4;++j)
        if (a.depth[j]!=b.depth[j] || (a.depth[j]>0 && (a.material[j]&31)!=(b.material[j]&31))) return false;
    return true;
}

struct GhostColumn {
    double x,z,dx,dz,current,target;
};
double surface(const Cell& cell);
struct RestorePreview {
    static constexpr size_t maxPatches=1024;
    std::vector<GhostColumn> columns;
    size_t changed=0;
    bool valid=false;
    void clear() { columns.clear(); changed=0; valid=false; }
    void build(const std::vector<Tile>& tiles,uint32_t width,double x0,double z0,double dx,double dz) {
        changed=tiles.size();
        const bool merge=changed>maxPatches;
        uint32_t previous=0;
        for (const auto& tile:tiles) {
            const uint32_t col=tile.index%width;
            const double current=surface(tile.before),target=surface(tile.after);
            if (merge && !columns.empty() && col && tile.index==previous+1 &&
                columns.back().current==current && columns.back().target==target) {
                columns.back().dx+=dx;
            } else {
                columns.push_back({x0+col*dx,z0+(tile.index/width)*dz,dx,dz,current,target});
            }
            previous=tile.index;
        }
        // Preserve exact flat spans. On irregular terrain distribute the display
        // budget across the footprint without shading any unmodified columns.
        if (columns.size()>maxPatches) {
            for (size_t i=0;i<maxPatches;++i)
                columns[i]=columns[i*(columns.size()-1)/(maxPatches-1)];
            columns.resize(maxPatches);
        }
        valid=true;
    }
};
// Canvas controls may receive the Windows button state before ImGui's click event.
struct RestorePointer {
    bool wasDown = false;
    bool painting = false;
    game::Vec3 last{};
    void cancel(bool down) { wasDown = down; painting = false; }
    bool stamp(bool down, bool click, bool enter, const game::Vec3& point) {
        const bool press = !wasDown && (click || down);
        wasDown = down;
        if (press) painting = true;
        const bool moved = painting && down && std::hypot(point.x-last.x, point.z-last.z) >= 0.25;
        if (!down) painting = false;
        if (!press && !moved && !enter) return false;
        last = point;
        return true;
    }
};
// The staging surface sampler starts at the first float of the column
// and adds the four material thicknesses to reach its upper surface.
double surface(const Cell& cell) {
    float base;
    std::memcpy(&base,cell.geometry,sizeof base);
    double y=base;
    for (float layer:cell.depth) y+=layer;
    return y;
}

// Columns with additional vertical spans can represent caves or overhangs. Leave
// the entire block alone unless it has a plain, unambiguous ground surface.
bool plainBlock(uintptr_t levels, uint32_t block, bool& plain) {
    if (!levels) { plain=true; return true; }
    uintptr_t list[2]{};
    if (!game::ReadArrayAt(levels + size_t(block)*24, list, 4) || list[0]>list[1]) return false;
    plain=list[0]==list[1];
    return true;
}
// Additional spans are block-sized slabs. A slab can contain a roof in one
// column and empty cells in the rest. Match the height sampler's occupied
// layer test at the aimed local index before editing the primary surface.
bool hasUpperLayer(uintptr_t ground,uintptr_t levels,uint32_t block,int local,bool& occupied) {
    uintptr_t ids[2]{}, pool[2]{};
    if (!game::ReadArrayAt(levels+size_t(block)*24,ids,4) || !ids[0] || ids[1]<ids[0] ||
        (ids[1]-ids[0])%4 || !game::ReadArrayAt(ground+game::B().terrain.voxel_pool,pool,sizeof(BlockCells)) || !pool[0] || pool[1]<pool[0]) return false;
    const size_t slabs=(pool[1]-pool[0])/sizeof(BlockCells);
    if ((ids[1]-ids[0])/4>slabs) return false;
    occupied=false;
    for (uintptr_t addr=ids[0];addr!=ids[1];addr+=4) {
        uint32_t id;
        Cell upper;
        if (!game::ReadAt(addr,id) || id>=slabs ||
            !game::ReadAt(pool[0]+sizeof(BlockCells)*id+sizeof(Cell)*local,upper)) return false;
        for (float depth:upper.depth) if (!std::isfinite(depth) || depth!=0) {occupied=true;return true;}
    }
    return true;
}
bool readCell(ReadColumn get, uintptr_t ground, uint32_t i, Cell& out) {
    __try {
        const Cell* cell=get(ground,i);
        if (!cell) return false;
        out=*cell;
        return true;
    } __except(EXCEPTION_EXECUTE_HANDLER) { return false; }
}
bool putCell(SetColumn set, uintptr_t ground, const Tile& t) {
    int32_t at[]={int32_t(t.index),-1,t.local};
    __try { set(ground,at,&t.after); return true; }
    __except(EXCEPTION_EXECUTE_HANDLER) { return false; }
}
using Discharge = bool (*)(uintptr_t,const earth::Outlet*,int);
bool emitGrain(Discharge emit,uintptr_t session,const earth::Outlet& outlet,int id) {
    __try { return emit(session,&outlet,id); }
    __except(EXCEPTION_EXECUTE_HANDLER) { return false; }
}
using MaterialIds = std::array<int, std::size(earth::materials)>;

MaterialIds siteMaterials(bool rainMode) {
    MaterialIds ids;
    ids.fill(-1);
    if (!game::Session() || !game::OnMainThread()) return ids;
    const uintptr_t ledgerOffset = rainMode ? game::B().emitted_ledger : game::B().tally;
    uintptr_t ledger[2]{};
    if (!ledgerOffset || !game::ReadArray(ledgerOffset, ledger, sizeof(double)) || !ledger[0] || ledger[1] < ledger[0] ||
        (ledger[1] - ledger[0]) % sizeof(double)) return ids;
    uintptr_t span[2]{};
    const size_t stride=game::B().material_stride;
    if (!game::ReadArray(game::B().materials,span,stride) || !span[0] || span[1]<span[0] ||
        (span[1]-span[0])%stride || (span[1]-span[0])/stride>256) return ids;
    const size_t count = std::min({(span[1]-span[0])/stride, (ledger[1]-ledger[0])/sizeof(double),
                                   size_t(rainMode ? 16 : 32)});
    for (size_t i=0;i<count;++i) {
        uintptr_t text[2]{};
        char candidate[32]{};
        if (!game::ReadAt(span[0]+i*stride,text) || !text[0] || !text[1] || text[1]>=sizeof candidate ||
            !game::CopyIn(text[0], candidate, text[1])) continue;
        for (size_t k = 0; k < ids.size(); ++k) {
            const char* name = earth::materials[k].name;
            if (ids[k] < 0 && std::strlen(name) == text[1] && !std::memcmp(name,candidate,text[1])) {
                ids[k] = int(i);
                break;
            }
        }
    }
    return ids;
}

bool surfaceMaterialAt(const game::Vec3& point,int& material) {
    if (!game::Session() || !game::OnMainThread()) return false;
    const auto& build=game::B();
    const auto& terrain=build.terrain;
    const uintptr_t ground=game::Session()+build.ground;
    auto get=reinterpret_cast<ReadColumn>(game::Fn(game::B().cell_at));
    uint32_t width=0,depth=0,blocks=0;
    uintptr_t levels=0;
    double x0,z0,x1,z1;
    if (!get || !game::MapRect(x0,z0,x1,z1) || !(x1>x0 && z1>z0) ||
        !game::ReadAt(ground+terrain.width,width) || !game::ReadAt(ground+terrain.depth,depth) ||
        !game::ReadAt(ground+terrain.blocks_per_row,blocks) || !game::ReadAt(ground+terrain.levels,levels) ||
        !width || !depth || width>16384 || depth>16384 || blocks!=(width+31)/32 ||
        !(point.x>=x0 && point.x<x1 && point.z>=z0 && point.z<z1)) return false;
    const uint32_t x=uint32_t((point.x-x0)*width/(x1-x0));
    const uint32_t z=uint32_t((point.z-z0)*depth/(z1-z0));
    if (x>=width || z>=depth) return false;
    const uint32_t block=(z/32)*blocks+x/32;
    bool plain=false;
    if (!plainBlock(levels,block,plain)) return false;
    if (!plain) {
        bool upper=false;
        if (!hasUpperLayer(ground,levels,block,int(((z&31)<<5)|(x&31)),upper) || upper) return false;
    }
    Cell cell{};
    if (!readCell(get,ground,z*width+x,cell)) return false;
    const int layer=earth::top(cell);
    if (layer<0) return false;
    material=cell.material[layer]&31;
    return true;
}

struct Earthworks final : Feature {
    int material=1, mode=0;
    bool excavateAll=false;
    bool replaceAll=false;
    bool spreadAll=true, compactAll=true;
    size_t compacted=0;
    int gradeArea=-1, activeGrade=-1;
    double flatHeight=0;
    int replacement=0;
    float radius=5.0f;
    double tonnes=10.0;
    double maxTonnes=-1.0, rate=1.0;
    bool mix=false;
    int secondary=0, share=50; // secondary percentage by loose volume
    double strokeMass=0, credit=0;
    double appliedMass=0;
    bool eligible=false, writeFailed=false;
#ifndef DIRTYTOOLS_TEST
    earth::buttons::RateControl rateControl;
#endif
    float height=8.0f;
    bool canvas=false, dragging=false, pickingMaterial=false;
    earth::RainStroke rain{};
    uint32_t randomState=0x6d2b79f5u;
    bool pending=false;
#ifndef DIRTYTOOLS_TEST
    mp::Role started=mp::Role::None;
    bool requesting() const { return started==mp::Role::Guest; }
    static long long currentSite() { return mp::editSite(); }
#else
    static long long currentSite() { return tp::SiteKey(); }
#endif
    uintptr_t targetSession=0;
    long long siteKey=0;
    game::Vec3 centre{};
    // The game's backing array already includes any edits baked into the loaded site.
    // Generating the authored version instead can cost over a second per uncached block.
    bool originalSite=false, soloRestore=false;
    earth::SavedGround saved;
    using SaveState=earth::SavedGround::State;
    bool lastSave() const { return mode==4 && soloRestore && !originalSite; }
    const char* sourceLabel() const {
        if (originalSite) return earth::originalTerrain.bytes() ? "Original site (cached)" : "Original site (slow)";
        if (!soloRestore) return "Loaded base";
        switch (saved.status()) {
        case SaveState::Ready: return "Last save";
        case SaveState::NewSite: return "Site start (no save)";
        case SaveState::Waiting: return "Waiting for save";
        case SaveState::Loading: return "Reading last save";
        default: return "Last save unavailable";
        }
    }
    void refreshSave() {
        const auto& b=game::B();
        uintptr_t name[2]{}, path=0;
        char map[1024]{}, slot[1024]{};
        wchar_t wide[1024]{};
        earth::SavedGround::Grid g{};
        int origin[2]{};
        const auto ground=targetSession+b.ground;
        if (!b.save_path || !game::Read(b.save_path,path) || !path || !game::SitePath(name) ||
            !name[1] || name[1]>=sizeof map || !game::CopyIn(name[0],map,name[1]) ||
            !game::ReadAt(ground+b.terrain.width,g.w) || !game::ReadAt(ground+b.terrain.depth,g.d) ||
            !game::ReadAt(ground+b.terrain.origin,origin)) return saved.clear();
        g.x=origin[0]; g.z=origin[1];
        for (size_t i=0;i<sizeof slot;i++) {
            if (!game::ReadAt(path+i,slot[i])) return saved.clear();
            if (!slot[i]) break;
        }
        if (slot[sizeof slot-1] || !std::string_view(slot).ends_with(".save") ||
            !MultiByteToWideChar(CP_UTF8,MB_ERR_INVALID_CHARS,slot,-1,wide,1024)) return saved.clear();
        for (auto& c:wide) if (c==L'/') c=L'\\';
        if (!wcsstr(wide,L"\\saves\\") || wcsstr(wide,L"\\..\\") || wide[1]!=L':' || wide[2]!=L'\\')
            return saved.clear();
        saved.update(wide,map,g);
    }
    RestorePointer restorePointer{};
    struct OriginalBlock { BlockCells cells; uint64_t lastUse; };
    std::map<uint32_t,OriginalBlock> originals;
    uint64_t blockUse=0;
    RestorePreview hover;
    double sampledAt=-1;
    game::Vec3 sampledCentre{};
    float sampledRadius=0;
    std::vector<Tile> restoreTiles;
    earth::RestoreSweep sweep;
    enum class SweepStep { None, Add, Drain };
    bool sweepHealthy=false, recheckOnRelease=false, warming=false;
    size_t sweepRestored=0,batchWrites=0;
    uint64_t recipeBuilds=0;
    double motionAt=-1;
    game::Vec3 motionAnchor{};
    void cancelSweep() { sweep.clear(); recheckOnRelease=false; }
    char aimed[192]{};
    uint32_t aimedIndex=0;
    char lastRestore[480]{};
    char note[256]="Choose a brush, then click or drag on the ground.";
    const char* Name() override {return "Material and terrain";}
    const char* Page() override {return "Earthworks";}
    const char* Tab() override {return "Earthworks";}
    int Order() override {return 0;}
    void resetHover() { hover.clear(); sampledAt=-1; motionAt=-1; warming=false; aimed[0]=0; }
    void Reset() override {saved.clear(); soloRestore=false; pending=false; targetSession=0; canvas=false; dragging=false; pickingMaterial=false; activeGrade=-1; flatHeight=0; rain={}; restorePointer={}; originals.clear(); cancelSweep(); resetHover(); lastRestore[0]=0;}
    void Tick() override {
        if (targetSession && (game::Session()!=targetSession || currentSite()!=siteKey)) Reset();
#ifndef DIRTYTOOLS_TEST
        if (canvas && (!menu::Visible() || mp::role()!=started ||
            (requesting() && !mp::allowed(mp::Kind::Restore)))) Reset();
#endif
        if (canvas && lastSave()) {
            const auto prev=saved.status();
            const auto revision=saved.version();
            refreshSave();
            // Small saves can finish in a single tick without changing status.
            if (prev!=saved.status() || revision!=saved.version()) stopStroke(restorePointer.wasDown);
        }
        if (!pending) return;
        pending=false;
        if (mode==4) applyRestore(); else run();
    }
    void say(const char* msg) {std::snprintf(note,sizeof note,"%s",msg);}
    void stopStroke(bool down) {
        pending=false; dragging=false; rain={}; credit=strokeMass=0;
        restorePointer.cancel(down); cancelSweep(); resetHover(); lastRestore[0]=0;
    }
    void beginHold() {
        dragging=true; rain={}; credit=strokeMass=0;
        flatHeight=centre.y;
        compacted=0;
        cancelSweep(); resetHover();
    }
    bool usesDensity() const { return mode!=4 && mode!=replaceMode && mode!=compactMode; }
    bool allSelected() const {
        return (mode==2 && excavateAll) || (mode==replaceMode && replaceAll) ||
               (mode==spreadMode && spreadAll) || (mode==compactMode && compactAll);
    }
    // Catalogue positions stay fixed. Only a name resolved on this site can be written.
    const char* missingMaterial(const MaterialIds& ids) const {
        if (mode==4) return nullptr;
        if (!allSelected() && ids[material]<0) return earth::materials[material].name;
        if (mode==replaceMode && ids[replacement]<0) return earth::materials[replacement].name;
        if (mode==3 && mix && ids[secondary]<0) return earth::materials[secondary].name;
        return nullptr;
    }
    bool checkMaterials(const MaterialIds& ids) {
        const char* missing=missingMaterial(ids);
        if (!missing) return true;
        std::snprintf(note,sizeof note,"%s cannot use %s on this site.",brushNames[mode],missing);
        dragging=false;
        return false;
    }
    double flowRate() const { return rate*double(radius)*radius; }
    void flow(double dt,double now=0) {
        if (!dragging || !canEdit()) return;
        if (!usesDensity()) {
            if (mode==4) updateRestoreCanvas(true,false,false,now);
            else run();
            if (writeFailed) { dragging=false; cancelSweep(); }
            return;
        }
        if (mode==3) { shower(dt); return; }
        const double totalRate=flowRate();
        if (!(std::isfinite(dt) && dt>=0 && std::isfinite(totalRate) && totalRate>0 &&
              std::isfinite(maxTonnes) && (maxTonnes==-1 || maxTonnes>0))) {
            say("Use a positive rate and -1 for no hold limit or a positive hold limit.");
            dragging=false; cancelSweep(); return;
        }
        const double remaining=maxTonnes==-1 ? DBL_MAX : std::max(0.0,maxTonnes-strokeMass);
        credit=std::min(remaining,credit+std::min(dt,0.1)*totalRate);
        if (!(credit>0)) return;
        run(nullptr,true,SweepStep::None,now,credit);
        credit=std::max(0.0,credit-appliedMass);
        strokeMass+=appliedMass;
        if (writeFailed) { dragging=false; cancelSweep(); }
        if (!eligible) credit=0;
        if (maxTonnes!=-1 && strokeMass>=maxTonnes-1e-7) {
            dragging=false; cancelSweep(); say("Hold limit reached. Release to start a new hold.");
        }
    }
    bool pickMaterial(const game::Vec3& point) {
        int siteMaterial=-1;
        if (!surfaceMaterialAt(point,siteMaterial)) { say("No exposed ground material here. Try another spot."); return false; }
        const auto ids=siteMaterials(mode==3);
        const auto found=std::find(ids.begin(),ids.end(),siteMaterial);
        if (found==ids.end()) { say("This material is unavailable for the selected brush. Try another spot."); return false; }
        material=int(found-ids.begin());
        if (mode==2) excavateAll=false;
        if (mode==spreadMode) spreadAll=false;
        if (mode==compactMode) compactAll=false;
        if (mode==replaceMode) replaceAll=false;
        std::snprintf(note,sizeof note,"Picked %s. Click or drag to paint.",earth::materials[material].name);
        return true;
    }
    bool canEdit() {
        if (!targetSession || targetSession!=game::Session() || !siteKey || siteKey!=currentSite() || !game::OnMainThread() ||
            !game::FullRuntimeSupported()) {
            say("Load the supported staging site on its simulation thread."); return false;
        }
        unsigned char net=1,guest=1;
        int player=-1;
        if (!game::Read(game::B().networked,net)||!game::Read(game::B().guest,guest)||
            !game::Read(game::B().local_player,player)||net>1||guest||player!=0)
            {say("Use this brush in a local game or as the site host.");return false;}
        return true;
    }
    void applyRestore() {
        resetHover();
        sweepHealthy=false;
        run();
        std::snprintf(lastRestore, sizeof lastRestore, "%s%s%s", note, aimed[0] ? "\n" : "", aimed);
#ifndef DIRTYTOOLS_TEST
        Log("Restore at X %.2f Z %.2f radius %.2f m: %s", centre.x, centre.z, radius, lastRestore);
#endif
    }
    bool updateRestoreCanvas(bool down,bool click,bool enter,double now) {
        const bool continuing=restorePointer.painting && down && !enter;
        const bool stamp=restorePointer.stamp(down,click,enter,centre);
        dragging=restorePointer.painting;
        // Short taps can arrive after button-up. Keep queued coordinates through release
        // and subsequent presses, but discard them on focus loss or a site/tool change.
        const bool refresh=continuing && (sweep.lastRadius!=radius || now-sweep.lastFull>=0.25);
        const bool add=stamp || refresh;
        // Small overlapping strokes are cheap to recheck as loose soil settles.
        if (add && (!continuing || radius<=2)) sweep.endSegment();
        if (add && !continuing && sweep.order.empty()) sweepRestored=0;
        if (stamp && !continuing && radius<=2 && sweep.order.empty() &&
            (!originalSite || (hover.valid && centre.x==sampledCentre.x && centre.z==sampledCentre.z && radius==sampledRadius))) {
            applyRestore();
            if (sweepHealthy && down) {
                sweep.lastX=centre.x; sweep.lastZ=centre.z;
                sweep.lastRadius=radius; sweep.lastFull=now;
            }
            if (!sweepHealthy) leaveAim(down);
            return true;
        }
        if (!down && recheckOnRelease) {
            const auto x=sweep.lastX,z=sweep.lastZ,r=sweep.lastRadius;
            sweep.endSegment();
            if (r>0) sweep.add(sweep.grid,x,z,r,now);
            sweep.endSegment();
            recheckOnRelease=false;
        }
        if (add || !sweep.order.empty()) {
            recheckOnRelease|=add && down;
            resetHover();
            advanceSweep(add,now);
            if (!sweepHealthy) leaveAim(down);
            return true;
        }
        if (down) return false;
        const double travel=std::hypot(centre.x-sampledCentre.x,centre.z-sampledCentre.z);
        const double interval=travel>=0.125 ? 0.05 : 0.25;
        if (motionAt<0 || std::hypot(centre.x-motionAnchor.x,centre.z-motionAnchor.z)>=0.25) {
            motionAt=now;
            motionAnchor=centre;
        }
        // Keep the ring responsive while moving. Don't build a terrain recipe for a
        // passing cursor, even with a small brush crossing several block boundaries.
        if (now-motionAt<(originalSite && !earth::originalTerrain.bytes() ? 0.30 : 0.075) && (warming || !hover.valid || travel>=0.25 || radius!=sampledRadius)) {
            if (radius!=sampledRadius || travel>=0.25) hover.clear();
            aimed[0]=0;
            say("Pause to preview. Click or drag to restore.");
            return false;
        }
        if (warming || sampledAt<0 || radius!=sampledRadius || now-sampledAt>=interval) {
            warming=false;
            run(&hover,false);
            sampledAt=now;
            sampledCentre=centre;
            sampledRadius=radius;
        } else if (hover.valid && travel>=radius*0.5) {
            hover.clear();
            aimed[0]=0;
            say("Updating restore preview.");
        }
        return false;
    }
    void advanceSweep(bool add,double now) {
        const auto start=std::chrono::steady_clock::now();
        const uint64_t builds=recipeBuilds;
        for (int i=0;i<4;++i) {
            sweepHealthy=false;
            batchWrites=0;
            run(nullptr,true,add && i==0 ? SweepStep::Add : SweepStep::Drain,now);
            sweepRestored+=batchWrites;
            if (!sweepHealthy) {
                std::snprintf(lastRestore,sizeof lastRestore,"%s",note);
                cancelSweep();
                return;
            }
            if (sweep.order.empty() || recipeBuilds!=builds ||
                std::chrono::steady_clock::now()-start>=std::chrono::microseconds(650)) break;
        }
        std::snprintf(lastRestore,sizeof lastRestore,"Sweep restored %zu columns.",sweepRestored);
        if (!sweep.order.empty())
            std::snprintf(note,sizeof note,"Finishing sweep: %zu terrain blocks remaining.",sweep.order.size());
        else say("Sweep up to date.");
    }
    void leaveAim(bool down) {
        restorePointer.cancel(down);
        resetHover();
        dragging=false;
        credit=0;
        cancelSweep();
    }
    const BlockCells* originalBlock(uint32_t block,RecipeBlock build,int bx,int bz) {
        auto [it,missing]=originals.try_emplace(block);
        if (missing && !buildOriginal(build,targetSession,bx,bz,it->second.cells)) {
            originals.erase(it);
            return nullptr;
        }
        if (missing) ++recipeBuilds;
        it->second.lastUse=++blockUse;
        if (originals.size()>128) {
            const auto oldest=std::min_element(originals.begin(),originals.end(),
                [](const auto& a,const auto& b){return a.second.lastUse<b.second.lastUse;});
            originals.erase(oldest);
        }
        return &it->second.cells;
    }
    void run(RestorePreview* preview=nullptr,bool apply=true,SweepStep step=SweepStep::None,double now=0,double limit=-1) {
        appliedMass=0; eligible=writeFailed=false;
        aimed[0]=0;
        if(preview) preview->clear();
        if(!apply && (mode!=4 || !preview)) return;
        if (!canEdit() || mode==3) return;
        const auto& m=earth::materials[material];
        // Restore works with native material IDs and validates their tallies at commit.
        const auto ids=mode==4 ? MaterialIds{} : siteMaterials(false);
        if (!checkMaterials(ids)) return;
        const bool removing=mode==2;
        const bool leveling=mode==flattenMode || mode==gradeMode;
        const bool anyMaterial=allSelected();
        const int id=(mode==4 || anyMaterial)?0:ids[material];
        // Terrain IDs are assigned by the loaded site. Zero density marks an
        // unknown material, which also shields the layers beneath it.
        std::array<double,32> densities{};
        for (size_t i=0;i<ids.size();++i)
            if (ids[i]>=0 && (!removing || anyMaterial || ids[i]==id)) densities[ids[i]]=earth::materials[i].density;
        const int destination=ids[replacement];
        if (mode==replaceMode && !replaceAll && destination==id)
            return say("Choose two different materials available at this site.");
        auto get=reinterpret_cast<ReadColumn>(game::Fn(game::B().cell_at));
        auto set=reinterpret_cast<SetColumn>(game::Fn(game::B().put_cell));
        const auto& terrain=game::B().terrain;
        const uintptr_t ground=targetSession+game::B().ground;
        uint32_t w=0,d=0,bw=0;
        uintptr_t levels=0,tallies[2]{};
        double x0,z0,x1,z1;
        if (!get || !set || !game::MapRect(x0,z0,x1,z1) ||
            !game::ReadAt(ground+terrain.width,w)||!game::ReadAt(ground+terrain.depth,d)||
            !game::ReadAt(ground+terrain.blocks_per_row,bw)||!game::ReadAt(ground+terrain.levels,levels)||
            !w||!d||w>16384||d>16384||bw!=(w+31)/32 ||
            !game::ReadArray(game::B().tally,tallies,sizeof(double))||!tallies[0]||tallies[1]<=tallies[0]||
            (tallies[1]-tallies[0])/sizeof(double)<=size_t(id)) return say("Terrain layout or material ledger is unavailable.");
        const double dx=(x1-x0)/w,dz=(z1-z0)/d,area=dx*dz;
        if (!(std::abs(dx-0.25)<0.001 && std::abs(dz-0.25)<0.001 &&
              centre.x>=x0&&centre.x<x1&&centre.z>=z0&&centre.z<z1))
            return say("The target does not match the staging ground grid.");
        const double amount=limit>=0 ? limit : tonnes;
        if (!((!usesDensity() || (std::isfinite(amount)&&amount>0)) && radius>=1 && radius<=16))
            return say("Enter positive metric tonnes and a radius from 1 to 16 metres.");
        const double requested=earth::volume(amount,m.density);
        if (mode==gradeMode) {
            activeGrade=gradeArea<0 ? earth::grades::closest(centre.x,centre.z) : gradeArea;
            double target=0;
            if (!earth::grades::height(activeGrade,centre.x,centre.z,target))
                return say("No grade surface here for this stick color. Place sticks or choose another color.");
        }
        std::vector<Tile> brushTiles;
        auto& tiles=mode==4 ? restoreTiles : brushTiles;
        tiles.clear();
        uintptr_t baseCells[2]{};
        const bool hasBase=mode==4 && game::ReadArrayAt(ground+terrain.base_cells,baseCells,sizeof(Cell)) &&
            baseCells[0] && baseCells[1]>=baseCells[0] && baseCells[1]-baseCells[0]==uint64_t(w)*d*sizeof(Cell);
        const bool fromSave=lastSave();
        if (fromSave && saved.status()!=SaveState::Ready && saved.status()!=SaveState::NewSite)
            return say(saved.status()!=SaveState::Invalid ? "Waiting for saved terrain. Painting will resume when ready."
                : "Could not verify this save. Try saving again or choose Original site.");
        const Cell* snapshot=hasBase && (originalSite || fromSave)
            ? earth::originalTerrain.match(targetSession,baseCells[0],w,d,x0,z0) : nullptr;
        if (mode==4 && originalSite && !snapshot && earth::originalTerrain.bytes())
            return say("Original site grid changed. Reload the site to refresh it.");
        const bool useRecipe=mode==4 && originalSite && !snapshot;
        RecipeBlock build=nullptr;
        int origin[2]{};
        if (mode==4) {
            aimedIndex=uint32_t((centre.z-z0)/dz)*w+uint32_t((centre.x-x0)/dx);
            if (useRecipe) {
                build=reinterpret_cast<RecipeBlock>(game::Fn(game::B().recipe_block));
                if (!build || !game::ReadAt(ground+terrain.origin,origin) ||
                    origin[0]%32 || origin[1]%32 || x0!=origin[0]*dx || z0!=origin[1]*dz)
                    return say("Site recipe or block coordinates unavailable.");
            }
        }
        if (mode==4 && !useRecipe && !hasBase) return say("Original terrain is unavailable for this site.");
        double totalWeight=0;
        const double radiusSquared=double(radius)*radius;
        int left=std::max(0,int(std::floor((centre.x-radius-x0)/dx)));
        int top=std::max(0,int(std::floor((centre.z-radius-z0)/dz)));
        int right=std::min(int(w),int(std::ceil((centre.x+radius-x0)/dx)));
        int bottom=std::min(int(d),int(std::ceil((centre.z+radius-z0)/dz)));
        earth::RestoreSweep::Rows rows{};
        if (step!=SweepStep::None) {
            const earth::BrushGrid grid{w,d,x0,z0,dx,dz};
            if (!sweep.order.empty() && !(grid==sweep.grid)) return say("Site grid changed during restore.");
            if (step==SweepStep::Add) sweep.add(grid,centre.x,centre.z,radius,now);
            if (sweep.order.empty()) { sweepHealthy=true; return; }
            const uint32_t block=sweep.order.front();
            sweep.order.pop_front();
            auto entry=sweep.blocks.extract(block);
            rows=entry.mapped();
            left=int(block%bw)*32; top=int(block/bw)*32;
            right=std::min(left+32,int(w)); bottom=std::min(top+32,int(d));
        } else if (mode==4 && apply && sweep.order.empty()) {
            sweep.grid={w,d,x0,z0,dx,dz};
        } else if (preview && useRecipe) {
            // Building one native recipe block can itself be expensive. Warm only
            // one per frame and publish the count only after the circle is ready.
            for (int bz=top/32;bz<=(bottom-1)/32;++bz) for (int bx=left/32;bx<=(right-1)/32;++bx) {
                const int x=std::clamp(int((centre.x-x0)/dx),bx*32,std::min(bx*32+31,int(w)-1));
                const int z=std::clamp(int((centre.z-z0)/dz),bz*32,std::min(bz*32+31,int(d)-1));
                const double ox=x0+(x+0.5)*dx-centre.x,oz=z0+(z+0.5)*dz-centre.z;
                if (ox*ox+oz*oz>=radiusSquared || originals.contains(bz*bw+bx)) continue;
                if (!originalBlock(bz*bw+bx,build,origin[0]/32+bx,origin[1]/32+bz))
                    return say("Could not build original terrain from the site recipe.");
                warming=true;
                return say("Preparing restore preview.");
            }
        }
        uint32_t lastBlock=UINT32_MAX;
        bool blockPlain=false;
        const BlockCells* original=nullptr;
        for (int z=top;z<bottom;++z) {
            if (step!=SweepStep::None && !rows[z&31]) continue;
            for (int x=left;x<right;++x) {
                const double ox=x0+(x+0.5)*dx-centre.x,oz=z0+(z+0.5)*dz-centre.z;
                double weight=1;
                if (step!=SweepStep::None) {
                    if (!(rows[z&31] & (uint32_t(1)<<(x&31)))) continue;
                } else if (!usesDensity()) {
                    if (ox*ox + oz*oz >= radiusSquared) continue;
                } else {
                    weight=earth::weight(std::hypot(ox,oz),radius,mode==0);
                    if (!weight) continue;
                }
                const uint32_t block=(z/32)*bw+x/32;
                if (block!=lastBlock) {
                    if (!plainBlock(levels,block,blockPlain)) return say("Could not read the ground block.");
                    lastBlock=block;
                    original=nullptr;
                    if (fromSave && !saved.block(block,original))
                        return say("Cannot read this saved terrain block. No edits applied to it.");
                    if (fromSave && !original && !snapshot)
                        return say("No saved block or site-start snapshot here. Reload the site.");
                }
                bool plain=blockPlain;
                if (!plain && mode!=4) continue;
                Tile t{}; t.index=uint32_t(z)*w+x; t.local=((z&31)<<5)|(x&31);
                if (!readCell(get,ground,t.index,t.before)) return say("Could not read the ground surface.");
                if (mode==4) {
                    if (!plain && game::B().recipe_block.rva) {
                        bool upper;
                        if (!hasUpperLayer(ground,levels,block,t.local,upper)) return say("Could not resolve terrain layers.");
                        plain=!upper;
                    }
                    if (!plain && t.index!=aimedIndex) continue;
                    if (useRecipe) {
                        if (!original) original=originalBlock(block,build,origin[0]/32+x/32,origin[1]/32+z/32);
                        if (!original) return say("Could not build original terrain from the site recipe.");
                        t.after=(*original)[t.local];
                    } else if (fromSave && original) t.after=(*original)[t.local];
                    else if (snapshot) t.after=snapshot[t.index];
                    else if (!game::ReadAt(baseCells[0]+sizeof(Cell)*t.index,t.after)) return say("Original column unavailable.");
                    const bool differs=game::B().recipe_block.rva ? !sameProfile(t.before,t.after) : std::memcmp(&t.before,&t.after,sizeof(Cell))!=0;
                    if (t.index==aimedIndex)
                        std::snprintf(aimed,sizeof aimed,"Column %u (%d,%d) | ray %.3f m | current %.3f -> %s %.3f m | %s",
                            t.index,x,z,centre.y,surface(t.before),fromSave?"saved":useRecipe?"recipe":snapshot?"original":"base",surface(t.after),
                            !plain?"skipped: upper terrain layer":!differs?"skipped: profile matches":"eligible");
                    if (plain && differs) tiles.push_back(t);
                    continue;
                }
                if (mode==compactMode) {
                    const int layer=earth::top(t.before);
                    if (layer<0 || (!compactAll && (t.before.material[layer]&31)!=id)) continue;
                    // DirtyTerrainSample packing is the 16-bit column channel at +8.
                    // Leave elevation, moisture, layer depths and material flags intact.
                    constexpr uint16_t full=UINT16_MAX;
                    if (!std::memcmp(t.before.geometry+8,&full,sizeof full)) continue;
                    t.after=t.before;
                    std::memcpy(t.after.geometry+8,&full,sizeof full);
                    tiles.push_back(t);
                    continue;
                }
                if (mode==replaceMode) {
                    const int layer=earth::top(t.before);
                    if (layer<0) continue;
                    const int source=t.before.material[layer]&31;
                    if (source==destination || (!replaceAll && source!=id)) continue;
                    t.after=t.before;
                    t.after.material[layer]=static_cast<unsigned char>((t.before.material[layer]&0xe0) | destination);
                    tiles.push_back(t);
                    continue;
                }
                if (leveling) {
                    double target=flatHeight;
                    if (mode==gradeMode && !earth::grades::height(activeGrade,x0+(x+0.5)*dx,z0+(z+0.5)*dz,target)) continue;
                    t.weight=earth::shape::level(t.before,t.after,target,id,DBL_MAX,area,densities);
                    if (t.weight>0) { totalWeight+=t.weight; tiles.push_back(t); }
                    continue;
                }
                if (mode==spreadMode) {
                    if (earth::top(t.before)<-1 || !std::isfinite(surface(t.before))) continue;
                    t.weight=ox*ox+oz*oz;
                    tiles.push_back(t);
                    continue;
                }
                if (removing) {
                    t.layer=earth::top(t.before);
                    for (int j=t.layer;j>=0;--j) {
                        const double density=densities[t.before.material[j]&31];
                        if (!density) break;
                        t.weight+=earth::mass(t.before.depth[j]*area,density);
                    }
                    if (t.weight>0) {
                        totalWeight+=t.weight;
                        tiles.push_back(t);
                    }
                    continue;
                }
                t.layer=earth::slot(t.before,id,false);
                if(t.layer<0) continue;
                t.weight=weight;
                totalWeight+=t.weight;
                tiles.push_back(t);
            }
        }
        if(!usesDensity()) {
            commitColumns(get,set,ground,tallies,area,tiles,preview,apply,w,x0,z0,dx,dz);
            return;
        }
        if (mode==spreadMode) { spread(get,set,ground,tallies,area,tiles,w,dx,dz,amount,id,densities); return; }
        if (leveling) {
            eligible=!tiles.empty();
            double remaining=amount, rounding=0;
            for (auto& tile:tiles) {
                const double target=surface(tile.after);
                const double budget=std::min(remaining,tile.weight*std::min(1.0,amount/totalWeight)+rounding);
                const double used=earth::shape::level(tile.before,tile.after,target,id,budget,area,densities);
                remaining=std::max(0.0,remaining-used);
                rounding=std::max(0.0,budget-used);
            }
            tiles.erase(std::remove_if(tiles.begin(),tiles.end(),[](const Tile& t) {
                return !std::memcmp(&t.before,&t.after,sizeof(Cell));
            }),tiles.end());
            commitColumns(get,set,ground,tallies,area,tiles,preview,apply,w,x0,z0,dx,dz,nullptr,&densities);
            return;
        }
        eligible=!tiles.empty();
        if (tiles.empty()) return say(removing?"Removed 0 metric tons. No matching surface inside the brush.":"No editable surface for that material inside the brush.");
        if (removing) {
            // Share the frame's mass in proportion to the removable mass in each
            // column, cutting through its layers from the surface down.
            const double fraction=std::min(1.0,amount/totalWeight);
            double remaining=amount;
            double rounding=0;
            for (auto& tile:tiles) {
                tile.after=tile.before;
                double budget=totalWeight<=amount ? remaining : std::min(remaining,tile.weight*fraction+rounding);
                for (int j=tile.layer;j>=0 && budget>0;--j) {
                    const double density=densities[tile.before.material[j]&31];
                    if (!density) break;
                    const double tonsPerMetre=earth::mass(area,density);
                    const double depth=tile.before.depth[j];
                    const double layerMass=depth*tonsPerMetre;
                    float retained=0;
                    if (layerMass>budget) {
                        const double target=depth-budget/tonsPerMetre;
                        retained=static_cast<float>(target);
                        if (retained<target) retained=std::nextafter(retained,tile.before.depth[j]);
                    }
                    tile.after.depth[j]=retained;
                    if (retained==0) tile.after.material[j]=0;
                    const double removed=(depth-retained)*tonsPerMetre;
                    budget-=removed;
                    remaining-=removed;
                    if (retained>0) break;
                }
                rounding=budget;
            }
            tiles.erase(std::remove_if(tiles.begin(),tiles.end(),[](const Tile& t){
                return std::memcmp(t.before.depth,t.after.depth,sizeof(t.before.depth))==0;
            }),tiles.end());
            commitColumns(get,set,ground,tallies,area,tiles,preview,apply,w,x0,z0,dx,dz,&densities);
            return;
        }
        const double scale=requested/(totalWeight*area);
        double planned=0;
        for(auto& t:tiles) {
            const double delta=t.weight*scale;
            if (!std::isfinite(delta) || delta>256) return say("Reduce the density to keep each terrain step below 256 m.");
            t.after=t.before;
            auto& depth=t.after.depth[t.layer];
            if (depth==0) t.after.material[t.layer]=static_cast<unsigned char>(id);
            const double target=double(depth)+delta;
            depth=float(target);
            if (limit>=0 && depth>target) depth=std::nextafter(depth,t.before.depth[t.layer]);
            if (depth==0) t.after.material[t.layer]=0;
            planned+=(double(depth)-t.before.depth[t.layer])*area;
        }
        if(std::abs(std::abs(planned)-requested)>requested*0.001 || planned==0)
            return say("Quantity cannot be represented accurately on this footprint.");
        const uintptr_t ledger=tallies[0]+sizeof(double)*id;
        double before=0;
        if(!game::ReadAt(ledger,before)||!std::isfinite(before)) return say("Cannot read material tally.");
        double applied=0;
        size_t count=0;
        bool stopped=false;
        for(const auto& t:tiles) {
            if(t.after.depth[t.layer]==t.before.depth[t.layer]) continue;
            Cell current{};
            if(!readCell(get,ground,t.index,current)||std::memcmp(&current,&t.before,sizeof current)!=0 ||
               !putCell(set,ground,t)) {stopped=true;break;}
            if(!readCell(get,ground,t.index,current)) {stopped=true;break;}
            if(std::memcmp(current.material,t.after.material,sizeof current.material)!=0 ||
               std::memcmp(current.depth,t.after.depth,sizeof current.depth)!=0) {stopped=true;break;}
            applied+=(double(current.depth[t.layer])-t.before.depth[t.layer])*area;
            ++count;
        }
        // Some setters account for volume themselves. Only fill in an unchanged ledger.
        double after=0;
        if(!game::ReadAt(ledger,after)||!std::isfinite(after)) stopped=true;
        else if(after==before && applied!=0) {
            double target=before+applied;
            if(!game::WriteAt(ledger,target)) stopped=true;
        } else if(std::abs((after-before)-applied)>std::max(1e-6,std::abs(applied)*1e-5)) stopped=true;
        std::snprintf(note,sizeof note,"%s %.3f t %s added across %zu columns.",stopped?"Stopped; verified":"Applied",
            earth::mass(std::abs(applied),m.density),m.name,count);
        appliedMass=earth::mass(std::abs(applied),m.density);
        writeFailed=stopped;
    }
    void spread(ReadColumn get,SetColumn set,uintptr_t ground,const uintptr_t ledger[2],double area,
                std::vector<Tile>& tiles,uint32_t width,double dx,double dz,double amount,int id,
                const earth::shape::Densities& densities) {
        std::sort(tiles.begin(),tiles.end(),[](const Tile& a,const Tile& b) {
            return a.weight==b.weight ? a.index<b.index : a.weight>b.weight;
        });
        std::map<uint32_t,size_t> positions;
        for (size_t i=0;i<tiles.size();++i) positions.emplace(tiles[i].index,i);
        struct Pair { size_t from,to; double mass; };
        std::vector<Pair> pairs;
        std::vector<bool> used(tiles.size());
        double available=0;
        for (size_t i=0;i<tiles.size();++i) {
            if (used[i]) continue;
            const auto& source=tiles[i];
            const int layer=earth::top(source.before);
            if (layer<0 || (!spreadAll && (source.before.material[layer]&31)!=id)) continue;
            size_t target=tiles.size();
            double best=-DBL_MAX, movable=0;
            // Every destination lies farther from the cursor and inside the circle.
            for (int z=-1;z<=1;++z) for (int x=-1;x<=1;++x) {
                if ((!x && !z) || int(source.index%width)+x<0 || int(source.index%width)+x>=int(width)) continue;
                const auto entry=positions.find(uint32_t(int64_t(source.index)+z*int64_t(width)+x));
                if (entry==positions.end() || used[entry->second]) continue;
                const auto& dest=tiles[entry->second];
                if (dest.weight<=source.weight) continue;
                Cell a{},b{};
                const double mass=earth::shape::move(source.before,dest.before,a,b,id,spreadAll,DBL_MAX,area,densities);
                if (!(mass>0)) continue;
                const double score=(dest.weight-source.weight-(x*x*dx*dx+z*z*dz*dz))/std::hypot(x*dx,z*dz);
                if (score>best) { best=score; target=entry->second; movable=mass; }
            }
            if (target==tiles.size()) continue;
            used[i]=used[target]=true;
            pairs.push_back({i,target,movable});
            available+=movable;
        }
        eligible=!pairs.empty();
        if (!eligible) return say("No exposed material can move outward inside this circle.");
        std::vector<Tile> edits;
        double remaining=amount, rounding=0, moved=0;
        for (const auto& pair:pairs) {
            auto& from=tiles[pair.from]; auto& to=tiles[pair.to];
            const double budget=std::min(remaining,pair.mass*std::min(1.0,amount/available)+rounding);
            const double mass=earth::shape::move(from.before,to.before,from.after,to.after,id,spreadAll,budget,area,densities);
            rounding=std::max(0.0,budget-mass);
            if (!(mass>0)) continue;
            edits.push_back(to); edits.push_back(from);
            remaining=std::max(0.0,remaining-mass);
            moved+=mass;
        }
        if (edits.empty()) return say("Waiting for enough flow to move this material.");
        std::array<double,32> initial{},delta{};
        const size_t n=std::min<size_t>(32,(ledger[1]-ledger[0])/sizeof(double));
        for (size_t i=0;i<n;++i)
            if (!game::ReadAt(ledger[0]+8*i,initial[i]) || !std::isfinite(initial[i])) {
                writeFailed=true; return say("Spread stopped: material tally unavailable.");
            }
        for (const auto& tile:edits) {
            Cell current{};
            if (!readCell(get,ground,tile.index,current) || std::memcmp(&current,&tile.before,sizeof(Cell)))
                return say("Ground changed before spreading. Trying the next frame.");
            for (const Cell* cell:{&tile.before,&tile.after}) for (int j=0;j<4;++j)
                if (cell->depth[j]>0 && (cell->material[j]&31)>=n) {
                    writeFailed=true; return say("Spread stopped: missing material tally.");
                }
        }
        size_t touched=0;
        for (const auto& tile:edits) {
            ++touched;
            Cell current{};
            if (!putCell(set,ground,tile) || !readCell(get,ground,tile.index,current) ||
                std::memcmp(&current,&tile.after,sizeof(Cell))) { writeFailed=true; break; }
        }
        const bool editFailed=writeFailed;
        bool rolledBack=true, ledgerMatch=true;
        if (editFailed) {
            for (size_t i=touched;i>0;--i) {
                Tile undo=edits[i-1]; undo.after=undo.before;
                Cell current{};
                if (readCell(get,ground,undo.index,current) && !std::memcmp(&current,&undo.before,sizeof(Cell))) continue;
                if (!putCell(set,ground,undo) || !readCell(get,ground,undo.index,current) ||
                    std::memcmp(&current,&undo.before,sizeof(Cell))) rolledBack=false;
            }
        }
        for (size_t i=0;i<touched;++i) {
            Cell actual{};
            if (!readCell(get,ground,edits[i].index,actual)) { ledgerMatch=false; continue; }
            for (int j=0;j<4;++j) {
                delta[actual.material[j]&31]+=actual.depth[j]*area;
                delta[edits[i].before.material[j]&31]-=edits[i].before.depth[j]*area;
            }
        }
        for (size_t i=0;i<n;++i) {
            const uintptr_t at=ledger[0]+8*i;
            double actual=0;
            if (!game::ReadAt(at,actual) || !std::isfinite(actual)) { ledgerMatch=false; continue; }
            if (actual==initial[i]) { if (delta[i]!=0 && !game::WriteAt(at,initial[i]+delta[i])) ledgerMatch=false; }
            else if (std::abs(actual-initial[i]-delta[i])>std::max(1e-6,std::abs(delta[i])*1e-5)) ledgerMatch=false;
        }
        writeFailed=editFailed || !ledgerMatch;
        if (writeFailed) {
            say(!ledgerMatch ? "Spread stopped: material tally verification failed." :
                !rolledBack ? "Spread stopped: a write failed and could not be fully undone." :
                              "Spread stopped: a write failed. The move was undone.");
            return;
        }
        appliedMass=moved;
        std::snprintf(note,sizeof note,"Spread %.3f t outward across %zu columns.",moved,edits.size());
    }
    void commitColumns(ReadColumn get,SetColumn set,uintptr_t ground,const uintptr_t ledger[2],double area,const std::vector<Tile>& tiles,
                 RestorePreview* preview,bool apply,uint32_t width,double x0,double z0,double dx,double dz,
                 const std::array<double,32>* excavationDensities=nullptr,const earth::shape::Densities* shapingDensities=nullptr) {
        std::array<double,32> initial{},delta{};
        std::array<bool,32> used{};
        const size_t n=std::min<size_t>(32,(ledger[1]-ledger[0])/sizeof(double));
        for(const auto& tile:tiles) for(const Cell* cell:{&tile.before,&tile.after}) {
            if(!std::isfinite(surface(*cell))) return say("Invalid terrain elevation.");
            for(int j=0;j<4;++j) {
                const float depth=cell->depth[j];
                if (!std::isfinite(depth)||depth<0) return say("Unsupported terrain layer.");
                if(depth==0) continue;
                const unsigned id=cell->material[j]&31;
                if(id>=n) return say("Missing material tally.");
                used[id]=true;
            }
        }
        for(size_t i=0;i<n;++i) if(used[i] && (!game::ReadAt(ledger[0]+8*i,initial[i]) || !std::isfinite(initial[i])))
            return say("Material tally unavailable.");
        if(preview) preview->build(tiles,width,x0,z0,dx,dz);
        if(!apply) return;
        size_t count=0, changed=0;
        double rise=0, cut=0;
        const char* failure=nullptr;
        uint32_t failedColumn=0;
        for(const auto& tile:tiles) {
            Cell current{};
            failedColumn=tile.index;
            if (!readCell(get,ground,tile.index,current)) { failure="reading the column"; break; }
            // The simulation may update one column between planning and committing.
            // Leave that column alone and finish the rest of the footprint.
            if (std::memcmp(&current,&tile.before,sizeof(Cell))) {
                if (tile.index==aimedIndex) std::strncat(aimed,"; skipped: changed before write",sizeof aimed-std::strlen(aimed)-1);
                ++changed;
                continue;
            }
            if (!putCell(set,ground,tile)) { failure="writing the column"; break; }
            if (!readCell(get,ground,tile.index,current)) { failure="reading back the edit"; break; }
            if (std::memcmp(&current,&tile.after,sizeof(Cell))) { failure="verifying the edit"; break; }
            const double heightChange=surface(current)-surface(tile.before);
            if (shapingDensities) appliedMass+=earth::shape::work(tile.before,current,area,*shapingDensities);
            rise=std::max(rise,heightChange); cut=std::max(cut,-heightChange);
            for(int j=0;j<4;++j) {
                delta[tile.after.material[j]&31]+=tile.after.depth[j]*area;
                delta[tile.before.material[j]&31]-=tile.before.depth[j]*area;
            }
            if (tile.index==aimedIndex)
                std::snprintf(aimed,sizeof aimed,"Column %u | current %.3f -> target %.3f m | write verified %.3f m",
                    tile.index,surface(tile.before),surface(tile.after),surface(current));
            ++count;
        }
        bool ledgerMatch=true;
        for(size_t i=0;i<n;++i) if(delta[i]!=0) {
            const uintptr_t addr=ledger[0]+8*i;
            double value=0;
            if(!game::ReadAt(addr,value) || !std::isfinite(value)) ledgerMatch=false;
            else if(value==initial[i]) {if(!game::WriteAt(addr,value+delta[i])) ledgerMatch=false;}
            else if(std::abs(value-initial[i]-delta[i])>std::max(1e-6,std::abs(delta[i])*1e-5)) ledgerMatch=false;
        }
        writeFailed=failure || !ledgerMatch;
        if (shapingDensities) {
            std::snprintf(note,sizeof note,"%s: %.3f t cut or filled across %zu columns.%s",brushNames[mode],appliedMass,count,
                writeFailed ? " Stopped: terrain write or tally failed." : tiles.empty() ? " No cut or fill needed here." : "");
            return;
        }
        if (excavationDensities) {
            double removed=0;
            for (size_t i=0;i<n;++i) removed+=earth::mass(-delta[i],(*excavationDensities)[i]);
            appliedMass=removed;
            std::snprintf(note,sizeof note,"Removed %.3f metric tons across %zu columns.",removed,count);
            size_t usedChars=std::strlen(note);
            if (failure) std::snprintf(note+usedChars,sizeof(note)-usedChars," Stopped while %s.",failure);
            else if (!ledgerMatch) std::strcat(note," Material tally verification failed.");
            else if (changed) std::snprintf(note+usedChars,sizeof(note)-usedChars," Skipped %zu changed columns.",changed);
            return;
        }
        const char* verb=mode==compactMode?"Compacted":mode==replaceMode?"Replaced":"Restored";
        if (failure) std::snprintf(note,sizeof note,"%s %zu/%zu columns. Stopped at column %u while %s.",verb,count,tiles.size(),failedColumn,failure);
        else if (!ledgerMatch) std::snprintf(note,sizeof note,"%s %zu/%zu columns. Material tally verification failed.",verb,count,tiles.size());
        else if (changed) std::snprintf(note,sizeof note,"%s %zu/%zu columns. %zu changed during the stroke.",verb,count,tiles.size(),changed);
        else if (mode==compactMode) {
            compacted+=count;
            if (compacted) std::snprintf(note,sizeof note,"Compacted %zu columns to 100%% this hold.",compacted);
            else say("No matching ground needs compaction here.");
        }
        else if (mode==replaceMode && tiles.empty()) say("No matching exposed material inside the brush.");
        else if (mode==replaceMode) std::snprintf(note,sizeof note,"Replaced %s with %s across %zu columns.",replaceAll?"all exposed materials":earth::materials[material].name,earth::materials[replacement].name,count);
        else if (tiles.empty()) say(lastSave() ? "No editable ground differs from the last save here."
                                               : "No eligible columns differ from the original terrain here.");
        else if (std::max(rise,cut)<0.001) std::snprintf(note,sizeof note,"Restored %zu columns. Surface height changed by less than 1 mm.",count);
        else std::snprintf(note,sizeof note,"Restored %zu columns. Largest rise %.3f m, cut %.3f m.",count,rise,cut);
        if (mode==4) {
            batchWrites=count;
            sweepHealthy=!failure && ledgerMatch;
        }
    }
    double randomUnit() {
        randomState ^= randomState<<13; randomState ^= randomState>>17; randomState ^= randomState<<5;
        return double(randomState)/4294967296.0;
    }
    void shower(double dt) {
        if (!canEdit()) {dragging=false;return;}
        const auto& mat=earth::materials[material];
        const double totalRate=flowRate();
        const bool unlimited=maxTonnes==-1;
        if (!(std::isfinite(maxTonnes) && (unlimited || maxTonnes>0) && std::isfinite(totalRate) && totalRate>0 &&
              std::isfinite(dt) && dt>=0 && radius>=1 && radius<=16 && height>=1 && height<=40)) {
            say("Use -1 for no hold limit or a positive mass, a positive rain rate, and a valid radius and height.");dragging=false;return;
        }
        const auto ids = siteMaterials(true);
        if (!checkMaterials(ids)) return;
        const int id = ids[material];
        auto emit=reinterpret_cast<Discharge>(game::Fn(game::B().discharge));
        uintptr_t ledger[2]{};
        if (id<0 || id>=16 || !emit || !game::ReadArray(game::B().emitted_ledger,ledger,sizeof(double)) || !ledger[0] || ledger[1]<ledger[0] ||
            (ledger[1]-ledger[0])/sizeof(double)<=size_t(id)) {
            say("This site cannot emit the selected loose material.");dragging=false;return;
        }
        const bool blended=mix && secondary!=material;
        if (blended && (share<1 || share>99)) {
            say("Choose a second material share from 1 to 99 percent.");
            dragging=false;
            return;
        }
        const auto& second=earth::materials[secondary];
        const int secondId=blended?ids[secondary]:id;
        if(secondId<0 || secondId>=16 || (ledger[1]-ledger[0])/sizeof(double)<=size_t(secondId)) {
            say("The second material is unavailable at this site.");dragging=false;return;
        }
        if (!rain.emitted && !rain.fraction) strokeMass=credit=0;
        const double perGrain=earth::mass(earth::grainVolume,mat.density);
        if (!unlimited && maxTonnes<std::min(perGrain,blended?earth::mass(earth::grainVolume,second.density):perGrain)) {say("The mass limit is smaller than one game grain.");dragging=false;return;}
        double x0,z0,x1,z1;
        if (!game::MapRect(x0,z0,x1,z1) || !(centre.x>=x0 && centre.x<x1 && centre.z>=z0 && centre.z<z1)) {
            say("Point inside the site."); dragging=false;return;
        }
        const int count=blended?earth::maxRainGrainsPerFrame:rain.due(dt,totalRate,maxTonnes,mat.density);
        if(blended) {
            rain.fraction=1; // stroke has started, including time before its first grain
            credit=std::min(credit+std::clamp(dt,0.0,0.1)*totalRate,earth::maxRainGrainsPerFrame*std::max(perGrain,earth::mass(earth::grainVolume,second.density)));
        }
        bool massLimit=false;
        bool full=false;
        int attempted=0;
        for (;attempted<count;++attempted) {
            const bool useSecond=blended && ((rain.emitted*share+50)%100+share>=100);
            const double cost=useSecond?earth::mass(earth::grainVolume,second.density):perGrain;
            if (!unlimited && strokeMass+cost>maxTonnes+1e-12) {massLimit=true;break;}
            if(blended && credit<cost) break;
            const double angle=randomUnit()*6.283185307179586;
            const double distance=radius*std::sqrt(randomUnit());
            const double x=centre.x+distance*std::cos(angle), z=centre.z+distance*std::sin(angle);
            if (x<x0 || x>=x1 || z<z0 || z>=z1) continue;
            float surface;
            if (!game::GroundHeight(x,z,surface)) continue;
            earth::Outlet outlet{};
            outlet.position[0]=float(x); outlet.position[1]=surface+height; outlet.position[2]=float(z);
            outlet.surfaceHint=surface; outlet.velocity[1]=-1;
            if (!emitGrain(emit,targetSession,outlet,useSecond?secondId:id)) {full=true;dragging=false;break;}
            ++rain.emitted; strokeMass+=cost; if(blended) credit-=cost;
        }
        const bool limit=massLimit || (!unlimited && !blended && (rain.emitted+1)*perGrain>maxTonnes+1e-12);
        if(limit) dragging=false;
        const bool workLimit=attempted==earth::maxRainGrainsPerFrame;
        std::snprintf(note,sizeof note,"%s%.3f t of %s emitted (%llu grains).",full?"Game emission refused; release to retry. ":limit?"Stroke limit reached. ":workLimit?"DirtyTools frame budget reached. ":"",
                      strokeMass,blended?"mix":mat.name,(unsigned long long)rain.emitted);
    }
#ifndef DIRTYTOOLS_TEST
    static bool primaryDown() {
        return ImGui::GetIO().MouseDown[0] ||
            (GetAsyncKeyState(GetSystemMetrics(SM_SWAPBUTTON) ? VK_RBUTTON : VK_LBUTTON)&0x8000);
    }
    void beginPaint(int brush) {
        menu::DeselectTools();
        mode=brush;
        targetSession=game::Session(); siteKey=currentSite();
        started=mp::role();
        soloRestore=started==mp::Role::Solo;
        if (requesting()) {
            if (!mp::allowed(mp::Kind::Restore) || (brush!=4 && brush!=compactMode)) return;
            compactAll=true;
            radius=std::clamp(radius,1.f,8.f);
        } else if (!canEdit()) return;
        canvas=true;
        stopStroke(primaryDown());
        say("Brush selected. Click or drag on the ground outside the menu.");
    }
#endif
    void Draw() override {
#ifndef DIRTYTOOLS_TEST
        if (!game::FullRuntimeSupported()) {
            ImGui::TextWrapped("Earthworks is unavailable for %s. This version needs terrain column, material and loose-grain support for the running game.", game::BuildName());
            return;
        }
        if (mp::role()==mp::Role::Guest) {
            if (!mp::allowed(mp::Kind::Restore)) { ui::Hint("Ask the host for terrain requests in Game > Multiplayer."); return; }
            ui::Hint("Single stamps, all materials. The host reviews each click. Other brushes are host only.");
            ui::Slider("Radius", &radius,1.f,8.f,"%.1f m");
            if (ui::Button("Request Compact")) beginPaint(compactMode);
            if (ui::Button("Request Restore")) beginPaint(4);
            return;
        }
        if (!mp::authority(mp::role())) { ui::Hint("Waiting for a supported site."); return; }
        ui::Sub("Brush");
        {
            earth::buttons::Flow row;
            for (int brush=0;brush<int(std::size(brushNames));++brush)
                if (row.Button(brushNames[brush],canvas && mode==brush,ui::kPaperTop,
                               static_cast<earth::buttons::Icon>(brush+1))) beginPaint(brush);
        }
        bool changed=false;
        if (mode!=4) {
            bool* all=mode==2 ? &excavateAll : mode==replaceMode ? &replaceAll : mode==spreadMode ? &spreadAll :
                      mode==compactMode ? &compactAll : nullptr;
            changed|=earth::buttons::Materials(mode==replaceMode ? "From material" : "Material",material,all);
            if (ui::Button("Pick ground",{},pickingMaterial)) {
                beginPaint(mode);
                pickingMaterial=canvas;
                if (pickingMaterial) say("Click exposed ground to choose its material. This click will not paint.");
            }
            if (ImGui::IsItemHovered())
                ImGui::SetTooltip("Click a material on the ground to select it. In Replace, this chooses From material.");
        }
        if (mode==replaceMode) {
            changed|=earth::buttons::Materials("To material",replacement,nullptr,replaceAll ? -1 : material);
            ui::Hint("Replace the full exposed layer. Ground height and buried layers stay the same.");
        }
        if (mode==gradeMode) {
            ui::Sub("Grade sticks");
            earth::buttons::Flow row;
            if (row.Button("Closest",gradeArea<0,earth::buttons::allColor)) { gradeArea=-1; changed=true; }
            const unsigned available=earth::grades::available();
            for (int area=0;area<8;++area) if (available & (1u<<area))
                if (row.Button(earth::grades::names[area],gradeArea==area,earth::buttons::gradeColors[area])) {
                    gradeArea=area; changed=true;
                }
            if (!available) ui::Hint("Place grade sticks to use this brush.");
            else if (gradeArea>=0 && !(available & (1u<<gradeArea))) ui::Hint("This color has no sticks. Choose another color or Closest.");
            ui::Hint("Closest follows the color of the nearest stick to the cursor. Road and pad grades follow the game's surface.");
        }
        if (usesDensity()) {
            changed|=rateControl.Draw("Density (t/s per pi m2)",&rate);
            ui::Hint("%.1f t/s at 1 m radius. Current total: %.1f t/s.",rate,flowRate());
        }
        ui::Slider("Radius",&radius,1,16,"%.1f m");
        if (mode==3) {
            changed|=ImGui::Checkbox("Mix two materials",&mix);
            if (mix) {
                changed|=earth::buttons::Materials("Second material",secondary,nullptr,material);
                changed|=ImGui::SliderInt("Second material by volume",&share,1,99,"%d%%",ImGuiSliderFlags_AlwaysClamp);
            }
            ui::Slider("Release height",&height,1,40,"%.1f m");
        }
        if (mode!=4 && game::Session() && game::OnMainThread()) {
            if (const char* missing=missingMaterial(siteMaterials(mode==3)))
                ui::Warn("%s cannot use %s on this site.",brushNames[mode],missing);
        }
        if (mode==2) ui::Hint("Hold to remove material from the surface down at the chosen rate.");
        if (mode==compactMode) earth::buttons::CompactHint();
        if (mode==spreadMode) ui::Hint("Push exposed material away from the cursor within the circle. Keeps the material amount.");
        if (mode==flattenMode) ui::Hint("Cut high spots and fill low spots with the selected material. Each hold keeps its starting ground height.");
        if (mode==gradeMode) ui::Hint("Cut high spots and fill low spots with the selected material to match the chosen grade sticks.");
        if (usesDensity() && mode<spreadMode && !(mode==2 && excavateAll) && std::isfinite(rate) && rate>0) {
            double density=earth::materials[material].density;
            if (mode==3 && mix) density=std::lerp(density,earth::materials[secondary].density,share/100.0);
            ui::Dim("%.3f cubic metres/s at %.0f kg/m3",earth::volume(flowRate(),density),density);
        }
        if (mode==4) {
            const bool solo=mp::role()==mp::Role::Solo;
            const char* sources[]={solo?"Last save":"Loaded base","Original site"};
            const int source=ui::Pick("Restore from",sources,2,originalSite?1:0);
            if (source>=0 && (source==1)!=originalSite) { originalSite=source==1; changed=true; }
            ui::Hint(originalSite ? (earth::originalTerrain.bytes() ? "Uses the original site captured before loading saved digs."
                                      : "Rebuilds original ground. Uncached areas may pause the game.")
                                  : solo ? "Restores ground from the latest save or autosave. Before the first save, uses site start."
                                                : "Uses the host's terrain base. This may include recent changes.");
        }
        if (usesDensity()) {
            changed|=earth::buttons::Number("Optional tons per hold (-1 = infinite)",&maxTonnes);
            ui::Hint("Release the button to reset the hold limit.");
        }
        if (changed) { pickingMaterial=false; stopStroke(primaryDown()); }
        if (!canvas) ui::Hint("%s",note);
#endif
    }
};
REGISTER_FEATURE(Earthworks);
}

#ifndef DIRTYTOOLS_TEST
const char* mp::applyTerrain(const Request& r,game::Vec3 ground) {
    if (role()!=Role::Host || !game::OnMainThread() || g_feature_Earthworks.canvas)
        return "Deselect the host's brush before applying requests.";
    Earthworks stamp;
    stamp.centre=ground;
    stamp.targetSession=game::Session();
    stamp.siteKey=editSite();
    stamp.mode=r.kind==Kind::Restore ? 4 : compactMode;
    stamp.radius=r.size;
    stamp.run();
    static char result[sizeof stamp.note];
    std::snprintf(result,sizeof result,"%s",stamp.note);
    return result;
}
bool earth::BrushCanvasActive() { return g_feature_Earthworks.canvas; }
bool earth::BackFromCanvas() {
    if (!BrushCanvasActive()) return false;
    g_feature_Earthworks.Reset();
    return true;
}
void earth::DrawToolControls() {
    auto& tool=g_feature_Earthworks;
    if (!tool.canvas) return;
    ui::Sub("Selected terrain tool (Esc to deselect)");
    if (tool.pickingMaterial) {
        ImGui::TextUnformatted("Pick ground: click exposed terrain to select its material.");
        ImGui::TextUnformatted(tool.note);
        if (ImGui::Button("Deselect tool (Esc)")) tool.Reset();
        return;
    }
    if (tool.mode==4) ImGui::Text("Restore  |  %s  |  %.1f m",
        tool.requesting() ? "Loaded base" : tool.sourceLabel(),tool.radius);
    else if (tool.mode==replaceMode) ImGui::Text("Replace %s with %s  |  %.1f m",tool.replaceAll?"All":materials[tool.material].name,materials[tool.replacement].name,tool.radius);
    else ImGui::Text("%s  |  %s  |  %.1f m",brushNames[tool.mode],
        tool.allSelected() ? "All materials" : materials[tool.material].name,tool.radius);
    if (tool.mode==gradeMode && tool.activeGrade>=0 && tool.activeGrade<8) ImGui::Text("Grade sticks: %s",grades::names[tool.activeGrade]);
    ImGui::TextUnformatted(tool.requesting() ? "Click once to request. Wheel adjusts radius." : "Hold LMB to use the brush. Wheel adjusts radius.");
    if (tool.usesDensity()) { ui::Font font(ui::mono,ui::kMono); ImGui::Text("%.3f t this hold",tool.strokeMass); }
    if (tool.mode==4) {
        if (tool.aimed[0]) ImGui::TextUnformatted(tool.aimed);
    }
    ImGui::TextUnformatted(tool.note);
    if (ImGui::Button("Deselect tool (Esc)")) tool.Reset();
}
bool earth::DrawBrushCanvas() {
    auto& tool=g_feature_Earthworks;
    if (!tool.canvas) return false;
    auto& io=ImGui::GetIO();
    const bool focused=input::GameFocused();
    const auto mouse=menu::ToolMouse();
    const bool down=Earthworks::primaryDown();
    if (!focused || !menu::ToolPointer() || !game::OnMainThread()) {
        tool.leaveAim(down); return true;
    }
    game::Vec3 eye{},hit{};
    float yaw,pitch,fov;
    double x0,z0,x1,z1;
    if (!game::Camera(eye,yaw,pitch,&fov) || !game::MapRect(x0,z0,x1,z1)) {
        tool.leaveAim(down); tool.say("Waiting for site camera and map."); return true;
    }
    const View view=View::camera(eye,yaw,pitch,fov,io.DisplaySize.x,io.DisplaySize.y);
    if (!tp::GroundRay(eye,view.ray(mouse.x,mouse.y),hit) || !(hit.x>=x0 && hit.x<x1 && hit.z>=z0 && hit.z<z1)) {
        tool.leaveAim(down); tool.say("Aim at ground inside the site.");return true;
    }
    const bool clicked=ImGui::IsMouseClicked(ImGuiMouseButton_Left);
    if (tool.pickingMaterial) {
        auto draw=ImGui::GetForegroundDrawList();
        draw->AddCircle(mouse,7*ui::S(),ui::kInk,16,2*ui::S());
        draw->AddLine({mouse.x-10*ui::S(),mouse.y},{mouse.x+10*ui::S(),mouse.y},ui::kInk,ui::S());
        draw->AddLine({mouse.x,mouse.y-10*ui::S()},{mouse.x,mouse.y+10*ui::S()},ui::kInk,ui::S());
        if (clicked && tool.pickMaterial(hit)) {
            tool.pickingMaterial=false;
            tool.stopStroke(Earthworks::primaryDown());
        }
        return true;
    }
    tool.radius=std::clamp(tool.radius+io.MouseWheel*0.5f,1.0f,16.0f);
    tool.centre=hit;
    if (tool.requesting()) {
        tool.radius=std::min(tool.radius,8.f);
        if (clicked) tool.say(mp::send({tool.mode==4 ? mp::Kind::Restore : mp::Kind::Compact,0,hit.x,hit.z,tool.radius,0}));
    } else if (tool.mode==4) {
        tool.updateRestoreCanvas(down,clicked,ImGui::IsKeyPressed(ImGuiKey_Enter,false),ImGui::GetTime());
    } else if (clicked) tool.beginHold();
    if(!down && tool.mode!=4) { tool.dragging=false; tool.credit=0; }
    auto draw=ImGui::GetBackgroundDrawList();
    if(!tool.requesting() && tool.mode==4) {
        const auto& preview=tool.hover;
        const auto quad=[&](const GhostColumn& c,double y,ImU32 tint) {
            ImVec2 q[4];
            if(!view.project({c.x,y,c.z},q[0].x,q[0].y) ||
               !view.project({c.x+c.dx,y,c.z},q[1].x,q[1].y) ||
               !view.project({c.x+c.dx,y,c.z+c.dz},q[2].x,q[2].y) ||
               !view.project({c.x,y,c.z+c.dz},q[3].x,q[3].y)) return;
            const auto uv=ImGui::GetFontTexUvWhitePixel();
            draw->PrimReserve(6,4);
            draw->PrimQuadUV(q[0],q[1],q[2],q[3],uv,uv,uv,uv,tint);
        };
        for(const auto& c:preview.columns) if(std::abs(c.target-c.current)>0.001)
            quad(c,c.current,IM_COL32(255,255,255,37));
        for(const auto& c:preview.columns) {
            const double delta=c.target-c.current;
            const ImU32 tint=delta>0.001?IM_COL32(80,228,174,128):delta< -0.001?IM_COL32(255,158,73,132):IM_COL32(118,173,255,130);
            quad(c,c.target,tint);
        }
        if(preview.valid && !tool.dragging) std::snprintf(tool.note,sizeof tool.note,"%zu columns would change. Green: raise | Amber: lower | Blue: layers",preview.changed);
    }
    const ImU32 colour=tool.mode==2?IM_COL32(255,140,70,255):IM_COL32(104,223,236,255);
    ImVec2 prev{},mid{};
    const bool hasMid=view.project(hit,mid.x,mid.y);
    bool visible=false;
    for(int i=0;i<=32;++i) {
        const double a=i*6.283185307179586/32, x=hit.x+tool.radius*std::cos(a), z=hit.z+tool.radius*std::sin(a);
        float y; ImVec2 point{};
        const bool next=x>=x0 && x<x1 && z>=z0 && z<z1 && game::GroundHeight(x,z,y) && view.project({x,y+0.05,z},point.x,point.y);
        if(tool.mode==3 && next && hasMid) {
            if(visible) draw->AddTriangleFilled(mid,prev,point,IM_COL32(31,195,245,55));
            ImVec2 source{};
            if(i%8==0 && i<32 && view.project({x,y+tool.height,z},source.x,source.y)) {
                draw->AddLine(source,point,IM_COL32(245,205,75,180),1.8f);
                draw->AddCircleFilled(source,3,IM_COL32(255,215,90,255));
            }
        }
        if(visible && next) draw->AddLine(prev,point,colour,2.0f);
        visible=next;prev=point;
    }
    if(tool.mode==3 && hasMid) {
        draw->AddCircle(mid,7,IM_COL32(255,255,255,245),16,2);
        draw->AddText({mid.x+12,mid.y+8},IM_COL32(255,255,255,255),"Landing zone");
    }
    if (!tool.requesting() && tool.mode!=4) tool.flow(io.DeltaTime,ImGui::GetTime());
    return true;
}
#endif
