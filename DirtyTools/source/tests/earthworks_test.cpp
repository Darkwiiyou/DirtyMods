// Compile with MSVC. Exercise the production brush against an in-memory 8 m site.
#define DIRTYTOOLS_TEST
#include "../src/features/earthworks.cpp"
#include "../src/features/earthworks_grade.cpp"
#include <cassert>
#include <iostream>
#include <fstream>

namespace fixture {
game::Build build{};
alignas(16) unsigned char session[0x1D140]{};
alignas(16) unsigned char materialTable[2*0x170]{};
Cell cells[32*32]{};
std::vector<Cell> wideCells;
unsigned side=32;
unsigned reads=0;
BlockCells authored{};
int recipeCalls=0, originX=0, originZ=0;
void recipe(uintptr_t s,int bx,int bz,Cell* out,void* levels,void* options,void* extra) {
    assert(s==uintptr_t(session) && bx>=originX/32 && bx<originX/32+int(side/32) &&
           bz>=originZ/32 && bz<originZ/32+int(side/32));
    assert(!levels && !options && !extra);
    std::copy(authored.begin(),authored.end(),out);
    ++recipeCalls;
}
double ledger=0;
int writes=0, stopAfter=-1;
int accepted=0, capacity=10000, sandCount=0;
std::array<int,16> acceptedByMaterial{};
double grainLedger=0;
bool accept(uintptr_t s,const earth::Outlet* out,int id) {
    assert(s==uintptr_t(session) && id>=0 && size_t(id)<acceptedByMaterial.size() && out->velocity[1]==-1);
    assert(out->position[0]>=0 && out->position[0]<8 && out->position[2]>=0 && out->position[2]<8);
    assert(out->position[1]==out->surfaceHint+8);
    if(accepted==capacity) return false;
    ++acceptedByMaterial[id];
    if(id==1) ++sandCount;
    ++accepted;grainLedger+=earth::grainVolume;return true;
}
bool gameTally=false;
double* materialTallies=nullptr;
long long key=101;
int settlingColumn=-1, settlingReads=0;
int rejectColumn=-1;
bool rejectOnce=false;
struct Stick { float x,z,mark; unsigned other[3]{}; };
std::array<std::vector<Stick>,8> sticks;
bool gradeValid=true;
bool gradeSample(uintptr_t s,int area,float x,float z,float* y,float* dx,float* dz) {
    assert(s==uintptr_t(session) && area>=0 && area<8 && !dx && !dz);
    if (!gradeValid) return false;
    *y=area==1 ? 3+0.5f*(x-4) : 2+0.25f*(z-4);
    return true;
}
const Cell* get(uintptr_t, uint32_t i) {
    ++reads;
    if (!wideCells.empty()) return &wideCells.at(i);
    if (i>=std::size(cells)) return nullptr;
    if (int(i)==settlingColumn && ++settlingReads==2) cells[i].depth[0]+=0.125f;
    return &cells[i];
}
void set(uintptr_t, const int32_t* at, const Cell* cell) {
    if (!wideCells.empty()) {
        assert(at[0]>=0 && at[1]==-1 && at[2]==int(((at[0]/side)&31)*32+(at[0]%side&31)));
        wideCells.at(at[0])=*cell;
        ++writes;
        return;
    }
    assert(at[0]>=0 && at[0]<1024 && at[1]==-1 && at[2]==at[0]);
    if (rejectOnce && at[0]==rejectColumn) { rejectOnce=false; return; }
    if(writes==stopAfter) return;
    if(materialTallies) for (int j=0;j<4;++j) {
        const Cell& old=cells[at[0]];
        materialTallies[old.material[j]&31]-=old.depth[j]*0.0625;
        materialTallies[cell->material[j]&31]+=cell->depth[j]*0.0625;
    }
    if(gameTally) for(int j=0;j<4;++j)
        ledger+=(double(cell->depth[j])-cells[at[0]].depth[j])*0.0625;
    cells[at[0]]=*cell;
    ++writes;
}
template<class T> void field(size_t off,T value) { std::memcpy(session+off,&value,sizeof value); }
void plant(int area,float x,float z) {
    sticks[area].push_back({x,z,0});
    field(build.grade_sticks+area*32,uintptr_t(sticks[area].data()));
    field(build.grade_sticks+area*32+8,uintptr_t(sticks[area].data()+sticks[area].size()));
}
void reset(Earthworks& tool) {
    reads=0; side=32; wideCells.clear();
    std::memset(session,0,sizeof session);
    std::memset(cells,0,sizeof cells);
    build.id="9b728dc85f75";build.materials=8;build.tally=32;build.ground=64;
    build.full_dirtytools=true;build.emitted_ledger=0x1D108;
    build.networked=660;build.guest=661;build.local_player=664;
    field(8,uintptr_t(materialTable));field(16,uintptr_t(materialTable+sizeof materialTable));
    const char* name="gravel";size_t len=6;
    std::memcpy(materialTable,&name,sizeof name);std::memcpy(materialTable+8,&len,sizeof len);
    const char* sand="sand"; size_t sandLength=4;
    std::memcpy(materialTable+0x170,&sand,sizeof sand);std::memcpy(materialTable+0x178,&sandLength,sizeof sandLength);
    field(32,uintptr_t(&ledger));field(40,uintptr_t(&ledger+1));
    field(64+0x9C,32u);field(64+0xA0,32u);field(64+0xA4,1u);
    build.recipe_block={};originX=originZ=recipeCalls=0;
    build.grade_sticks=0x1000;build.grade_surface.rva=1;
    for (auto& group:sticks) group.clear();
    gradeValid=true;rejectColumn=-1;rejectOnce=false;
    writes=0;stopAfter=-1;gameTally=false;ledger=0;key=101;
    accepted=0;sandCount=0;tool.mix=false;tool.excavateAll=tool.replaceAll=false;capacity=10000;grainLedger=0;tool.Reset();
    acceptedByMaterial.fill(0);
    field(0x1D108,uintptr_t(&grainLedger));field(0x1D110,uintptr_t(&grainLedger+1));
    tool.centre={4,0,4};tool.targetSession=uintptr_t(session);tool.siteKey=key;
    tool.radius=2;tool.tonnes=tool.maxTonnes=1.8;tool.rate=1;tool.material=1;tool.mode=0;
}
double volume() {
    double sum=0;
    for(auto& c:cells) for(auto h:c.depth)sum+=double(h)*0.0625;
    return sum;
}
}
namespace game {
const Build& B(){return fixture::build;}
bool Known(){return true;}
uintptr_t Session(){return uintptr_t(fixture::session);}
bool OnMainThread(){return true;}
bool CopyIn(uintptr_t a,void* d,size_t n){std::memcpy(d,reinterpret_cast<void*>(a),n);return true;}
bool CopyOut(uintptr_t a,const void* s,size_t n){std::memcpy(reinterpret_cast<void*>(a),s,n);return true;}
uintptr_t Fn(const Code& c){if(&c==&B().grade_surface)return c.rva ? uintptr_t(&fixture::gradeSample) : 0;if(&c==&B().recipe_block)return uintptr_t(&fixture::recipe);if(&c==&B().discharge)return uintptr_t(&fixture::accept);return &c==&B().cell_at ? uintptr_t(&fixture::get) : uintptr_t(&fixture::set);}
bool GroundHeight(double x,double z,float& y){y=float(x+z);return true;}
bool MapRect(double& x,double& z,double& x1,double& z1){x=fixture::originX*0.25;z=fixture::originZ*0.25;x1=x+fixture::side*0.25;z1=z+fixture::side*0.25;return true;}
}
namespace tp { long long SiteKey(){return fixture::key;} }
template<size_t Stride> void replaySiteRain() {
    using namespace fixture;
    Earthworks tool;
    reset(tool);
    build.material_stride=Stride;
    // Registry order and ledger length recorded together in the 27212622 Valley dump.
    const char* names[] = {"sand","gravel","asphalt","ice","snow","rock","roadmix","concrete",
                           "duff","topsoil","dirt","quartz","quartz_gravel","rusty_ore","blue_ore_2","rusty_ore_2"};
    std::array<std::array<unsigned char,Stride>,std::size(names)> registry{};
    auto loadNames = [&](const char* const (&siteNames)[std::size(names)]) {
        for (size_t i = 0; i < registry.size(); ++i) {
            const uintptr_t view[] = {uintptr_t(siteNames[i]), std::strlen(siteNames[i])};
            std::memcpy(registry[i].data(), view, sizeof view);
        }
    };
    loadNames(names);
    double emittedVolumes[16]{};
    field(build.materials, uintptr_t(registry.data()));
    field(build.materials + 8, uintptr_t(registry.data() + registry.size()));
    field(build.emitted_ledger, uintptr_t(emittedVolumes));
    field(build.emitted_ledger + 8, uintptr_t(emittedVolumes + 16));
    auto ids = siteMaterials(true);
    assert(std::count_if(ids.begin(), ids.end(), [](int id){return id >= 0;}) == 16);
    assert(ids[2] == -1 && ids[11] == -1 && ids.back() == 15);
    // A catalogue selection survives a missing site ID. Valley ID 2 is
    // asphalt, so treating the clay button index as a native ID would paint it.
    double terrainVolumes[16]{};
    field(build.tally,uintptr_t(terrainVolumes));
    field(build.tally+8,uintptr_t(terrainVolumes+16));
    for (int missing : {2,11}) {
        tool.material=missing;
        tool.beginHold();
        tool.flow(0.1);
        assert(!writes && !tool.dragging && tool.material==missing);
        assert(std::strstr(tool.note,earth::materials[missing].name));
        tool.mode=replaceMode;
        tool.replaceAll=true;
        tool.replacement=missing;
        tool.run();
        assert(!writes && std::strstr(tool.note,earth::materials[missing].name));
        tool.replacement=1;
        assert(!tool.missingMaterial(siteMaterials(false)));
        tool.mode=3;
        tool.material=1;tool.mix=true;tool.secondary=missing;
        tool.beginHold();tool.shower(0.1);
        assert(!accepted && !tool.dragging && std::strstr(tool.note,earth::materials[missing].name));
        tool.mode=0;
    }
    tool.mode=3;tool.material=0;tool.secondary=int(ids.size()-1);tool.share=25;tool.mix=true;
    tool.maxTonnes=0.1;tool.rate=1;tool.dragging=true;
    for (int i=0;i<120 && tool.dragging;++i) tool.shower(1.0/60);
    assert(!tool.dragging && accepted>0 && acceptedByMaterial[0]+acceptedByMaterial[15]==accepted);
    assert(std::abs(acceptedByMaterial[15]-accepted*0.25)<=0.5);
    assert(std::abs(tool.strokeMass-earth::grainVolume*(1.6*acceptedByMaterial[0]+3.0*acceptedByMaterial[15]))<1e-9);
    assert(tool.strokeMass<=tool.maxTonnes && tool.maxTonnes-tool.strokeMass<earth::grainVolume*3.0);
    field(build.emitted_ledger + 8, uintptr_t(emittedVolumes + 1));
    ids=siteMaterials(true);
    assert(ids[0]==0 && ids.back()==-1 && tool.missingMaterial(ids));
    int before=accepted;
    tool.shower(0.1);
    assert(accepted==before);
    std::cout<<"Valley material registry and mixed-rain checks passed.\n";

    // F8 ground.overlay on Flower Hill, tick 379104. Keep the same table
    // address to catch accidental reuse of site-specific IDs across loads.
    const char* flowerHill[] = {"sand","gravel","clay","asphalt","ice","snow","rock","roadmix",
                                "concrete","duff","topsoil","moraine","dirt","quartz","quartz_gravel","rusty_ore"};
    loadNames(flowerHill);
    field(build.emitted_ledger + 8, uintptr_t(emittedVolumes + 16));
    ++key;
    tool.dragging = tool.canvas = tool.pending = true;
    tool.Tick();
    assert(!tool.targetSession && !tool.dragging && !tool.canvas && !tool.pending);
    tool.targetSession = uintptr_t(session);
    tool.siteKey = key;
    ids = siteMaterials(true);
    assert(ids[2] == 2 && ids[11] == 11 && ids[12] == 12 && ids.back() == -1);
    tool.shower(0.1);  // Valley's previously selected ore is unavailable.
    assert(accepted == before && tool.secondary==17 && std::strstr(tool.note,"rusty_ore_2"));
    tool.mix = false;
    tool.material = 12;  // Dirt was ID 10 in Valley and is ID 12 here.
    tool.dragging = true;
    tool.shower(0.1);
    assert(accepted > before && acceptedByMaterial[12] == accepted - before);
    std::cout<<"Valley to Flower Hill brush reset and material selection passed.\n";
}

