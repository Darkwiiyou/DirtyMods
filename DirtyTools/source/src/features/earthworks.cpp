// DirtyTools native earthworks. Uses the same staging terrain accessors as the
// upstream Sky page. All terrain reads and commits run on the simulation thread.
#include "earthworks_math.h"
#include "earthworks_rain.h"
#include "restore_sweep.h"
#include "teleport.h"
#include "../menu.h"
#include "../input.h"
#include "../feature.h"
#include "../game.h"
#include "../ui.h"
#include "../log.h"
#include "imgui.h"
#include <windows.h>
#include <array>
#include <chrono>
#include <map>
#include <cstdio>
#include <cstring>

namespace {
using earth::Cell;
constexpr int replaceMode = 5;
constexpr const char* brushNames[] = {"Pile","Spread","Excavate","Rain","Restore","Replace"};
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
    if (!game::ReadAt(levels + size_t(block)*24, list) || list[0]>list[1]) return false;
    plain=list[0]==list[1];
    return true;
}
// Additional spans are block-sized slabs. A slab can contain a roof in one
// column and empty cells in the rest. Match the height sampler's occupied
// layer test at the aimed local index before editing the primary surface.
bool hasUpperLayer(uintptr_t ground,uintptr_t levels,uint32_t block,int local,bool& occupied) {
    uintptr_t ids[2]{}, pool[2]{};
    if (!game::ReadAt(levels+size_t(block)*24,ids) || !ids[0] || ids[1]<ids[0] ||
        (ids[1]-ids[0])%4 || !game::ReadAt(ground+0x230,pool) || !pool[0] || pool[1]<pool[0]) return false;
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
    if (!ledgerOffset || !game::Read(ledgerOffset, ledger) || !ledger[0] || ledger[1] < ledger[0] ||
        (ledger[1] - ledger[0]) % sizeof(double)) return ids;
    uintptr_t span[2]{};
    constexpr size_t stride=0x170;
    if (!game::Read(game::B().materials,span) || !span[0] || span[1]<span[0] ||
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

int availableSelection(const MaterialIds& ids, int selected, int exclude = -1) {
    if (selected >= 0 && size_t(selected) < ids.size() && ids[selected] >= 0 && selected != exclude)
        return selected;
    for (size_t i = 0; i < ids.size(); ++i)
        if (ids[i] >= 0 && int(i) != exclude) return int(i);
    return -1;
}

struct Earthworks final : Feature {
    int material=1, mode=0;
    bool excavateAll=false;
    int replacement=0;
    float radius=5.0f;
    double tonnes=10.0;
    bool mix=false;
    int secondary=0, share=50; // secondary percentage by loose volume
    double strokeMass=0, credit=0;
    float height=8.0f, rate=1.0f;
    bool canvas=false, dragging=false;
    earth::RainStroke rain{};
    uint32_t randomState=0x6d2b79f5u;
    game::Vec3 lastStamp{};
    bool pending=false;
    uintptr_t targetSession=0;
    long long siteKey=0;
    game::Vec3 centre{};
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
    bool sweepHealthy=false, draggingLarge=false, warming=false;
    size_t sweepRestored=0,batchWrites=0;
    uint64_t recipeBuilds=0;
    double motionAt=-1;
    game::Vec3 motionAnchor{};
    void cancelSweep() { sweep.clear(); draggingLarge=false; }
    char aimed[192]{};
    uint32_t aimedIndex=0;
    char lastRestore[480]{};
    char note[256]="Aim at terrain, then pick the brush centre.";
    const char* Name() override {return "Material and terrain";}
    const char* Page() override {return "Earthworks";}
    const char* Tab() override {return "World";}
    int Order() override {return 0;}
    void resetHover() { hover.clear(); sampledAt=-1; motionAt=-1; warming=false; aimed[0]=0; }
    void Reset() override {pending=false; targetSession=0; canvas=false; dragging=false; rain={}; restorePointer={}; originals.clear(); cancelSweep(); resetHover(); lastRestore[0]=0;}
    void Tick() override {
        if (targetSession && (game::Session()!=targetSession || tp::SiteKey()!=siteKey)) Reset();
#ifndef DIRTYTOOLS_TEST
        if (canvas && !menu::Visible()) Reset();
#endif
        if (!pending) return;
        pending=false;
        if (mode==4) applyRestore(); else run();
    }
    void say(const char* msg) {std::snprintf(note,sizeof note,"%s",msg);}
    bool canEdit() {
        if (!targetSession || targetSession!=game::Session() || !siteKey || siteKey!=tp::SiteKey() || !game::OnMainThread() ||
            !game::FullRuntimeSupported()) {
            say("Load the supported staging site on its simulation thread."); return false;
        }
        unsigned char net=1,guest=1;
        int player=-1;
        if (!game::Read(game::B().networked,net)||!game::Read(game::B().guest,guest)||
            !game::Read(game::B().local_player,player)||guest||player!=0)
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
        if (stamp && (!continuing || radius<8)) {
            sweep.endSegment();
            draggingLarge=false;
            applyRestore(); // a physical click or Enter always completes immediately
            if (sweepHealthy && down && radius>=8) {
                sweep.lastX=centre.x; sweep.lastZ=centre.z;
                sweep.lastRadius=radius; sweep.lastFull=now;
            }
            return true;
        }
        const bool add=stamp && continuing;
        if (!down && draggingLarge) {
            // Recheck the final painted footprint for edits made while dragging.
            const auto x=sweep.lastX,z=sweep.lastZ,r=sweep.lastRadius;
            sweep.endSegment();
            if (r>0) sweep.add(sweep.grid,x,z,r,now);
            sweep.endSegment();
            draggingLarge=false;
        }
        if (add || !sweep.order.empty()) {
            if (add && !draggingLarge && sweep.order.empty()) sweepRestored=0;
            draggingLarge|=add;
            resetHover();
            advanceSweep(add,now);
            return true;
        }
        const double travel=std::hypot(centre.x-sampledCentre.x,centre.z-sampledCentre.z);
        const double interval=travel>=0.125 ? 0.05 : 0.25;
        if (motionAt<0 || std::hypot(centre.x-motionAnchor.x,centre.z-motionAnchor.z)>=0.25) {
            motionAt=now;
            motionAnchor=centre;
        }
        if (radius>=8 && now-motionAt<0.075 && (warming || !hover.valid || travel>=0.25 || radius!=sampledRadius)) {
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
    void leaveAim(bool down,bool keepWork,double now) {
        restorePointer.cancel(down);
        resetHover();
        dragging=false;
        if (!keepWork) { cancelSweep(); return; }
        draggingLarge=false;
        sweep.endSegment();
        if (!sweep.order.empty()) advanceSweep(false,now);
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
    void run(RestorePreview* preview=nullptr,bool apply=true,SweepStep step=SweepStep::None,double now=0) {
        aimed[0]=0;
        if(preview) preview->clear();
        if(!apply && (mode!=4 || !preview)) return;
        if (!canEdit() || mode==3) return;
        const auto& m=earth::materials[material];
        MaterialIds ids{};
        if (mode!=4) ids=siteMaterials(false);
        const bool removing=mode==2;
        const bool anyMaterial=removing && excavateAll;
        const int id=(mode==4 || anyMaterial)?0:ids[material];
        // Terrain IDs are assigned by the loaded site. Zero density marks an
        // unknown material, which also shields the layers beneath it.
        std::array<double,32> densities{};
        if (removing) for (size_t i=0;i<ids.size();++i)
            if (ids[i]>=0 && (anyMaterial || ids[i]==id)) densities[ids[i]]=earth::materials[i].density;
        if (id<0) return say("This site does not expose the selected material.");
        const int destination=ids[replacement];
        if (mode==replaceMode && (destination<0 || destination==id))
            return say("Choose two different materials available at this site.");
        auto get=reinterpret_cast<ReadColumn>(game::Fn(game::B().cell_at));
        auto set=reinterpret_cast<SetColumn>(game::Fn(game::B().put_cell));
        const uintptr_t ground=targetSession+game::B().ground;
        uint32_t w=0,d=0,bw=0;
        uintptr_t levels=0,tallies[2]{};
        double x0,z0,x1,z1;
        if (!get || !set || !game::MapRect(x0,z0,x1,z1) ||
            !game::ReadAt(ground+0x9C,w)||!game::ReadAt(ground+0xA0,d)||
            !game::ReadAt(ground+0xA4,bw)||!game::ReadAt(ground+0x1F8,levels)||
            !w||!d||w>16384||d>16384||bw!=(w+31)/32 ||
            !game::Read(game::B().tally,tallies)||!tallies[0]||tallies[1]<=tallies[0]||
            (tallies[1]-tallies[0])/sizeof(double)<=size_t(id)) return say("Terrain layout or material ledger is unavailable.");
        const double dx=(x1-x0)/w,dz=(z1-z0)/d,area=dx*dz;
        if (!(std::abs(dx-0.25)<0.001 && std::abs(dz-0.25)<0.001 &&
              centre.x>=x0&&centre.x<x1&&centre.z>=z0&&centre.z<z1))
            return say("The target does not match the staging ground grid.");
        if (!((mode==4 || mode==replaceMode || (std::isfinite(tonnes)&&tonnes>0)) && radius>=1 && radius<=16))
            return say("Enter positive metric tonnes and a radius from 1 to 16 metres.");
        const double requested=earth::volume(tonnes,m.density);
        std::vector<Tile> brushTiles;
        auto& tiles=mode==4 ? restoreTiles : brushTiles;
        tiles.clear();
        uintptr_t baseCells[2]{};
        const bool useRecipe=mode==4 && game::B().recipe_block.rva;
        RecipeBlock build=nullptr;
        int origin[2]{};
        if (mode==4) {
            aimedIndex=uint32_t((centre.z-z0)/dz)*w+uint32_t((centre.x-x0)/dx);
            if (useRecipe) {
                build=reinterpret_cast<RecipeBlock>(game::Fn(game::B().recipe_block));
                if (!build || !game::ReadAt(ground+0xbc,origin) ||
                    origin[0]%32 || origin[1]%32 || x0!=origin[0]*dx || z0!=origin[1]*dz)
                    return say("Site recipe or block coordinates unavailable.");
            }
        }
        if (mode==4 && !useRecipe && (!game::ReadAt(ground+0xe8,baseCells) || !baseCells[0] || baseCells[1]<baseCells[0] ||
            baseCells[1]-baseCells[0]!=uint64_t(w)*d*sizeof(Cell))) return say("Original terrain is unavailable for this site.");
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
        } else if (preview && useRecipe && radius>=8) {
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
                } else if (mode==4 || mode==replaceMode) {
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
                }
                bool plain=blockPlain;
                if (!plain && mode!=4) continue;
                Tile t{}; t.index=uint32_t(z)*w+x; t.local=((z&31)<<5)|(x&31);
                if (!readCell(get,ground,t.index,t.before)) return say("Could not read the ground surface.");
                if (mode==4) {
                    if (!plain && useRecipe) {
                        bool upper;
                        if (!hasUpperLayer(ground,levels,block,t.local,upper)) return say("Could not resolve terrain layers.");
                        plain=!upper;
                    }
                    if (!plain && t.index!=aimedIndex) continue;
                    if (useRecipe) {
                        if (!original) original=originalBlock(block,build,origin[0]/32+x/32,origin[1]/32+z/32);
                        if (!original) return say("Could not build original terrain from the site recipe.");
                        t.after=(*original)[t.local];
                    } else if (!game::ReadAt(baseCells[0]+sizeof(Cell)*t.index,t.after)) return say("Original column unavailable.");
                    const bool differs=useRecipe ? !sameProfile(t.before,t.after) : std::memcmp(&t.before,&t.after,sizeof(Cell))!=0;
                    if (t.index==aimedIndex)
                        std::snprintf(aimed,sizeof aimed,"Column %u (%d,%d) | ray %.3f m | current %.3f -> %s %.3f m | %s",
                            t.index,x,z,centre.y,surface(t.before),useRecipe?"recipe":"base",surface(t.after),
                            !plain?"skipped: upper terrain layer":!differs?"skipped: profile matches":"eligible");
                    if (plain && differs) tiles.push_back(t);
                    continue;
                }
                if (mode==replaceMode) {
                    const int layer=earth::top(t.before);
                    if (layer<0 || (t.before.material[layer]&31)!=id) continue;
                    t.after=t.before;
                    t.after.material[layer]=static_cast<unsigned char>((t.before.material[layer]&0xe0) | destination);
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
        if(mode==4 || mode==replaceMode) {
            commitColumns(get,set,ground,tallies,area,tiles,preview,apply,w,x0,z0,dx,dz);
            return;
        }
        if (tiles.empty()) return say(removing?"Removed 0 metric tons. No matching surface inside the brush.":"No editable surface for that material inside the brush.");
        if (removing) {
            // Share one stamp budget in proportion to the removable mass in each
            // column, cutting through its layers from the surface down.
            const double fraction=std::min(1.0,tonnes/totalWeight);
            double remaining=tonnes;
            for (auto& tile:tiles) {
                tile.after=tile.before;
                double budget=totalWeight<=tonnes ? remaining : std::min(remaining,tile.weight*fraction);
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
            if (!std::isfinite(delta) || delta>8) return say("Increase the brush radius or reduce tonnes to keep the deposit below 8 m.");
            t.after=t.before;
            auto& depth=t.after.depth[t.layer];
            if (depth==0) t.after.material[t.layer]=static_cast<unsigned char>(id);
            depth=float(double(depth)+delta);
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
    }
    void commitColumns(ReadColumn get,SetColumn set,uintptr_t ground,const uintptr_t ledger[2],double area,const std::vector<Tile>& tiles,
                 RestorePreview* preview,bool apply,uint32_t width,double x0,double z0,double dx,double dz,
                 const std::array<double,32>* excavationDensities=nullptr) {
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
        if (excavationDensities) {
            double removed=0;
            for (size_t i=0;i<n;++i) removed+=earth::mass(-delta[i],(*excavationDensities)[i]);
            std::snprintf(note,sizeof note,"Removed %.3f of %.3f metric tons across %zu columns.",removed,tonnes,count);
            size_t usedChars=std::strlen(note);
            if (failure) std::snprintf(note+usedChars,sizeof(note)-usedChars," Stopped while %s.",failure);
            else if (!ledgerMatch) std::strcat(note," Material tally verification failed.");
            else if (changed) std::snprintf(note+usedChars,sizeof(note)-usedChars," Skipped %zu changed columns.",changed);
            return;
        }
        const char* verb=mode==replaceMode?"Replaced":"Restored";
        if (failure) std::snprintf(note,sizeof note,"%s %zu/%zu columns. Stopped at column %u while %s.",verb,count,tiles.size(),failedColumn,failure);
        else if (!ledgerMatch) std::snprintf(note,sizeof note,"%s %zu/%zu columns. Material tally verification failed.",verb,count,tiles.size());
        else if (changed) std::snprintf(note,sizeof note,"%s %zu/%zu columns. %zu changed during the stroke.",verb,count,tiles.size(),changed);
        else if (mode==replaceMode && tiles.empty()) say("No matching exposed material inside the brush.");
        else if (mode==replaceMode) std::snprintf(note,sizeof note,"Replaced %s with %s across %zu columns.",earth::materials[material].name,earth::materials[replacement].name,count);
        else if (tiles.empty()) say("No eligible columns differ from the original terrain here.");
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
        if (!(tonnes>0 && tonnes<=100000 && rate>=0.05f && rate<=20 && radius>=1 && radius<=16 && height>=1 && height<=40)) {
            say("Choose a positive rain limit up to 100,000 t and a valid footprint, rate and height.");dragging=false;return;
        }
        const auto ids = siteMaterials(true);
        const int id = ids[material];
        auto emit=reinterpret_cast<Discharge>(game::Fn(game::B().discharge));
        uintptr_t ledger[2]{};
        if (id<0 || id>=16 || !emit || !game::Read(game::B().emitted_ledger,ledger) || !ledger[0] || ledger[1]<ledger[0] ||
            (ledger[1]-ledger[0])/sizeof(double)<=size_t(id)) {
            say("This site cannot emit the selected loose material.");dragging=false;return;
        }
        const bool blended=mix && secondary!=material;
        const auto& second=earth::materials[secondary];
        const int secondId=blended?ids[secondary]:id;
        if(secondId<0 || secondId>=16 || (ledger[1]-ledger[0])/sizeof(double)<=size_t(secondId)) {
            say("The second material is unavailable at this site.");dragging=false;return;
        }
        if (!rain.emitted && !rain.fraction) strokeMass=credit=0;
        const double perGrain=earth::mass(earth::grainVolume,mat.density);
        if (tonnes<std::min(perGrain,blended?earth::mass(earth::grainVolume,second.density):perGrain)) {say("The mass limit is smaller than one game grain.");dragging=false;return;}
        double x0,z0,x1,z1;
        if (!game::MapRect(x0,z0,x1,z1) || !(centre.x>=x0 && centre.x<x1 && centre.z>=z0 && centre.z<z1)) {
            say("Point inside the site."); dragging=false;return;
        }
        const int count=blended?128:rain.due(dt,rate,tonnes,mat.density);
        if(blended) {
            rain.fraction=1; // stroke has started, including time before its first grain
            credit=std::min(credit+std::clamp(dt,0.0,0.1)*rate,128*std::max(perGrain,earth::mass(earth::grainVolume,second.density)));
        }
        bool massLimit=false;
        bool full=false;
        for (int i=0;i<count;++i) {
            const bool useSecond=blended && ((rain.emitted*share+50)%100+share>=100);
            const double cost=useSecond?earth::mass(earth::grainVolume,second.density):perGrain;
            if (strokeMass+cost>tonnes+1e-12) {massLimit=true;break;}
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
        const bool limit=massLimit || (!blended && (rain.emitted+1)*perGrain>tonnes+1e-12);
        if(limit) dragging=false;
        std::snprintf(note,sizeof note,"%s%.3f t of %s emitted (%llu grains).",full?"Emission refused; release to retry. ":limit?"Stroke limit reached. ":"",
                      strokeMass,blended?"mix":mat.name,(unsigned long long)rain.emitted);
    }
    void Draw() override {
#ifndef DIRTYTOOLS_TEST
        if (ImGui::CollapsingHeader("Loose material volume calculator")) {
            static int choice = 0;
            static double mass = 1.0;
            if (ImGui::BeginCombo("Reference material", earth::materials[choice].name)) {
                for (int i = 0; i < int(std::size(earth::materials)); ++i)
                    if (ImGui::Selectable(earth::materials[i].name, choice == i)) choice = i;
                ImGui::EndCombo();
            }
            ImGui::InputDouble("Metric tonnes", &mass, 1, 10, "%.3f");
            if (std::isfinite(mass) && mass >= 0 && mass <= 1000000)
                ui::Hint("Estimated loose volume: %.2f cubic metres", earth::volume(mass, earth::materials[choice].density));
            else ui::Hint("Enter a mass between 0 and 1,000,000 tonnes.");
        }
        if (!game::FullRuntimeSupported()) {
            ImGui::TextWrapped("Earthworks is unavailable for %s. This version needs terrain column, material and loose-grain support for the running game.", game::BuildName());
            return;
        }
        ImGui::Combo("Brush",&mode,brushNames,int(std::size(brushNames)));
        MaterialIds ids{};
        if(mode==2) ImGui::Checkbox("All materials",&excavateAll);
        if(mode!=4 && !(mode==2 && excavateAll)) {
            ids = siteMaterials(mode == 3);
            const int selected = availableSelection(ids, material);
            if (selected < 0) {
                ui::Hint("No materials available for this brush on the current site.");
                return;
            }
            material = selected;
            if (ImGui::BeginCombo(mode==replaceMode?"From material":"Material",earth::materials[material].name)) {
                for (int i=0;i<int(ids.size());++i)
                    if (ids[i]>=0 && ImGui::Selectable(earth::materials[i].name,i==material)) material=i;
                ImGui::EndCombo();
            }
        }
        if(mode==replaceMode) {
            const int choice=availableSelection(ids,replacement,material);
            if (choice<0) { ui::Hint("Replace needs two materials available at this site."); return; }
            replacement=choice;
            if (ImGui::BeginCombo("To material",earth::materials[replacement].name)) {
                for (int i=0;i<int(ids.size());++i)
                    if (i!=material && ids[i]>=0 && ImGui::Selectable(earth::materials[i].name,i==replacement)) replacement=i;
                ImGui::EndCombo();
            }
            ui::Hint("Swap the full exposed layer wherever it matches. Ground height stays the same.");
        }
        if(mode!=4 && mode!=replaceMode) ImGui::InputDouble(mode==2?"Remove up to (metric tons per stamp)":mode==3?"Tonnes per hold (limit)":"Metric tonnes per stamp",&tonnes,1,10,"%.3f");
        ui::Slider("Radius",&radius,1,16,"%.1f m");
        if(mode==3) {
            const int alternative = availableSelection(ids, secondary, material);
            if (alternative < 0) mix = false;
            ImGui::BeginDisabled(alternative < 0);
            ImGui::Checkbox("Mix two materials",&mix);
            ImGui::EndDisabled();
            if(mix) {
                secondary = alternative;
                if(ImGui::BeginCombo("Second material",earth::materials[secondary].name)) {
                    for(int i=0;i<int(std::size(earth::materials));++i)
                        if(i!=material && ids[i]>=0 && ImGui::Selectable(earth::materials[i].name,i==secondary)) secondary=i;
                    ImGui::EndCombo();
                }
                ImGui::SliderInt("Second material by volume",&share,1,99,"%d%%");
            }
            ui::Slider("Release height",&height,1,40,"%.1f m");
            ui::Slider("Rain rate",&rate,0.05f,20,"%.2f t/s");
        }
        if(mode==2) ui::Hint("Each stamp removes available material from the surface down, up to the limit.");
        if(mode!=4 && mode!=replaceMode && !(mode==2 && excavateAll) && std::isfinite(tonnes)&&tonnes>0) {
            double density = earth::materials[material].density;
            if (mode == 3 && mix) density = std::lerp(density, earth::materials[secondary].density, share / 100.0);
            ui::Dim("%.3f cubic metres at %.0f kg/m3",earth::volume(tonnes,density),density);
        }
        if(mode==4) ui::Hint("Paint to restore the site base surface and its material layers.");
        if(ui::Button("Paint with mouse")) {
            targetSession=game::Session(); siteKey=tp::SiteKey();
            if(canEdit()) {
                restorePointer.cancel(ImGui::GetIO().MouseDown[0] || (GetAsyncKeyState(GetSystemMetrics(SM_SWAPBUTTON) ? VK_RBUTTON : VK_LBUTTON) & 0x8000));
                originals.clear(); cancelSweep(); resetHover(); lastRestore[0]=0;
                canvas=true;dragging=false;pending=false;say("Point at the ground and hold the left mouse button.");}
        }
        if(mode==3) {ui::Hint("%s",note);return;}
        if(ui::Button("Pick ground under crosshair")) {
            game::Vec3 point{};
            const long long site=tp::SiteKey();
            if(site && game::Session()&&game::OnMainThread()&&tp::Crosshair(point)) {
                originals.clear(); centre=point;targetSession=game::Session();siteKey=site;
                std::snprintf(note,sizeof note,"Ground selected. Apply once to edit this area.");
            } else {Reset();std::snprintf(note,sizeof note,"No ground hit. Aim at the site and try again.");}
        }
        if(targetSession) ui::Dim("Centre X %.2f, Z %.2f",centre.x,centre.z);
        ImGui::BeginDisabled(!targetSession||pending);
        if(ui::Button("Apply brush once")) pending=true;
        ImGui::EndDisabled();
        ui::Hint("%s",note);
#endif
    }
};
REGISTER_FEATURE(Earthworks);
}

#ifndef DIRTYTOOLS_TEST
bool earth::BrushCanvasActive() { return g_feature_Earthworks.canvas; }
bool earth::DrawBrushCanvas() {
    auto& tool=g_feature_Earthworks;
    if (!tool.canvas) return false;
    auto& io=ImGui::GetIO();
    const bool focused=input::GameFocused() && menu::Mouse()==menu::MouseMode::Cursor;
    ImGui::SetNextWindowPos(ui::HudAnchor(),ImGuiCond_Always,{0,1});
    ImGui::SetNextWindowBgAlpha(0.92f);
    ImGui::PushStyleColor(ImGuiCol_WindowBg, ui::kPaperTop);
    ImGui::Begin("##earthworks_tools",nullptr,ImGuiWindowFlags_AlwaysAutoResize|ImGuiWindowFlags_NoDecoration|ImGuiWindowFlags_NoMove);
    if (tool.mode==4) ImGui::Text("Restore  |  %.1f m",tool.radius);
    else if (tool.mode==replaceMode) ImGui::Text("Replace %s with %s  |  %.1f m",materials[tool.material].name,materials[tool.replacement].name,tool.radius);
    else ImGui::Text("%s  |  %s  |  %.1f m",brushNames[tool.mode],tool.mode==2 && tool.excavateAll?"All materials":materials[tool.material].name,tool.radius);
    ImGui::TextUnformatted(tool.mode==3?"Hold LMB to rain. Wheel adjusts radius.":"Click to stamp. Drag to paint. Wheel adjusts radius.");
    if (tool.mode==4) {
        if (tool.aimed[0]) ImGui::TextUnformatted(tool.aimed);
        ImGui::TextUnformatted("Enter also restores the spot under the cursor.");
        if (tool.lastRestore[0]) ImGui::Text("Last stamp: %s",tool.lastRestore);
    }
    ImGui::TextUnformatted(tool.note);
    menu::FreelookHint();
    const bool back=ImGui::Button("Back to settings (RMB)");
    const ImVec2 pos=ImGui::GetWindowPos(), size=ImGui::GetWindowSize(), mouse=io.MousePos;
    ui::ReserveHud(size.y);
    const bool overBar=mouse.x>=pos.x && mouse.y>=pos.y && mouse.x<pos.x+size.x && mouse.y<pos.y+size.y;
    ImGui::End();
    ImGui::PopStyleColor();
    if (back || (focused && (ImGui::IsMouseClicked(ImGuiMouseButton_Right) || ImGui::IsKeyPressed(ImGuiKey_Escape)))) {
        tool.Reset(); return true;
    }
    const bool restoreDown = tool.mode==4 && (io.MouseDown[0] ||
        (GetAsyncKeyState(GetSystemMetrics(SM_SWAPBUTTON) ? VK_RBUTTON : VK_LBUTTON) & 0x8000));
    if (!focused || overBar || !game::OnMainThread() || mouse.x<0 || mouse.y<0 ||
        mouse.x>=io.DisplaySize.x || mouse.y>=io.DisplaySize.y) {
        tool.leaveAim(restoreDown,focused && game::OnMainThread(),ImGui::GetTime()); return true;
    }
    tool.radius=std::clamp(tool.radius+io.MouseWheel*0.5f,1.0f,16.0f);
    game::Vec3 eye{},hit{};
    float yaw,pitch,fov;
    double x0,z0,x1,z1;
    if (!game::Camera(eye,yaw,pitch,&fov) || !game::MapRect(x0,z0,x1,z1)) {
        tool.leaveAim(restoreDown,false,ImGui::GetTime()); tool.say("Waiting for site camera and map."); return true;
    }
    const View view=View::camera(eye,yaw,pitch,fov,io.DisplaySize.x,io.DisplaySize.y);
    if (!tp::GroundRay(eye,view.ray(mouse.x,mouse.y),hit) || !(hit.x>=x0 && hit.x<x1 && hit.z>=z0 && hit.z<z1)) {
        tool.leaveAim(restoreDown,true,ImGui::GetTime()); tool.say("Aim at ground inside the site.");return true;
    }
    const bool clicked=ImGui::IsMouseClicked(ImGuiMouseButton_Left);
    if(clicked) {tool.dragging=true;tool.rain={};}
    if(!ImGui::IsMouseDown(ImGuiMouseButton_Left)) tool.dragging=false;
    tool.centre=hit;
    auto draw=ImGui::GetBackgroundDrawList();
    if(tool.mode==4) {
        const auto& preview=tool.hover;
        const bool enter=ImGui::IsKeyPressed(ImGuiKey_Enter,false) || ImGui::IsKeyPressed(ImGuiKey_KeypadEnter,false);
        const bool stamp=tool.updateRestoreCanvas(restoreDown,io.MouseClicked[0],enter,ImGui::GetTime());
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
        if(preview.valid && !stamp) std::snprintf(tool.note,sizeof tool.note,"%zu columns would change. Green: raise | Amber: lower | Blue: layers",preview.changed);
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
    if (!tool.dragging || tool.mode==4) return true;
    if (tool.mode==3) tool.shower(io.DeltaTime);
    else if (clicked || std::hypot(hit.x-tool.lastStamp.x,hit.z-tool.lastStamp.z)>=(tool.mode==4?0.25:tool.radius)) {
        tool.run(); tool.lastStamp=hit;
    }
    return true;
}
#endif
