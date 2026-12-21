// Station drops. Imports and publication run only on the station service thread.
#include "../sdk/dirtydrops.h"
#include <array>
namespace drops {
namespace fs=std::filesystem;
constexpr size_t limit=32;
struct Record {
    DirtyDropReceipt receipt{sizeof(DirtyDropReceipt)};
    // Keep the original native owner and strings alive for all delivered instances.
    alignas(32) Vector<char> parsed[16]{};
    std::string title,series;
    uintptr_t definition=0;
    bool savedRevision=false;
};
std::map<std::string,Record> records;
std::atomic<bool> active{false};
// Only the game message thread publishes drops and refreshes controls.
bool controlsPending=false;
void refreshCabControls(uintptr_t base,void (*refresh)()) {
    if(!controlsPending || *reinterpret_cast<const uint8_t*>(base+site3::unsavedBindings))return;
    // Appending items leaves the native mod revision unchanged. Invalidate
    // only the controls list, then let Dirt Town apply defaults and player keys.
    *reinterpret_cast<uint64_t*>(base+site3::controlsRevision)=UINT64_MAX;
    refresh();
    controlsPending=false;
}
bool enabled(){return active.load();}
void report(Record& r,int state,const char* why) {
    r.receipt.state=state;
    strcpy_s(r.receipt.reason,why);
    Log("Vehicle drop %s / %s: %s",r.receipt.owner,r.receipt.id,why);
    if(logFile) fflush(logFile);
}
bool validId(const std::string& id) {
    return id.size()<=64 && !id.empty() && id[0]!='_' &&
           id.find_first_not_of("abcdefghijklmnopqrstuvwxyz0123456789_")==std::string::npos;
}
std::string field(const fs::path& manifest,const wchar_t* key) {
    wchar_t buffer[256]{};
    DWORD n=GetPrivateProfileStringW(L"Vehicle",key,L"",buffer,256,manifest.c_str());
    if(!n || n>=255) return {};
    for(DWORD i=0;i<n;++i) if(buffer[i]<32 || buffer[i]>126) return {};
    return fs::path(buffer).u8string();
}
bool number(const std::string& text,unsigned& value) {
    if(text.empty() || text.size()>9 || text.find_first_not_of("0123456789")!=std::string::npos) return false;
    value=static_cast<unsigned>(strtoul(text.c_str(),nullptr,10));
    return true;
}
bool plain(const fs::path& file) {
    const auto flags=GetFileAttributesW(file.c_str());
    return flags!=INVALID_FILE_ATTRIBUTES && !(flags&FILE_ATTRIBUTE_REPARSE_POINT);
}
// Format-2 folders only. No native plugins or extra directories in an import root.
bool content(const fs::path& root,std::vector<fs::path>* files=nullptr) {
    if(!plain(root) || !plain(root/"vehicle") || !fs::is_regular_file(root/"vehicle/mod.toml")) return false;
    if(files) {
        if(!plain(root/"ready.ini") || !fs::is_regular_file(root/"ready.ini") || fs::file_size(root/"ready.ini")>65536)
            return false;
        files->push_back(root/"ready.ini");
    }
    for(auto& entry:fs::directory_iterator(root))
        if(!plain(entry.path()) || (entry.path().filename()!="vehicle" && entry.path().filename()!="ready.ini")) return false;
    size_t count=0;
    uintmax_t bytes=0;
    for(auto& entry:fs::recursive_directory_iterator(root/"vehicle")) {
        if(!plain(entry.path()) || ++count>256) return false;
        if(entry.is_directory()) continue;
        if(!entry.is_regular_file() || entry.file_size()>128*1024*1024 ||
           (bytes+=entry.file_size())>256*1024*1024) return false;
        if(files) files->push_back(entry.path());
        const auto ext=entry.path().extension();
        if(ext!=".toml" && ext!=".mesh" && ext!=".jpg" && ext!=".png" &&
           ext!=".luau" && ext!=".coarse" && ext!=".wav") return false;
    }
    return true;
}
#include "saved_revisions.inl"
template<class T> struct Append {
    Vector<T>* dest;
    T* data=nullptr;
    size_t n=0;
    bool prepare(size_t max) {
        Vector<T> view{};
        if(!decodeRows(dest,max,view))return false;
        if(view.begin) n=view.end-view.begin;
        if(n>=max) return false;
        data=static_cast<T*>(allocate((n+1)*sizeof(T)));
        if(!data) return false;
        if(n) memcpy(data,dest->begin,n*sizeof(T));
        return true;
    }
    void publish() {
        // Native windows and placed instances can still reference the previous snapshot.
        encodeRows(dest,Vector<T>{data,data+n+1,data+n+1});
        data=nullptr;
    }
    ~Append(){if(data) release(data);}
};
void rebase(GameString& dst,const GameString& src) {
    if(src.data==src.small) dst.data=dst.small;
}
void load(Record& r,const fs::path& root,const std::string& id,BoardSpan& board,saved::Revision* revision) {
    auto reject=[&](const char* why){report(r,DIRTY_DROP_REJECTED,why);};
    auto manifest=root/"ready.ini";
    if(revision && !revision->replay) {
        if(!saved::inventory(root,id,revision->expected)) return reject("Cannot verify revision files");
    } else if(!revision && !content(root)) return reject("Expected one complete vehicle folder with format-2 content");
    auto owner=field(manifest,L"Owner");
    r.title=field(manifest,L"Title");
    unsigned price{};
    if(!identifier(owner.c_str()) || r.title.empty() || r.title.size()>80 ||
       !number(field(manifest,L"Price"),price) || !number(field(manifest,L"Revision"),r.receipt.revision) ||
       !r.receipt.revision) return reject("Invalid Owner, Title, Price or Revision");
    strcpy_s(r.receipt.owner,owner.c_str());
    auto suffix="_r"+std::to_string(r.receipt.revision);
    if(id.size()<=suffix.size() || id.compare(id.size()-suffix.size(),suffix.size(),suffix))
        return reject("Use a distinct persistent <name>_r<revision> item ID");
    r.series=id.substr(0,id.size()-suffix.size());
    for(const auto& pair:records) {
        const auto& other=pair.second;
        if(other.series==r.series && other.receipt.state==DIRTY_DROP_PUBLISHED &&
           owner!=other.receipt.owner) return reject("Revision series already belongs to another owner");
    }
    auto raw=reinterpret_cast<Vector<Offer>*(*)()>(image+stationLayout->catalogue)();
    Vector<Offer> view{};
    if(!decodeRows(raw,1024,view))return reject("Invalid catalogue bounds");
    auto table=&view;
    if(!validOffers(table) || findOffer(*table,id.c_str()) || listings.count(id) ||
       registered(board,id.c_str())) return reject("Unavailable catalogue or existing owner");
    auto registry=reinterpret_cast<char*(*)()>(image+stationLayout->items)();
    if(!registry) return reject("No active vehicle registry");
    Append<VehicleItem> items{reinterpret_cast<Vector<VehicleItem>*>(registry+stationLayout->itemsOffset)};
    // Same board vector and guard as game::ReadShopMembership.
    const bool current=stationLayout==&stationStaging3;
    const uintptr_t boardGuard=current?site3::boardGuard:stationLayout==&station45207?0x1f8b540:0x1f155c0;
    const uintptr_t boardRows=current?site3::boardRows:stationLayout==&station45207?0x1f8b560:0x1f155e0;
    const uintptr_t parseItems=current?site3::parseFolders:stationLayout==&station45207?0x41d7a0:0x3f1370;
    Append<BoardRow> rows{reinterpret_cast<Vector<BoardRow>*>(image+boardRows)};
    if(!*reinterpret_cast<volatile unsigned char*>(image+boardGuard) ||
       rows.dest->begin!=board.rows || !rows.prepare(1024) || rows.n!=board.count || !items.prepare(4096))
        return reject("Registry or board unavailable, changed or full");
    for(size_t i=0;i<items.n;i++) {
        auto& old=items.dest->begin[i];
        if(matches(old.id,id.c_str())) return reject("Existing native item ID");
        rebase(items.data[i].id,old.id);
        rebase(items.data[i].mod,old.mod);
        rebase(items.data[i].path,old.path);
    }
    auto folder=root.generic_u8string();
    GameString path{};
    path.data=folder.data(); path.length=path.capacity=folder.size();
    // Staging3 distinguishes local and Workshop roots and adds a vector before the items.
    struct Folder { GameString path; uint32_t source; };
    static_assert(sizeof(Folder)==40);
    Folder input{path,0};
    Vector<Folder> roots{&input,&input+1,&input+1};
    Vector<GameString> inputs{&path,&path+1,&path+1};
    auto parse=reinterpret_cast<void(*)(void*,const void*)>(image+parseItems);
    if(stationLayout->counted)reinterpret_cast<void(*)(void*,const Folder*,size_t)>(image+parseItems)(r.parsed,&input,1);
    else if(current)parse(r.parsed,&roots);else parse(r.parsed,&inputs);
    auto& result=r.parsed[current?2:1];
    auto& errors=r.parsed[current?3:2];
    Vector<VehicleItem> imported{};
    if((stationLayout->counted ? errors.end!=nullptr : errors.begin!=errors.end) ||
       !decodeRows(&result,1,imported) || !imported.begin || imported.end!=imported.begin+1)
        return reject("Native import requires exactly one valid item");
    const auto& incoming=*reinterpret_cast<VehicleItem*>(result.begin);
    if(!incoming.definition || !matches(incoming.id,id.c_str())) return reject("Definition missing or item ID differs from directory");
    if(current && (!incoming.mod.data || !incoming.mod.length || incoming.mod.length>32 ||
       id.size()>32 || id.front()<'a' || id.front()>'z'))return reject("Invalid mod or item ID");
    auto& next=items.data[items.n];
    next=incoming;
    rebase(next.id,incoming.id);
    rebase(next.mod,incoming.mod);
    rebase(next.path,incoming.path);
    rows.data[rows.n]={incoming.id.data,r.title.c_str(),"",0x100,0};
    Listing listing{owner,id,r.title,static_cast<float>(price),true};
    const bool free=freeProfile();
    if(current){
        listing.profileMod.assign(incoming.mod.data,incoming.mod.length);
        listing.appliedPrice=free?0.f:float(price);
    }
    auto inserted=listings.try_emplace(id,std::move(listing));
    if(!inserted.second) return reject("Listing already owned");
    // A failed archive, ID claim or shipment leaves the old rows intact.
    auto sell=[&] {return mergeOffer(table,inserted.first->second,free,false,true);};
    auto publish=[&] {return nativefamilies::aliases.publishProfile(id,owner,sell);};
    bool ok=false;
    try {ok=revision ? revision->publish(root,publish) : sell();}
    catch(...) {listings.erase(inserted.first); throw;}
    if(!ok) {
        listings.erase(inserted.first);
        return reject("Cannot retain revision, conflicting vehicle ID or station full");
    }
    r.savedRevision=revision!=nullptr;
    r.definition=incoming.definition;
    encodeRows(raw,view);
    items.publish();
    rows.publish();
    if(current)controlsPending=true;
    board={rows.dest->begin,rows.n+1};
    inserted.first->second.pending=false;
    if(revision) Log("Saved revision %s: %s",id.c_str(),revision->recovered ?
        "recovered original files from saved-revisions" : revision->replay ? "verified working files" : "stored original files");
    report(r,DIRTY_DROP_PUBLISHED,"Published definition, board, offer and shipment");
}
bool stillRegistered(const std::string& id) {
    auto it=records.find(id);
    if(it==records.end() || !it->second.definition) return true;
    auto items=profileItems();
    for(auto p=items.begin;p!=items.end;++p)
        if(matches(p->id,id.c_str()))return p->definition==it->second.definition;
    return false;
}
// Keep the first accepted files independent of inbox edits and deletions. The
// native importer resolves scripts and model paths relative to this permanent copy.
void admit(const fs::path& source,const fs::path& library,const std::string& id,BoardSpan& board) {
    auto& r=records.try_emplace(id).first->second;
    strcpy_s(r.receipt.id,id.c_str());
    const auto target=library/id;
    bool copied=false;
    try {
        saved::Revision revision(library,id);
        const bool current=stationLayout==&stationStaging3;
        if(current && (source==revision.archive || fs::exists(revision.archive))) {
            r.savedRevision=true;
            const auto original=revision.select(target);
            if(original.empty()) return report(r,DIRTY_DROP_REJECTED,"Missing or changed saved revision. Restore the original files before opening the site");
            return load(r,original,id,board,&revision);
        }
        if(source!=target) {
            if(!content(source)) return report(r,DIRTY_DROP_REJECTED,"Incomplete or unsupported drop folder");
            fs::create_directories(library);
            if(!plain(library) || fs::exists(target))
                return report(r,DIRTY_DROP_REJECTED,"Revision storage unavailable or already reserved");
            auto staging=library/("."+id+"."+std::to_string(GetCurrentProcessId())+"."+std::to_string(GetTickCount64()));
            fs::copy(source,staging,fs::copy_options::recursive);
            fs::rename(staging,target);
            copied=true;
        }
        load(r,target,id,board,current?&revision:nullptr);
    } catch(const std::exception&) {report(r,DIRTY_DROP_REJECTED,"Import failed, check complete package");}
    if(copied && r.receipt.state!=DIRTY_DROP_PUBLISHED) {
        std::error_code ec;
        fs::rename(target,library/(".rejected-"+id+"-"+std::to_string(GetTickCount64())),ec);
        if(ec) Log("Could not quarantine rejected vehicle %s",id.c_str());
    }
}
void scan(BoardSpan& board) {
    static ULONGLONG nextScan=0;
    if(GetTickCount64()<nextScan) return;
    nextScan=GetTickCount64()+1000;
    try {
        const auto home=settingsFile().parent_path();
        const auto library=home/"revisions";
        const bool current=stationLayout==&stationStaging3;
        const auto originals=home/"saved-revisions";
        for(const auto& root:std::array<fs::path,3>{originals,library,home/"drops"}) {
            const bool archive=root==originals;
            if(archive && !current) continue;
            if(!fs::exists(root)) continue;
            if(!plain(root) || !fs::is_directory(root)) {
                if(archive) {saved::state=saved::State::conflict; return;}
                continue;
            }
            std::vector<fs::path> paths;
            for(const auto& entry:fs::directory_iterator(root)) {
                if(!validId(entry.path().filename().u8string())) continue;
                // Even an incomplete archive reserves the accepted ID.
                if(!archive && (!plain(entry.path()) || !fs::is_regular_file(entry.path()/"ready.ini"))) continue;
                paths.push_back(entry.path());
            }
            std::sort(paths.begin(),paths.end());
            for(const auto& path:paths) {
                auto id=path.filename().u8string();
                std::lock_guard guard(registryLock);
                if(records.count(id)) continue;
                // Startup registration includes the game's cab binding pass.
                // Never import an inbox copy over a startup-owned definition.
                if((id=="lvsr_test_r1" || id=="xl_loader_r1" || id=="xl_loader_r2") && isProfileItem(id.c_str())) {
                    if(archive) {
                        if(saved::state!=saved::State::conflict) Log("Saved revision %s conflicts with a startup profile",id.c_str());
                        saved::state=saved::State::conflict;
                    }
                    continue;
                }
                if(records.size()>=limit) {
                    static bool warned=false;
                    if(!warned) Log("Drop limit reached, remaining packages deferred");
                    warned=true;
                    if(current && root!=home/"drops") saved::state=saved::State::conflict;
                    break;
                }
                game::Update();
                dirtyvehicles::World world;
                if(game::Session() && !dirtyvehicles::currentWorld(world)) return;
                admit(path,library,id,board);
                if(current && root!=home/"drops" && records.at(id).receipt.state!=DIRTY_DROP_PUBLISHED)
                    saved::state=saved::State::conflict;
            }
        }
        if(current && saved::state!=saved::State::conflict)
            saved::state=saved::State::ready;
    } catch(const std::exception&) {
        if(stationLayout==&stationStaging3) saved::state=saved::State::conflict;
        Log("Vehicle drop folder unavailable");
    }
}
}
extern "C" __declspec(dllexport) int DirtyLib_DropStatusV1(const char* id,DirtyDropReceipt* out) {
    if(!identifier(id) || !out || out->size<sizeof(*out)) return 0;
    std::lock_guard guard(registryLock);
    auto found=drops::records.find(id);
    if(found==drops::records.end()) return 0;
    *out=found->second.receipt;
    if(out->state==DIRTY_DROP_PUBLISHED) {
        auto entry=listings.find(id);
        if(entry==listings.end() || entry->second.pending) {
            const bool restart=entry!=listings.end() && entry->second.lastStatus=="vehicle definition replaced, restart required";
            out->state=restart ? DIRTY_DROP_RESTART : DIRTY_DROP_PENDING;
            strcpy_s(out->reason,restart ? "Vehicle definition replaced, restart required" : "Waiting for station reconciliation");
        }
    }
    return 1;
}