// Optional offline replay from one 32 x 32 block of captured base columns.
// The simulated edit and its ledger live entirely in the test fixture.
void replayGroundBlock(const char* path) {
    using namespace fixture;
    Earthworks tool;
    reset(tool);
    Cell original[1024]{};
    std::ifstream input(path, std::ios::binary);
    assert(input.read(reinterpret_cast<char*>(original), sizeof original));
    assert(input.peek() == std::char_traits<char>::eof());
    std::memcpy(cells, original, sizeof cells);
    double tallies[32]{};
    field(build.tally, uintptr_t(tallies));
    field(build.tally + 8, uintptr_t(tallies + 32));
    field(build.ground + 0xe8, uintptr_t(original));
    field(build.ground + 0xf0, uintptr_t(original + 1024));
    tool.tonnes = 0.18;
    tool.run();
    const int deposited = writes;
    assert(deposited > 0 && std::abs(tallies[0] - 0.1) < 1e-5);
    tool.mode = 4;
    RestorePreview preview;
    tool.run(&preview, false);
    assert(preview.valid && int(preview.columns.size()) == deposited && writes == deposited);
    for (const auto& ghost : preview.columns) {
        const auto i = int(ghost.z * 4) * 32 + int(ghost.x * 4);
        assert(i >= 0 && i < 1024);
        assert(ghost.current == surface(cells[i]) && ghost.target == surface(original[i]));
        assert(ghost.current > ghost.target);
    }
    tool.run();
    assert(writes == 2 * deposited && std::memcmp(cells, original, sizeof cells) == 0);
    for (double t : tallies) assert(std::abs(t) < 1e-7);
    std::cout << "Captured block: previewed and restored " << deposited
              << " changed columns. All 1024 columns match the original.\n";
}

// A loaded save with no sparse edits: the live getter and the old base
// pointer resolve to identical bytes even though the recipe is 1.5 m higher.
void replayAlreadyDug() {
    using namespace fixture;
    Earthworks tool;
    reset(tool);
    originX=-896; originZ=-2592;
    field(build.ground+0xbc,originX); field(build.ground+0xc0,originZ);
    tool.centre={originX*0.25+4.125,10.5,originZ*0.25+4.125};
    tool.mode=4;
    const int dug=16*32+16, neighbor=dug+1;
    const float rock=10.0f;
    for (auto& cell:authored) {
        cell={};
        std::memcpy(cell.geometry,&rock,sizeof rock);
        cell.depth[0]=2.0f;
    }
    std::copy(authored.begin(),authored.end(),cells);
    cells[dug].depth[0]=0.5f;
    cells[neighbor].material[3]=32; // residual ID in an empty layer
    const Cell untouched=cells[neighbor];
    field(build.ground+0xe8,uintptr_t(cells));
    field(build.ground+0xf0,uintptr_t(cells+1024));
    auto& preview=tool.hover;
    tool.run(&preview,false);
    assert(preview.valid && preview.columns.empty()); // reproduce prior comparator
    build.recipe_block.rva=0xcb67e0;
    // The fast path deliberately leaves an excavation baked into the loaded base.
    tool.run();
    assert(!writes && !recipeCalls && cells[dug].depth[0]==0.5f);
    tool.originalSite=true;
    tool.resetHover();
    assert(!tool.updateRestoreCanvas(false,false,false,0));
    assert(!recipeCalls && !preview.valid);
    assert(!tool.updateRestoreCanvas(false,false,false,0.31));
    assert(!tool.updateRestoreCanvas(false,false,false,0.32));
    assert(writes==0 && recipeCalls==1 && preview.valid && preview.columns.size()==1);
    assert(preview.columns[0].current==10.5 && preview.columns[0].target==12);
    assert(std::strstr(tool.aimed,"Column 528") && std::strstr(tool.aimed,"eligible"));
    cells[dug+2].depth[0]=0.125f;
    assert(!tool.updateRestoreCanvas(false,false,false,0.33));
    assert(preview.changed==1); // reuse stationary preview until its refresh
    assert(!tool.updateRestoreCanvas(false,false,false,0.58));
    assert(preview.changed==2);
    cells[dug+2]=authored[dug+2];
    assert(tool.updateRestoreCanvas(true,true,false,0.59)); // fresh scan for click
    assert(!preview.valid && preview.columns.empty());
    assert(writes==1 && std::strstr(tool.lastRestore,"write verified 12.000"));
    assert(!std::memcmp(&untouched,&cells[neighbor],sizeof(Cell)));
    assert(!std::memcmp(&authored[dug],&cells[dug],sizeof(Cell)));
    tool.centre.x+=0.25; cells[dug+2].depth[0]=0.25f;
    assert(tool.updateRestoreCanvas(true,false,false,0.60)); // drag
    assert(writes==2 && std::strstr(tool.aimed,"skipped: profile matches"));
    cells[dug].depth[0]=1;
    assert(tool.updateRestoreCanvas(false,false,true,0.61)); // Enter
    assert(writes==3 && recipeCalls==1 && !std::memcmp(&untouched,&cells[neighbor],sizeof(Cell)));
    tool.run(&preview,false);
    assert(preview.valid && preview.columns.empty());
    // A roof elsewhere in this block must not suppress the excavated column.
    BlockCells upper{};
    upper[neighbor].depth[0]=1.0f;
    uint32_t id=0;
    const uintptr_t ids[]={uintptr_t(&id),uintptr_t(&id+1),uintptr_t(&id+1)};
    field(build.ground+0x1f8,uintptr_t(ids));
    field(build.ground+0x230,uintptr_t(upper.data()));
    field(build.ground+0x238,uintptr_t(upper.data()+upper.size()));
    cells[dug].depth[0]=0.25f;
    tool.run(&preview,false);
    assert(preview.valid && preview.columns.size()==1 && std::strstr(tool.aimed,"skipped: upper terrain layer"));
    tool.applyRestore();
    assert(writes==4 && cells[dug].depth[0]==2 && !std::memcmp(&untouched,&cells[neighbor],sizeof(Cell)));
    std::cout<<"Loaded excavation, column 528: old preview 0, recipe preview 1, 10.500 -> 12.000 m. "
                "Click, drag and Enter verified; neighboring column unchanged.\n";
}

void testRestorePreviewBudget() {
    constexpr uint32_t width=128;
    std::vector<Tile> tiles(width*width);
    for (uint32_t i=0;i<tiles.size();++i) {
        tiles[i].index=i;
        tiles[i].after.depth[0]=1;
    }
    RestorePreview preview;
    preview.build(tiles,width,0,0,0.25,0.25);
    assert(preview.changed==tiles.size() && preview.columns.size()==width);
    for (const auto& span:preview.columns) assert(span.dx==32 && span.dz==0.25);
    for (auto& tile:tiles) tile.after.depth[0]+=float(tile.index%2);
    preview.clear();
    preview.build(tiles,width,0,0,0.25,0.25);
    assert(preview.changed==tiles.size() && preview.columns.size()==RestorePreview::maxPatches);
    assert(preview.columns.front().x==0 && preview.columns.back().x==31.75 && preview.columns.back().z==31.75);
}
void testRestoreBlockEviction() {
    Earthworks tool;
    fixture::reset(tool);
    // Reuse a plain authored block for each synthetic block ID.
    for (uint32_t i=0;i<128;++i) assert(tool.originalBlock(i,fixture::recipe,0,0));
    assert(tool.originalBlock(0,fixture::recipe,0,0));
    assert(tool.originalBlock(128,fixture::recipe,0,0));
    assert(tool.originals.size()==128 && tool.originals.contains(0) && !tool.originals.contains(1));
    assert(tool.originalBlock(0,fixture::recipe,0,0) && fixture::recipeCalls==129);
}
void testFastRestore() {
    using namespace fixture;
    Earthworks tool;
    reset(tool);
    side=256;
    wideCells.resize(side*side);
    std::vector<Cell> base(wideCells.size());
    field(build.ground+0x9C,side);field(build.ground+0xA0,side);field(build.ground+0xA4,side/32);
    field(build.ground+0xe8,uintptr_t(base.data()));
    field(build.ground+0xf0,uintptr_t(base.data()+base.size()));
    build.recipe_block.rva=1;
    tool.mode=4;
    tool.centre={32,0,32};
    tool.radius=6;
    double now=0;
    for(int i=0;i<60;++i) {
        tool.centre.x+=.32;
        tool.updateRestoreCanvas(false,false,false,now+=.016);
    }
    assert(!reads && !writes && !recipeCalls);
    tool.radius=16;
    tool.centre={32,0,32};
    for(auto& cell:wideCells) cell.depth[0]=1;
    ledger=wideCells.size()*.0625;
    for(int i=0;i<10;++i)tool.updateRestoreCanvas(false,false,false,now+=.016);
    const auto expected=tool.hover.changed;
    assert(tool.hover.valid && expected>12000 && !writes && !recipeCalls);
    // A quick click starts a partial pass. Releasing over another point must
    // finish exactly the clicked circle without applying the new one.
    assert(tool.updateRestoreCanvas(true,true,false,now+=.016));
    assert(!tool.sweep.order.empty() && writes>0 && size_t(writes)<expected);
    tool.centre={10,0,10};
    for(int i=0;i<100 && !tool.sweep.order.empty();++i)
        tool.updateRestoreCanvas(false,false,false,now+=.016);
    assert(!recipeCalls && tool.sweep.order.empty() && size_t(writes)==expected);
    assert(wideCells[40*side+40].depth[0]==1 && wideCells[128*side+128].depth[0]==0);
    assert(ledger==(wideCells.size()-expected)*.0625);
    tool.centre={32,0,32};
    tool.updateRestoreCanvas(true,true,false,now+=.016);
    for(int i=0;i<40;++i) tool.updateRestoreCanvas(true,false,false,now+=.016);
    assert(size_t(writes)==expected && !recipeCalls);
    tool.leaveAim(true);
    assert(tool.sweep.order.empty());
    // Saved terrain is written into the base before play. Original site must
    // preserve the pre-overlay profile while bouncing between brush modes.
    auto& snapshot=earth::originalTerrain;
    const auto bytes=base.size()*sizeof(Cell);
    const auto at=uintptr_t(base.data());
    const auto owner=tool.targetSession;
    assert(!snapshot.capture(owner,bytes)); // missing capacity
    field(build.ground+0xf8,at+bytes);
    assert(!snapshot.capture(owner,bytes-1));
    assert(snapshot.capture(owner,bytes));
    assert(!snapshot.match(owner+1,at,side,side,0,0));
    assert(!snapshot.match(owner,at+32,side,side,0,0));
    assert(!snapshot.match(owner,at,side,side,8,0));
    assert(!snapshot.match(owner,at,side/2,side,0,0));
    for(auto& c:base)c.depth[0]=1;
    wideCells=base;
    ledger=base.size()*.0625;
    writes=0;
    tool.resetHover();
    tool.leaveAim(false);
    tool.originalSite=true;
    for(int i=0;i<30;++i)tool.updateRestoreCanvas(false,false,false,now+=.016);
    assert(tool.hover.valid && tool.hover.changed==expected && !recipeCalls);
    tool.updateRestoreCanvas(true,true,false,now+=.016);
    for(int i=0;i<100;++i)tool.updateRestoreCanvas(false,false,false,now+=.016);
    assert(!recipeCalls && tool.sweep.order.empty() && size_t(writes)==expected);
    assert(ledger==(wideCells.size()-expected)*.0625);
    assert(wideCells[128*side+128].depth[0]==0 && base[128*side+128].depth[0]==1);
    snapshot.clear();
    assert(!snapshot.bytes() && !snapshot.match(owner,at,side,side,0,0));
    std::puts("Original site: saved excavation, grid identity, allocation limit and ledger passed without generation.");
    std::puts("Fast Restore: moving hover, 16 m click, release drain, intact site and ledger without recipe calls passed.");
}

void testLargeRestoreSweep() {
    using namespace fixture;
    Earthworks tool;
    reset(tool);
    side=512; wideCells.resize(side*side);
    field(build.ground+0x9C,side);field(build.ground+0xA0,side);field(build.ground+0xA4,side/32);
    authored={};build.recipe_block.rva=1;
    tool.mode=4;tool.radius=16;tool.originalSite=true;
    const game::Vec3 path[]={{20,0,25},{20.5,0,25},{34,0,29},{89,0,87},{126,0,100},{123,0,118}};
    double now=0;
    for (const auto& point:path) {
        tool.centre=point;
        tool.updateRestoreCanvas(false,false,false,now+=0.016);
    }
    assert(reads==0 && recipeCalls==0 && writes==0);
    for (int frame=0;frame<100 && !tool.hover.valid;++frame) {
        const auto before=recipeCalls;
        tool.updateRestoreCanvas(false,false,false,now+=0.016);
        assert(recipeCalls-before<=1);
    }
    assert(tool.hover.valid && tool.hover.changed==0);
    for (auto& cell:wideCells) cell.depth[0]=1;
    ledger=wideCells.size()*0.0625;
    for (const auto& point:path) {
        const int before=recipeCalls;
        tool.centre=point;
        const bool first= &point==path;
        assert(tool.updateRestoreCanvas(true,first,false,now+=0.016));
        assert(recipeCalls-before<=1);
    }
    assert(!tool.sweep.order.empty());
    for (int frame=0;frame<512 && !tool.sweep.order.empty();++frame)
        tool.updateRestoreCanvas(true,false,false,now+=0.016);
    assert(tool.sweep.order.empty() && tool.recheckOnRelease);
    // Edits made between the last work batch and release: only the one
    // inside the final footprint should be picked up by the release pass.
    const auto edited=unsigned(path[0].z*4)*side+unsigned(path[0].x*4);
    wideCells[edited].depth[0]=2; ledger+=0.125;
    const auto& lastPoint=path[std::size(path)-1];
    const auto finalCell=unsigned(lastPoint.z*4)*side+unsigned(lastPoint.x*4);
    wideCells[finalCell].depth[0]=1; ledger+=0.0625;
    for (int frame=0;frame<512 && (tool.recheckOnRelease || !tool.sweep.order.empty());++frame)
        tool.updateRestoreCanvas(false,false,false,now+=0.016);
    assert(tool.sweep.order.empty());
    size_t covered=0;
    for (unsigned z=0;z<side;++z) for (unsigned x=0;x<side;++x) {
        bool swept=false;
        for (const auto& point:path) {
            const double ox=(x+0.5)*0.25-point.x,oz=(z+0.5)*0.25-point.z;
            swept|=ox*ox+oz*oz<256;
        }
        const unsigned i=z*side+x;
        assert(wideCells[i].depth[0]==(i==edited ? 2 : swept ? 0 : 1));
        covered+=swept;
    }
    assert(writes==covered+1 && ledger==(wideCells.size()-covered)*0.0625+0.125);
    tool.centre=path[0];tool.updateRestoreCanvas(true,true,false,now+=0.1);
    tool.centre=path[4];tool.updateRestoreCanvas(true,false,false,now+=0.1);
    assert(!tool.sweep.order.empty());
    ++key; tool.Tick();
    assert(tool.sweep.order.empty() && !tool.targetSession);
    std::cout<<"Large restore sweep: "<<covered<<" distinct columns, clipped edge, ledger, cold hover, drain and site reset passed.\n";
}
void testCompact() {
    using namespace fixture;
    constexpr int middle=16*32+16;
    for (bool nativeTallies:{false,true}) {
        Earthworks tool;
        reset(tool);
        tool.mode=compactMode;
        tool.centre={4.125,0,4.125};
        tool.radius=1;
        tool.rate=std::nan(""); tool.tonnes=tool.maxTonnes=0;
        assert(tool.allSelected() && !tool.usesDensity());
        double totals[]={12,4};
        field(build.tally,uintptr_t(totals));
        field(build.tally+8,uintptr_t(totals+2));
        materialTallies=nativeTallies?totals:nullptr;
        Cell loose{};
        const float bed=2.5f;
        std::memcpy(loose.geometry,&bed,sizeof bed);
        for (int i=4;i<12;++i) loose.geometry[i]=static_cast<unsigned char>(10+i);
        loose.depth[0]=2; loose.depth[1]=0.5f;
        loose.material[0]=0xa0; loose.material[1]=0xe1;
        Cell packed=loose;
        packed.geometry[8]=packed.geometry[9]=0xff;
        cells[middle]=cells[middle+4]=cells[middle+3+3*32]=loose;
        cells[middle+1]=loose;
        cells[middle+1].material[1]=0xa0; // Gravel above gravel.
        cells[middle+2]=packed;
        cells[middle-1].depth[1]=1; // Invalid gap.
        field(build.networked,(unsigned char)1);
        field(build.local_player,3);
        field(build.guest,(unsigned char)1);
        tool.beginHold(); tool.flow(0.1); assert(writes==0);
        field(build.guest,(unsigned char)0);
        tool.beginHold(); tool.flow(0.1); assert(writes==0);
        field(build.local_player,0);
        tool.beginHold(); tool.flow(0.1);
        assert(writes==2 && tool.compacted==2 && tool.strokeMass==0);
        assert(!std::memcmp(&cells[middle],&packed,sizeof(Cell)));
        assert(cells[middle+1].geometry[8]==255 && cells[middle+1].material[1]==0xa0);
        assert(!std::memcmp(&cells[middle+4],&loose,sizeof(Cell))); // Exactly at radius.
        assert(!std::memcmp(&cells[middle+3+3*32],&loose,sizeof(Cell))); // Outside circle.
        tool.flow(0.1); assert(writes==2 && tool.compacted==2);
        tool.centre.x+=0.5;
        // Both the boundary cell and the diagonal cell are now inside the circle.
        tool.flow(0.1); assert(writes==4 && tool.compacted==4);
        assert(!std::memcmp(&cells[middle+4],&packed,sizeof(Cell)));
        assert(!std::memcmp(&cells[middle+3+3*32],&packed,sizeof(Cell)));
        assert(totals[0]==12 && totals[1]==4);
        tool.centre.x-=0.5;
        cells[middle]=cells[middle+1]=loose;
        cells[middle+1].material[1]=0xa0;
        assert(tool.pickMaterial(tool.centre) && !tool.compactAll && tool.material==0);
        tool.beginHold(); tool.flow(0.1);
        assert(writes==5 && tool.compacted==1 && cells[middle+1].geometry[8]==18);
        assert(!std::memcmp(&cells[middle],&packed,sizeof(Cell)));
        tool.beginHold(); tool.flow(0.1);
        assert(writes==5 && !tool.compacted && std::strstr(tool.note,"No matching"));
        cells[middle]=loose;
        stopAfter=writes;
        tool.flow(0.1);
        assert(tool.writeFailed && !tool.dragging && !std::memcmp(&cells[middle],&loose,sizeof(Cell)));
        materialTallies=nullptr;
    }
    std::puts("Compact: full packing, exact footprint, drag, material pick, preservation, guest and refused write passed.");
}
void testReplace() {
    using namespace fixture;
    for (bool nativeTallies : {false,true}) {
        Earthworks tool;
        reset(tool);
        double totals[2]={12,4};
        field(build.tally,uintptr_t(totals));
        field(build.tally+8,uintptr_t(totals+2));
        tool.mode=replaceMode;
        tool.tonnes=0;
        const int centre=16*32+16;
        Cell input{};
        input.depth[0]=2;
        input.depth[1]=0.5f;
        input.material[1]=0xa0; // exposed gravel with upper flag bits set
        cells[centre]=cells[0]=input;
        cells[centre+1]=input;
        cells[centre+1].material[1]=1; // buried gravel under sand
        const Cell covered=cells[centre+1];
        materialTallies=nativeTallies?totals:nullptr;
        tool.replacement=tool.material;
        tool.run();
        assert(writes==0);
        tool.replacement=0; // sand is site ID 1, not catalogue index 0
        field(build.guest,(unsigned char)1);
        tool.run();
        assert(writes==0);
        field(build.guest,(unsigned char)0);
        tool.pending=true;
        tool.Tick();
        Cell expected=input;
        expected.material[1]=0xa1;
        assert(writes==1 && !std::memcmp(&cells[centre],&expected,sizeof(Cell)));
        assert(!std::memcmp(&cells[0],&input,sizeof(Cell)) && !std::memcmp(&cells[centre+1],&covered,sizeof(Cell)));
        assert(totals[0]==12-0.03125 && totals[1]==4+0.03125);
        tool.run();
        assert(writes==1 && std::strstr(tool.note,"No matching"));
        materialTallies=nullptr;
    }
    std::puts("Replace: exposed layers, flags, volume tallies, radius, repeat stamp and guest guard passed.");
}
void testReplaceAll() {
    using namespace fixture;
    for (bool nativeTallies : {false,true}) {
        Earthworks tool;
        reset(tool);
        std::array<std::array<unsigned char,0x170>,3> registry{};
        const char* names[]={"gravel","sand","clay"};
        for (size_t i=0;i<registry.size();++i) {
            const uintptr_t view[]={uintptr_t(names[i]),std::strlen(names[i])};
            std::memcpy(registry[i].data(),view,sizeof view);
        }
        double totals[]={12,4,1};
        field(build.materials,uintptr_t(registry.data()));
        field(build.materials+8,uintptr_t(registry.data()+registry.size()));
        field(build.tally,uintptr_t(totals));
        field(build.tally+8,uintptr_t(totals+3));
        tool.mode=replaceMode; tool.replaceAll=true; tool.replacement=2; tool.tonnes=0;
        const int centre=16*32+16;
        Cell first{};
        first.depth[0]=2; first.depth[1]=0.5f; first.material[1]=0xa0;
        cells[centre]=cells[0]=first;
        Cell second=first; second.material[1]=0xc1; cells[centre+1]=second;
        Cell target=first; target.material[1]=0xe2; cells[centre+2]=target;
        materialTallies=nativeTallies ? totals : nullptr;
        field(build.guest,(unsigned char)1);
        tool.run(); assert(writes==0);
        field(build.guest,(unsigned char)0);
        tool.run();
        Cell expectedFirst=first; expectedFirst.material[1]=0xa2;
        Cell expectedSecond=second; expectedSecond.material[1]=0xc2;
        assert(writes==2 && !std::memcmp(&cells[centre],&expectedFirst,sizeof(Cell)));
        assert(!std::memcmp(&cells[centre+1],&expectedSecond,sizeof(Cell)));
        assert(!std::memcmp(&cells[centre+2],&target,sizeof(Cell)));
        assert(!std::memcmp(&cells[0],&first,sizeof(Cell)));
        assert(totals[0]==12-0.03125 && totals[1]==4-0.03125 && totals[2]==1+0.0625);
        tool.run(); assert(writes==2 && std::strstr(tool.note,"No matching"));
        materialTallies=nullptr;
    }
    std::puts("Replace All: mixed exposed materials, flags, buried layers, unchanged targets and both tally paths passed.");
}
void testMaterialPick() {
    using namespace fixture;
    Earthworks tool;
    reset(tool);
    double totals[]={12,4};
    field(build.tally,uintptr_t(totals));
    field(build.tally+8,uintptr_t(totals+2));
    const int centre=16*32+16;
    cells[centre].depth[0]=2;
    cells[centre].depth[1]=0.5f;
    cells[centre].material[1]=0xe1; // Sand has site ID 1 and catalogue index 0.
    const Cell original=cells[centre];
    tool.mode=replaceMode; tool.replaceAll=true;
    assert(tool.pickMaterial({4.1,0,4.1}) && tool.material==0 && !tool.replaceAll);
    tool.mode=2; tool.excavateAll=true;
    assert(tool.pickMaterial({4.1,0,4.1}) && !tool.excavateAll);
    assert(writes==0 && !std::memcmp(&cells[centre],&original,sizeof(Cell)));
    tool.mode=3; tool.material=1; // Only gravel has an available rain ledger entry.
    assert(!tool.pickMaterial({4.1,0,4.1}) && tool.material==1);
    tool.mode=0;
    cells[centre].material[1]=31;
    assert(!tool.pickMaterial({4.1,0,4.1}) && tool.material==1);
    cells[centre]={};
    assert(!tool.pickMaterial({4.1,0,4.1}) && !tool.pickMaterial({8,0,4.1}));
    assert(writes==0);
    std::puts("Ground material picking: site IDs, surface flags, All selection, rain limits, unknown materials and read-only behavior passed.");
}
static void excavateLayers() {
    using namespace fixture;
    for (bool native:{false,true}) {
        Earthworks tool;
        reset(tool);
        double totals[2]={10,20};
        field(build.tally,uintptr_t(totals));
        field(build.tally+8,uintptr_t(totals+2));
        materialTallies=native?totals:nullptr;
        const int centre=16*32+16;
        Cell& a=cells[centre];
        a.depth[0]=a.depth[1]=1;
        a.material[0]=0x80; // gravel under sand
        a.material[1]=0x41;
        Cell& b=cells[centre+1];
        b.depth[0]=1; b.material[0]=0x80;
        const Cell outside=cells[0]=a;
        tool.mode=2;
        tool.tonnes=100;
        tool.run(); // selected gravel cannot dig through sand
        assert(writes==1 && a.depth[0]==1 && a.depth[1]==1 && b.depth[0]==0);
        assert(totals[0]==10-0.0625 && totals[1]==20);
        b.depth[0]=1; b.material[0]=0x80;
        totals[0]=10;
        tool.excavateAll=true;
        tool.tonnes=0.22;
        tool.run();
        assert(a.depth[1]==0 && a.material[1]==0 && a.depth[0]>0 && a.depth[0]<1);
        assert(a.material[0]==0x80 && b.depth[0]>0 && b.depth[0]<1);
        const double removed=earth::mass((2.0-a.depth[0]-b.depth[0])*0.0625,1800)+0.1;
        assert(removed<=tool.tonnes && tool.tonnes-removed<1e-7);
        assert(std::abs(earth::mass(10-totals[0],1800)+earth::mass(20-totals[1],1600)-removed)<1e-10);
        tool.tonnes=100;
        tool.run();
        assert(a.depth[0]==0 && b.depth[0]==0 && totals[0]==10-0.125 && totals[1]==20-0.0625);
        assert(!std::memcmp(&cells[0],&outside,sizeof(Cell)));
        int prev=writes;
        tool.run();
        assert(writes==prev && std::strstr(tool.note,"Removed 0"));
        materialTallies=nullptr;
    }
    std::puts("Capped excavation: selected surface, mixed-density layers, partial and exhausted footprints, native and manual tallies passed.");
}

static void testRainControls() {
    using namespace fixture;
    Earthworks tool;
    assert(tool.maxTonnes==-1 && tool.tonnes==10);
    for (bool mixed:{false,true}) {
        reset(tool);
        double emittedLedger[2]{};
        field(build.emitted_ledger,uintptr_t(emittedLedger));
        field(build.emitted_ledger+8,uintptr_t(emittedLedger+2));
        tool.mode=3; tool.mix=mixed; tool.secondary=0; tool.maxTonnes=-1;
        tool.tonnes=0.001; tool.radius=1; tool.rate=50; tool.dragging=true; capacity=100000;
        for (int frame=0;frame<60;++frame) tool.shower(1.0/60);
        assert(tool.dragging && accepted>0 && tool.strokeMass>10 && !writes);
        const int before=accepted;
        tool.rate=0.001;
        tool.stopStroke(false); tool.dragging=true;
        for (int frame=0;frame<300;++frame) tool.shower(1.0/60);
        assert(tool.dragging && accepted>before && accepted-before<=3);
        for (double invalid:{0.0,-2.0,std::nan(""),double(INFINITY)}) {
            tool.maxTonnes=invalid; tool.dragging=true;
            const int count=accepted;
            tool.shower(0.1);
            assert(!tool.dragging && accepted==count);
        }
        tool.maxTonnes=-1;
        for (double invalid:{0.0,-1.0,std::nan(""),double(INFINITY)}) {
            tool.rate=invalid; tool.dragging=true;
            const int count=accepted;
            tool.shower(0.1);
            assert(!tool.dragging && accepted==count);
        }
    }
    earth::RainStroke rain;
    assert(rain.due(0.1,1e308,-1,1800)==earth::maxRainGrainsPerFrame && std::isfinite(rain.fraction));
    assert(rain.due(0.1,50,200000,1800)>128);
    std::puts("Rain: infinite hold default, mixed and single streams, typed rates and invalid input guards passed.");
}

static void testHeldTerrain() {
    using namespace fixture;
    for (int mode:{0,1,2}) for (bool native:{false,true}) {
        Earthworks tool;
        reset(tool); gameTally=native;
        tool.mode=mode; tool.radius=1; tool.rate=0.18; tool.maxTonnes=-1;
        if (mode==2) { for (auto& cell:cells) cell.depth[0]=1; ledger=64; }
        const double initial=volume();
        tool.beginHold();
        for (int frame=0;frame<60;++frame) tool.flow(1.0/60);
        const double moved=earth::mass(std::abs(volume()-initial),1800);
        assert(tool.dragging && writes>60 && std::abs(moved-0.18)<1e-5);
        assert(std::abs(tool.strokeMass-moved)<1e-5 && std::abs(ledger-volume())<1e-6);
        tool.beginHold(); tool.maxTonnes=0.225;
        const double before=volume();
        for (int frame=0;frame<240;++frame) tool.flow(1.0/60);
        const double capped=earth::mass(std::abs(volume()-before),1800);
        if (tool.dragging || std::abs(capped-0.225)>=1e-5 || tool.strokeMass>0.225+1e-7)
            std::fprintf(stderr,"Hold cap: mode %d, native %d, moved %.12g, counted %.12g, credit %.12g, active %d, %s\n",
                mode,native,capped,tool.strokeMass,tool.credit,tool.dragging,tool.note);
        assert(!tool.dragging && std::abs(capped-0.225)<1e-5 && tool.strokeMass<=0.225+1e-7);
        const int stopped=writes;
        tool.flow(0.1); assert(writes==stopped);
        tool.beginHold(); tool.flow(0.1);
        assert(writes>stopped && tool.strokeMass<0.019);
        tool.leaveAim(true);
        const int lost=writes;
        tool.flow(0.1); assert(writes==lost && tool.credit==0 && tool.sweep.order.empty());
    }
    for (int mode:{4,replaceMode}) {
        Earthworks tool;
        reset(tool);
        double tallies[2]={64,0};
        field(build.tally,uintptr_t(tallies)); field(build.tally+8,uintptr_t(tallies+2));
        for (auto& cell:cells) cell.depth[0]=1;
        Cell base[1024]{};
        field(build.ground+0xe8,uintptr_t(base));field(build.ground+0xf0,uintptr_t(base+1024));
        tool.mode=mode;tool.replacement=0;tool.rate=std::nan("");tool.maxTonnes=0;
        tool.beginHold();tool.flow(0.001,0);
        assert(writes>2 && tool.dragging && tool.strokeMass==0 && !tool.usesDensity());
        const int first=writes;
        assert(tallies[0]<64 && tallies[1]==(mode==replaceMode ? 64-tallies[0] : 0));
        cells[16*32+16].depth[0]=2;cells[16*32+16].material[0]=0;
        tool.flow(0.001,1);
        assert(writes>first && tool.strokeMass==0);
        const int before=writes;
        tool.leaveAim(false);
        tool.flow(0.1,1.1);
        assert(writes==before && tool.sweep.order.empty());
    }
    for (double invalid:{0.0,-2.0,std::nan(""),double(INFINITY)}) {
        Earthworks tool;
        reset(tool);tool.rate=invalid;tool.beginHold();tool.flow(0.1);
        assert(!writes && !tool.dragging);
        reset(tool);tool.maxTonnes=invalid;tool.beginHold();tool.flow(0.1);
        assert(!writes && !tool.dragging);
    }
    {
        Earthworks tool;
        reset(tool);stopAfter=1;tool.beginHold();tool.flow(0.1);
        assert(tool.writeFailed && !tool.dragging && writes==1);
        tool.flow(0.1);assert(writes==1);
    }
    std::puts("Held brushes: stationary flow, mass rates, limits, fresh holds, unrestricted Restore/Replace, ledgers and focus cancellation passed.");
}

static void testAreaFlowAndRaisedCaps() {
    using namespace fixture;
    for (int mode:{0,1,2}) for (float radius:{1.f,2.f,3.f}) {
        Earthworks tool;
        reset(tool);tool.mode=mode;tool.radius=radius;tool.rate=0.18;tool.maxTonnes=-1;
        if (mode==2) { for (auto& cell:cells) cell.depth[0]=1; ledger=64; }
        const double before=volume();
        tool.beginHold();
        for (int i=0;i<60;++i) tool.flow(1.0/60);
        const double moved=earth::mass(std::abs(volume()-before),1800);
        assert(std::abs(moved/(radius*radius)-0.18)<1e-5);
        assert(std::abs(tool.strokeMass-moved)<1e-5);
    }
    for (bool mixed:{false,true}) for (float radius:{1.f,2.f}) {
        Earthworks tool;
        reset(tool);tool.mode=3;tool.mix=mixed;tool.secondary=0;
        tool.radius=radius;tool.rate=0.5;tool.maxTonnes=-1;
        double emitted[2]{};
        field(build.emitted_ledger,uintptr_t(emitted));field(build.emitted_ledger+8,uintptr_t(emitted+2));
        tool.beginHold();
        for (int i=0;i<60;++i) tool.flow(1.0/60);
        assert(tool.dragging && accepted>0);
        assert(std::abs(tool.strokeMass/(radius*radius)-0.5)<0.003);
    }
    for (bool mixed:{false,true}) {
        Earthworks tool;
        reset(tool);tool.mode=3;tool.mix=mixed;tool.secondary=0;
        tool.radius=1;tool.rate=1e9;tool.maxTonnes=-1;capacity=40000;
        double emitted[2]{};
        field(build.emitted_ledger,uintptr_t(emitted));field(build.emitted_ledger+8,uintptr_t(emitted+2));
        tool.beginHold();tool.flow(0.1);
        assert(accepted==earth::maxRainGrainsPerFrame && tool.dragging);
        assert(std::strstr(tool.note,"DirtyTools frame budget"));
        capacity=accepted+20;tool.flow(0.1);
        assert(accepted==earth::maxRainGrainsPerFrame+20 && !tool.dragging);
        assert(std::strstr(tool.note,"Game emission refused"));
    }
    for (int mode:{0,1}) {
        Earthworks tool;
        reset(tool);tool.mode=mode;tool.tonnes=200;tool.run();
        assert(writes>0 && std::abs(earth::mass(volume(),1800)-200)<0.001);
        float tallest=0;
        for (const auto& cell:cells) tallest=std::max(tallest,cell.depth[0]);
        assert(tallest>8 && tallest<256);
    }
    std::puts("Area density: radius-one baseline, squared-radius flow, mixed rain, higher rain and terrain limits, and game refusal passed.");
}

static void testShapingBrushes() {
    using namespace fixture;
    const int middle=16*32+16;
    for (bool native:{false,true}) {
        Earthworks tool;
        reset(tool);tool.mode=flattenMode;tool.material=0;tool.radius=1;tool.rate=2;tool.maxTonnes=-1;
        for (auto& c:cells) c.depth[0]=2;
        cells[middle].depth[0]=3;cells[middle+1].depth[0]=1;
        cells[middle].material[0]=0xa0;
        cells[0].depth[0]=7;
        double totals[]={volume(),0};
        field(build.tally,uintptr_t(totals));field(build.tally+8,uintptr_t(totals+2));
        materialTallies=native ? totals : nullptr;
        tool.centre.y=2;tool.beginHold();
        tool.flow(0.05);
        assert(writes && tool.strokeMass>0.09999 && tool.strokeMass<=0.1);
        assert(surface(cells[middle])>2 && surface(cells[middle+1])<2);
        tool.centre.y=8; // A rising or falling hit point must not change this hold's plane.
        for (int i=0;i<120;++i) tool.flow(1.0/60);
        assert(std::abs(surface(cells[middle])-2)<1e-6 && std::abs(surface(cells[middle+1])-2)<1e-6);
        assert(cells[middle].material[0]==0xa0 && cells[middle+1].material[1]==1 && cells[0].depth[0]==7);
        assert(std::abs(tool.strokeMass-0.2125)<1e-6);
        assert(std::abs(totals[0]+totals[1]-volume())<1e-6);
        materialTallies=nullptr;
    }
    for (bool native:{false,true}) for (int selection:{-1,0,1}) {
        Earthworks tool;
        reset(tool);tool.mode=gradeMode;tool.gradeArea=selection;tool.material=0;
        tool.radius=1;tool.rate=100;tool.maxTonnes=-1;
        plant(0,3,4);plant(1,6,4);
        assert(earth::grades::available()==3 && earth::grades::closest(4,4)==0 && earth::grades::closest(7,4)==1);
        for (auto& cell:cells) cell.depth[0]=2.5f;
        double totals[]={volume(),0};
        field(build.tally,uintptr_t(totals));field(build.tally+8,uintptr_t(totals+2));
        materialTallies=native ? totals : nullptr;
        tool.beginHold();
        for (int i=0;i<60;++i) tool.flow(1.0/60);
        assert(tool.activeGrade==(selection<0 ? 0 : selection));
        for (int z=0;z<32;++z) for (int x=0;x<32;++x) {
            const double px=(x+0.5)*0.25,pz=(z+0.5)*0.25;
            double expected=2.5;
            if (std::hypot(px-4,pz-4)<1) assert(earth::grades::height(tool.activeGrade,px,pz,expected));
            assert(std::abs(surface(cells[z*32+x])-expected)<1e-6);
        }
        assert(std::abs(totals[0]+totals[1]-volume())<1e-6);
        const int before=writes;
        gradeValid=false;tool.flow(0.1);assert(writes==before);
        gradeValid=true;sticks[tool.activeGrade].clear();
        field(build.grade_sticks+tool.activeGrade*32,uintptr_t(0));
        field(build.grade_sticks+tool.activeGrade*32+8,uintptr_t(0));
        if (selection>=0) { tool.flow(0.1);assert(writes==before); }
        materialTallies=nullptr;
    }
    {
        Earthworks tool;
        reset(tool);tool.mode=gradeMode;tool.beginHold();tool.flow(0.1);
        assert(!writes && !earth::grades::available() && earth::grades::closest(4,4)==-1);
        plant(0,4,4);build.grade_surface.rva=0;tool.flow(0.1);assert(!writes && !earth::grades::available());
        build.grade_surface.rva=1;
        field(build.grade_sticks+8,uintptr_t(sticks[0].data())+25);
        assert(!earth::grades::available());
    }
    for (int mode:{flattenMode,gradeMode}) {
        Earthworks tool;
        reset(tool);tool.mode=mode;tool.radius=1;tool.material=1;tool.rate=1;
        plant(0,4,4);tool.centre.y=2;tool.maxTonnes=0.025;
        tool.beginHold();for (int i=0;i<60 && tool.dragging;++i) tool.flow(1.0/60);
        if (tool.dragging || tool.strokeMass>0.025 || tool.strokeMass<=0.02499)
            std::fprintf(stderr,"shape cap mode=%d mass=%.12g credit=%.12g note=%s\n",mode,tool.strokeMass,tool.credit,tool.note);
        assert(!tool.dragging && tool.strokeMass<=0.025 && tool.strokeMass>0.02499);
        const int before=writes;tool.flow(0.1);assert(writes==before);
        tool.beginHold();tool.flow(0.01);assert(writes>before && tool.strokeMass<=0.01);
        tool.leaveAim(true);tool.flow(0.1);assert(!tool.dragging);
    }
    // Preserve unsupported layers, a full four-layer column and the base height.
    earth::shape::Densities densities{};densities[0]=1800;densities[1]=1600;
    Cell original{},after{};float base=1;
    std::memcpy(original.geometry,&base,4);original.depth[0]=2;original.material[0]=31;
    assert(!earth::shape::level(original,after,0,1,10,0.0625,densities));
    assert(!std::memcmp(&original,&after,sizeof original));
    original.material[0]=0;
    earth::shape::level(original,after,-10,1,10,0.0625,densities);
    assert(earth::top(after)==-1 && surface(after)==1 && !std::memcmp(original.geometry,after.geometry,12));
    for (int i=0;i<4;++i) { original.depth[i]=1;original.material[i]=0; }
    assert(!earth::shape::level(original,after,20,1,10,0.0625,densities));
    assert(earth::shape::level(original,after,1.5,1,10,0.0625,densities)>0);
    assert(std::abs(surface(after)-1.5)<1e-6 && after.depth[0]==0.5f && after.depth[1]==0);
    std::puts("Flatten and Grade: fixed hold plane, live slopes/colors/closest, cuts and fills, mass caps, native/manual tallies and invalid surfaces passed.");
}

static void testSpreadBrush() {
    using namespace fixture;
    const int middle=16*32+16;
    const auto moment=[]() {
        double result=0;
        for (int z=0;z<32;++z) for (int x=0;x<32;++x) {
            const double r2=std::pow((x+0.5)*0.25-4,2)+std::pow((z+0.5)*0.25-4,2);
            for (float depth:cells[z*32+x].depth) result+=depth*r2;
        }
        return result;
    };
    for (bool native:{false,true}) for (bool all:{false,true}) {
        Earthworks tool;
        reset(tool);tool.mode=spreadMode;tool.spreadAll=all;tool.material=1;
        tool.radius=2;tool.rate=0.02;tool.maxTonnes=-1;
        for (int z=13;z<19;++z) for (int x=13;x<19;++x) {
            cells[z*32+x].depth[0]=2;cells[z*32+x].material[0]=0xa0;
        }
        cells[middle].depth[1]=0.5f;cells[middle].material[1]=0xc1;
        const double beforeVolume=volume(),beforeMoment=moment();
        double totals[]={beforeVolume-0.03125,0.03125};
        field(build.tally,uintptr_t(totals));field(build.tally+8,uintptr_t(totals+2));
        materialTallies=native ? totals : nullptr;
        const double a=totals[0],b=totals[1];
        tool.beginHold();
        for (int frame=0;frame<60;++frame) {
            const double oldMoment=moment();tool.flow(1.0/60);
            assert(!tool.writeFailed && moment()>=oldMoment-1e-8);
        }
        assert(writes && moment()>beforeMoment && std::abs(volume()-beforeVolume)<1e-10);
        assert(std::abs(totals[0]-a)<1e-10 && std::abs(totals[1]-b)<1e-10);
        assert(tool.strokeMass>0.0799 && tool.strokeMass<=0.08 && cells[0].depth[0]==0);
        if (!all) assert(cells[middle].material[1]==0xc1 && cells[middle].depth[1]==0.5f);
        materialTallies=nullptr;
    }
    // A rejected source write must undo the destination and its native tally.
    for (bool native:{false,true}) {
        Earthworks tool;
        reset(tool);tool.mode=spreadMode;tool.spreadAll=true;tool.radius=1;
        cells[middle].depth[0]=2;
        std::array<Cell,1024> saved{};std::copy(std::begin(cells),std::end(cells),saved.begin());
        double totals[]={volume(),0};
        field(build.tally,uintptr_t(totals));field(build.tally+8,uintptr_t(totals+2));
        materialTallies=native ? totals : nullptr;
        rejectColumn=middle;rejectOnce=true;
        tool.beginHold();tool.flow(0.1);
        assert(tool.writeFailed && !tool.dragging && tool.strokeMass==0);
        assert(!std::memcmp(cells,saved.data(),sizeof cells) && std::abs(totals[0]-0.125)<1e-12 && totals[1]==0);
        materialTallies=nullptr;
    }
    {
        Earthworks tool;
        reset(tool);tool.mode=spreadMode;tool.spreadAll=true;tool.radius=1;tool.maxTonnes=0.025;
        cells[middle].depth[0]=2;
        tool.beginHold();for (int i=0;i<60 && tool.dragging;++i) tool.flow(1.0/60);
        assert(!tool.dragging && tool.strokeMass<=0.025 && tool.strokeMass>0.02499);
        assert(std::abs(volume()-0.125)<1e-12);
        const int before=writes;tool.leaveAim(true);tool.flow(0.1);assert(writes==before);
        tool.spreadAll=true;assert(tool.pickMaterial({4.1,0,4.1}) && !tool.spreadAll);
    }
    // A whole block with upper spans stays unchanged for these brushes.
    for (int mode:{spreadMode,flattenMode,gradeMode,compactMode}) {
        Earthworks tool;
        reset(tool);tool.mode=mode;tool.radius=1;tool.centre.y=2;
        cells[middle].depth[0]=3;plant(0,4,4);
        uintptr_t spans[3]={1,2,2};field(build.ground+0x1f8,uintptr_t(spans));
        tool.beginHold();tool.flow(0.1);assert(!writes && cells[middle].depth[0]==3);
    }
    std::puts("Spread: outward motion, All/one material, exact volume, flags, native/manual tallies and refused-write rollback passed.");
}

// Synthetic save with a single uncompressed DEFLATE block. No player data.
void testLastSave() {
    using namespace fixture;
    Earthworks tool;
    reset(tool);
    tool.mode=4; tool.soloRestore=true;
    tool.radius=1;
    build.recipe_block.rva=1;
    BlockCells base{};
    const auto address=uintptr_t(base.data());
    field(build.ground+0xe8,address);
    field(build.ground+0xf0,address+sizeof base);
    field(build.ground+0xf8,address+sizeof base);
    assert(earth::originalTerrain.capture(tool.targetSession,sizeof base));
    const unsigned aimed=16*32+16;
    cells[aimed].depth[0]=base[aimed].depth[0]=4;
    const auto path=std::wstring(L"build\\restore-")+std::to_wstring(GetCurrentProcessId())+L".save";
    using State=earth::SavedGround::State;
    uint64_t now=1000;
    auto refresh=[&]() { tool.saved.update(path,"sample.toml",{32,32,0,0},now); };
    refresh();
    assert(tool.saved.status()==State::Waiting);
    now+=500;
    refresh();
    assert(tool.saved.status()==State::NewSite);
    tool.run();
    assert(!cells[aimed].depth[0] && writes==1); // A mutable base would do nothing.
    auto write=[&](float height,int damage=0) {
        std::vector<uint8_t> data(64+109);
        auto put=[&](size_t pos,uint32_t n){memcpy(data.data()+pos,&n,4);};
        auto append=[&](uint32_t n){size_t pos=data.size();data.resize(pos+4);put(pos,n);};
        memcpy(data.data(),"DIGSAVEG",8); put(8,41); put(20,11);
        memcpy(data.data()+24,"sample.toml",11);
        memcpy(data.data()+64,"DIGOVRLY",8); put(72,36); put(76,32);
        put(80,0x3e800000); put(64+93,32); put(64+105,1);
        data.insert(data.end(),{6,'g','r','a','v','e','l'});
        append(1); append(0); append(0);
        data.insert(data.end(),{1,0,0});
        append(32768+11);append(32768);
        data.insert(data.end(),{0x78,1,1,0,128,255,127});
        BlockCells target{};
        target[aimed].depth[0]=height;
        const auto bytes=reinterpret_cast<const uint8_t*>(target.data());
        uint32_t a=1,b=0;
        for(size_t i=0;i<sizeof target;i++){a=(a+bytes[i])%65521;b=(b+a)%65521;}
        data.insert(data.end(),bytes,bytes+sizeof target);
        append(_byteswap_ulong((b<<16)|a)^(damage==1));
        put(60,uint32_t(data.size()-64));
        if(damage==2) data.resize(data.size()-32);
        data.resize(data.size()+size_t(height)); // distinguish even coarse file times
        std::ofstream out(path.c_str(),std::ios::binary);
        out.write(reinterpret_cast<const char*>(data.data()),data.size());
        assert(out.good());
    };
    write(1);refresh();
    assert(tool.saved.status()==State::Ready);
    tool.run();
    assert(cells[aimed].depth[0]==1 && writes==2);
    // The game's rename-to-backup is visible before the new file arrives.
    const auto backup=path+L".backup";
    assert(MoveFileW(path.c_str(),backup.c_str()));
    now+=1000;
    refresh();tool.run();
    assert(writes==2 && !strcmp(tool.sourceLabel(),"Waiting for save"));
    assert(DeleteFileW(backup.c_str()));
    write(3);refresh();
    tool.run();
    assert(cells[aimed].depth[0]==3 && writes==3);
    write(5,1);refresh();tool.run();
    assert(writes==3 && cells[aimed].depth[0]==3);
    write(6,2);refresh();tool.run();
    assert(tool.saved.status()==State::Invalid && writes==3);
    assert(DeleteFileW(path.c_str()));
    refresh();tool.run();
    assert(tool.saved.status()==State::Waiting && writes==3);
    earth::originalTerrain.clear();
    std::puts("Last save: new slot, mutable base, replacement, corrupt stream, truncation and missing file passed.");
}


int main(int argc, char** argv) {
    testLastSave();
    testShapingBrushes();
    testSpreadBrush();
    testHeldTerrain();
    testAreaFlowAndRaisedCaps();
    testRainControls();
    testCompact();
    testReplace();
    testReplaceAll();
    testMaterialPick();
    testFastRestore();
    testLargeRestoreSweep();
    testRestorePreviewBudget();
    testRestoreBlockEviction();
    excavateLayers();
    replayAlreadyDug();
    replaySiteRain<0x178>();
    replaySiteRain<0x170>();
    using namespace fixture;
    Earthworks tool;
    for(bool selfAccounting:{false,true}) {
        reset(tool);gameTally=selfAccounting;
        tool.run();
        assert(writes>0 && std::abs(ledger-1)<1e-5 && std::abs(volume()-ledger)<1e-7);
        assert(!cells[0].depth[0] && cells[16*32+16].depth[0]>cells[16*32+20].depth[0]);
        tool.mode=2;tool.tonnes=0.9;tool.run();
        assert(std::abs(volume()-0.5)<1e-5 && std::abs(volume()-ledger)<1e-7);
        tool.tonnes=15;tool.run();
        assert(volume()==0 && std::abs(ledger)<1e-7);
        const int prev=writes;tool.run();assert(writes==prev);
    }
    reset(tool);tool.mode=1;tool.centre.x=0;tool.run();
    assert(writes && std::abs(volume()-1)<1e-5);
    reset(tool);field(build.guest,(unsigned char)1);tool.run();assert(!writes);
    reset(tool);tool.tonnes=std::nan("");tool.run();assert(!writes);
    reset(tool);tool.tonnes=1e12;tool.run();assert(!writes);
    reset(tool);stopAfter=4;tool.run();
    assert(writes==4 && std::abs(volume()-ledger)<1e-7 && std::strstr(tool.note,"Stopped"));
    reset(tool);tool.pending=true;++key;tool.Tick();assert(!writes && !tool.targetSession);
    reset(tool);field(64+0x9C,63u);tool.run();assert(!writes);
    reset(tool);
    for(auto& c:cells)for(int i=0;i<4;++i){c.depth[i]=1;c.material[i]=3;}
    tool.run();assert(!writes);
    reset(tool);tool.mode=3;tool.dragging=true;tool.maxTonnes=0.1;tool.rate=1;
    for(int i=0;i<60 && tool.dragging;++i)tool.shower(1.0/60);
    assert(accepted==44 && !tool.dragging && !writes && ledger==0);
    assert(std::abs(earth::mass(grainLedger,1800)-0.099)<1e-6);
    reset(tool);tool.mode=3;tool.dragging=true;capacity=3;tool.shower(2);
    assert(!tool.dragging && accepted==3 && tool.rain.emitted==3);
    reset(tool);tool.mode=3;field(build.guest,(unsigned char)1);tool.shower(0.1);assert(!accepted);
    reset(tool);build.full_dirtytools=false;
    tool.run();assert(!writes);
    tool.mode=3;tool.shower(0.1);assert(!accepted);
    reset(tool);tool.mode=3;tool.centre={0,0,0};tool.shower(0.1);assert(accepted>0);
    reset(tool);field(0x1D110,uintptr_t(&grainLedger));tool.shower(0.1);assert(!accepted);
    reset(tool);tool.maxTonnes=0.0001;tool.shower(0.1);assert(!accepted);
    reset(tool);tool.mode=3;tool.mix=true;tool.share=25;tool.secondary=0;tool.dragging=true;
    double emittedLedger[2]{};
    field(0x1D108,uintptr_t(emittedLedger));field(0x1D110,uintptr_t(emittedLedger+2));
    tool.maxTonnes=0.22;
    for(int invalid:{-1,0,100,150}) {
        tool.share=invalid; tool.dragging=true;
        tool.shower(0.1);
        assert(!tool.dragging && !accepted && !tool.rain.emitted);
    }
    tool.share=25; tool.dragging=true;
    for(int i=0;i<300 && tool.dragging;++i) tool.shower(1.0/120);
    assert(!tool.dragging && accepted>90 && std::abs(sandCount-accepted*0.25)<=0.5);
    assert(tool.strokeMass<=tool.maxTonnes && tool.maxTonnes-tool.strokeMass<0.00226);
    assert(std::abs(tool.strokeMass-earth::grainVolume*(sandCount*1.6+(accepted-sandCount)*1.8))<1e-9);
    // Restore from the engine's base array after an edit made outside the brush.
    for(bool autoLedger:{false,true}) {
        reset(tool);gameTally=autoLedger;tool.mode=4;
        Cell original[1024]{};
        for(auto& c:original){c.depth[0]=1.5f;c.geometry[0]=3;}
        for(auto& c:cells)c.depth[0]=2;
        field(64+0xe8,uintptr_t(original));field(64+0xf0,uintptr_t(original+1024));
        const double initialVolume=volume();ledger=initialVolume;tool.run();
        assert(writes>0 && std::memcmp(&cells[16*32+16],&original[0],sizeof(Cell))==0);
        assert(cells[0].depth[0]==2 && std::abs(volume()-ledger)<1e-7);
        int first=writes;tool.run();assert(writes==first);
    }
    // Hover then stamp a footprint with a rise, a cut, a layer-only
    // change and a fourth change just outside the footprint.
    reset(tool);tool.mode=4;
    Cell reference[1024]{};
    const int centre=16*32+16;
    reference[centre].depth[0]=2;
    cells[centre+1].depth[0]=3;
    reference[centre+2].geometry[4]=7;
    reference[0].depth[0]=5;
    field(64+0xe8,uintptr_t(reference));field(64+0xf0,uintptr_t(reference+1024));
    RestorePreview ghost;
    field(64+0xf0,uintptr_t(reference+1024)+1);
    tool.run(&ghost,false);
    assert(!ghost.valid && ghost.columns.empty() && writes==0);
    tool.run();
    assert(writes==0 && ledger==0);
    field(64+0xf0,uintptr_t(reference+1024));
    tool.run(&ghost,false);
    assert(ghost.valid && ghost.columns.size()==3 && writes==0 && ledger==0);
    assert(ghost.columns[0].x==4 && ghost.columns[0].target==2 && ghost.columns[0].current==0);
    assert(ghost.columns[1].target==0 && ghost.columns[1].current==3);
    assert(ghost.columns[2].target==ghost.columns[2].current);
    auto& pointer=tool.restorePointer;
    pointer.cancel(true); // mouse held when leaving the toolbar
    assert(!pointer.stamp(true,false,false,tool.centre));
    assert(!pointer.stamp(false,false,false,tool.centre));
    // A physical press in the viewport with no ImGui click edge still commits.
    assert(tool.updateRestoreCanvas(true,false,false,1.0));
    assert(writes==3 && cells[0].depth[0]==0 && std::strstr(tool.lastRestore,"Restored 3"));
    assert(!tool.updateRestoreCanvas(true,true,false,1.01)); // delayed event, same press
    assert(std::strstr(tool.lastRestore,"rise 2.000 m, cut 3.000 m"));
    tool.run(&ghost,false);
    assert(ghost.valid && ghost.columns.empty() && writes==3 && std::strstr(tool.lastRestore,"Restored 3"));
    auto dragged=tool.centre; dragged.x+=0.25;
    assert(pointer.stamp(true,false,false,dragged));
    pointer.cancel(true); // focus loss
    assert(!pointer.stamp(true,false,false,dragged));
    assert(!pointer.stamp(false,false,false,dragged));
    assert(pointer.stamp(false,false,true,dragged)); // keyboard action, no mouse dependency
    assert(pointer.stamp(false,true,false,tool.centre)); // short click
    cells[centre].depth[0]=1; cells[centre+1].depth[0]=3;
    settlingColumn=centre; settlingReads=0;
    tool.applyRestore();
    assert(cells[centre].depth[0]==1.125f && cells[centre+1].depth[0]==0);
    assert(std::strstr(tool.lastRestore,"1/2") && std::strstr(tool.lastRestore,"1 changed"));
    settlingColumn=-1;
    stopAfter=writes;
    tool.applyRestore();
    assert(std::strstr(tool.lastRestore,"0/1") && std::strstr(tool.lastRestore,"verifying the edit"));
    stopAfter=-1;
    std::puts("Restore: preview to physical click, delayed input, keyboard, drag, focus loss, settling and rejected writes passed.");
    field(64+0xe8,uintptr_t(0));tool.run(&ghost,false);assert(!ghost.valid && ghost.columns.empty());
    earth::RainStroke slow{}, fast{};
    for(int i=0;i<30;++i)slow.emitted+=slow.due(1.0/30,1,20,1800);
    for(int i=0;i<120;++i)fast.emitted+=fast.due(1.0/120,1,20,1800);
    assert(slow.emitted==fast.emitted && fast.emitted==444);
    assert(slow.due(5,20,999,200)<=earth::maxRainGrainsPerFrame);
    for(double aspect:{1.0,16.0/9,21.0/9}) {
        const auto view=earth::View::camera({3,12,9},0.8f,-0.4f,65,1000*aspect,1000);
        for (double x:{0.0,300.0,810.0}) {
            const auto dir=view.ray(x,700);
            const auto eye=view.eye;
            float px=0,py=0;
            assert(view.project({eye.x+dir.x*8,eye.y+dir.y*8,eye.z+dir.z*8},px,py));
            assert(std::abs(px-x)<1e-3 && std::abs(py-700)<1e-3);
        }
    }
    std::cout<<"Earthworks brush integration checks passed.\n";
    if (argc == 2) replayGroundBlock(argv[1]);
}
