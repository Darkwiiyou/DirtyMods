#pragma once
#include "earthworks_math.h"
#include "../game.h"
#include <windows.h>
#include <array>
#include <cstring>
#include <memory>
#include <string>
#include <string_view>
#include <map>
extern "C" {
#include "../../third_party/puff/puff.h"
}
#undef NIL

namespace earth {
// A DIGOVRLY contains only the saved blocks. Missing blocks come from
// originalTerrain, never from the mutable backing grid. Keep the compressed
// image and inflate just the blocks under the brush on the simulation thread.
class SavedGround {
public:
    using Block = std::array<Cell,1024>;
    struct Grid {
        uint32_t w,d;
        int x,z;
        bool operator==(const Grid&) const = default;
    };
    enum class State { Waiting, NewSite, Loading, Ready, Invalid };
private:
    static constexpr size_t slice=1<<20, limit=256<<20;
    struct Stamp {
        FILETIME time{};
        DWORD size=0;
        bool same(const Stamp& s) const {
            return size==s.size && CompareFileTime(&time,&s.time)==0;
        }
    } stamp;
    Grid grid{};
    State state=State::Waiting;
    uint64_t missingSince=0;
    std::wstring file;
    std::unique_ptr<unsigned char[]> image;
    std::vector<uint32_t> offsets;
    std::array<int,32> ids{};
    size_t loaded=0, scan=0, end=0, remaining=0;
    struct Entry { Block cells; uint64_t age; };
    std::map<uint32_t,Entry> cache;
    uint64_t age=0, revision=0;
    uint32_t word(size_t i) const {
        uint32_t n;
        std::memcpy(&n,image.get()+i,4);
        return n;
    }
    bool header(std::string_view site) {
        // Validate the save, grid and native material table before using IDs.
        if (loaded<32 || memcmp(image.get(),"DIGSAVEG",8) || word(8)<38 || word(8)>41 ||
            !word(20) || word(20)>1024 || 24+word(20)>loaded) return false;
        std::string_view data(reinterpret_cast<char*>(image.get()),loaded);
        auto name=data.substr(24,word(20));
        auto leaf=[](std::string_view path){return path.substr(path.find_last_of("/\\")+1);};
        if (leaf(name)!=leaf(site)) return false;
        size_t p=data.find("DIGOVRLY",24+name.size());
        if (p==data.npos || p+109>loaded || word(p-4)<113 || word(p-4)>stamp.size-p ||
            word(p+8)!=36 || word(p+12)!=grid.w || word(p+16)!=0x3e800000 ||
            word(p+93)!=grid.d || int(word(p+97))!=grid.x || int(word(p+101))!=grid.z) return false;
        end=p+word(p-4);
        p+=105;
        const unsigned count=word(p);
        p+=4;
        uintptr_t span[2]{};
        const auto stride=game::B().material_stride;
        if (!count || count>32 || !stride || !game::ReadArray(game::B().materials,span,stride) ||
            !span[0] || span[1]<span[0] || (span[1]-span[0])%stride || (span[1]-span[0])/stride>32) return false;
        ids.fill(-1);
        for (unsigned i=0;i<count;i++) {
            if (p>=loaded) return false;
            size_t len=image[p++];
            if (!len || p+len>loaded) return false;
            for (uintptr_t at=span[0];at<span[1];at+=stride) {
                uintptr_t text[2]{};
                char buf[256];
                if (!game::ReadAt(at,text) || !text[0] || text[1]!=len ||
                    !game::CopyIn(text[0],buf,len) || memcmp(buf,image.get()+p,len)) continue;
                ids[i]=int((at-span[0])/stride);
                break;
            }
            p+=len;
        }
        if (p+4>loaded || p+4>end) return false;
        remaining=word(p);
        offsets.assign(size_t(grid.w/32)*(grid.d/32),0);
        scan=p+4;
        return remaining<=offsets.size();
    }
    bool index() {
        // Object lists between records have variable lengths. Locate bounded
        // zlib frames, insist on unique in-grid coordinates and the exact
        // declared block count. Check the stream and checksum again on use.
        const size_t until=(std::min)(loaded,end);
        while (scan+21<=until) {
            const auto hit=static_cast<const unsigned char*>(memchr(image.get()+scan+19,0x78,until-scan-20));
            if (!hit) { scan=until-20; break; }
            const size_t pos=hit-image.get()-19;
            scan=pos+1;
            unsigned type=image[pos+8], size=word(pos+11), raw=word(pos+15);
            if (type>2 || image[pos+9] || image[pos+10] || raw!=(type==1?32768:36864) ||
                size<8 || size>raw+256 || (0x7800+hit[1])%31 || (hit[1]&32)) continue;
            int64_t x=int64_t(int(word(pos)))-grid.x/32, z=int64_t(int(word(pos+4)))-grid.z/32;
            if (x<0 || x>=grid.w/32 || z<0 || z>=grid.d/32 || pos+19+size>end || !remaining) return false;
            auto& offset=offsets[size_t(z)*(grid.w/32)+x];
            if (offset) return false;
            offset=uint32_t(pos);
            --remaining;
            scan=pos+19+size;
        }
        return loaded<end || !remaining;
    }
    bool decode(size_t pos,Block& cells) const {
        unsigned char bytes[36864];
        unsigned long size=word(pos+11)-6, length=word(pos+15);
        auto deflate=image.get()+pos+21;
        if (puff(bytes,&length,deflate,&size) || length!=word(pos+15) || size+6!=word(pos+11)) return false;
        uint32_t a=1,b=0;
        for (unsigned long i=0;i<length;i++) { a=(a+bytes[i])%65521; b=(b+a)%65521; }
        if (_byteswap_ulong(word(pos+21+size))!=((b<<16)|a)) return false;
        memcpy(cells.data(),bytes,sizeof cells);
        for (auto& c:cells) {
            float y;
            memcpy(&y,c.geometry,sizeof y);
            if (!std::isfinite(y) || std::abs(y)>100000 || top(c)<-1) return false;
            for (unsigned i=0;i<4;i++) if (c.depth[i]>0) {
                int id=ids[c.material[i]&31];
                if (id<0 || c.depth[i]>100000) return false;
                c.material[i]=uint8_t((c.material[i]&~31)|id);
            }
        }
        return true;
    }
public:
    State status() const { return state; }
    uint64_t version() const { return revision; }
    void clear() {
        const auto next=revision+1;
        *this=SavedGround{};
        revision=next;
    }
    bool block(uint32_t id,const Block*& result) {
        result=nullptr;
        if (state==State::NewSite) return true;
        if (state!=State::Ready || id>=offsets.size()) return false;
        if (!offsets[id]) return true;
        if (cache.size()>=64 && !cache.count(id))
            cache.erase(std::min_element(cache.begin(),cache.end(),[](auto& a,auto& b){return a.second.age<b.second.age;}));
        auto [it,missing]=cache.try_emplace(id);
        if (missing && !decode(offsets[id],it->second.cells)) {
            cache.erase(it);
            return false;
        }
        it->second.age=++age;
        result=&it->second.cells;
        return true;
    }
    // No persistent file handle. Never block the game's backup/replace step.
    // A replacement mid-read discards the entire unfinished index.
    void update(const std::wstring& path,std::string_view site,Grid g,uint64_t now=GetTickCount64()) {
        if (file!=path || grid!=g) { clear(); file=path; grid=g; }
        WIN32_FILE_ATTRIBUTE_DATA attr{};
        if (!GetFileAttributesExW(path.c_str(),GetFileExInfoStandard,&attr)) {
            // During autosave the old file can already be in backup before
            // the new file exists. Never mistake that gap for a fresh site.
            state=State::Waiting;
            if (GetLastError()==ERROR_FILE_NOT_FOUND && !stamp.size) {
                if (!missingSince) missingSince=now;
                if (now-missingSince>=500) state=State::NewSite;
            } else missingSince=0;
            return;
        }
        missingSince=0;
        Stamp current{attr.ftLastWriteTime,attr.nFileSizeLow};
        if (!attr.nFileSizeHigh && !current.size) { state=State::Waiting; return; }
        if (attr.nFileSizeHigh || current.size>limit ||
            !g.w || !g.d || g.w>16384 || g.d>16384 || g.w%32 || g.d%32 || g.x%32 || g.z%32) {
            state=State::Invalid; return;
        }
        if (!stamp.same(current) || state==State::Waiting || state==State::NewSite) {
            ++revision;
            stamp=current;
            cache.clear(); offsets.clear(); loaded=scan=end=remaining=0;
            image.reset();
            image.reset(new(std::nothrow) unsigned char[stamp.size]);
            state=image ? State::Loading : State::Invalid;
        }
        if (state!=State::Loading) return;
        HANDLE h=CreateFileW(path.c_str(),GENERIC_READ,FILE_SHARE_READ|FILE_SHARE_WRITE|FILE_SHARE_DELETE,
                             nullptr,OPEN_EXISTING,FILE_ATTRIBUTE_NORMAL,nullptr);
        if (h==INVALID_HANDLE_VALUE) { state=State::Waiting; return; }
        DWORD n=0, wanted=DWORD((std::min)(slice,stamp.size-loaded));
        FILETIME written{};
        bool ok=SetFilePointer(h,LONG(loaded),nullptr,FILE_BEGIN)==loaded &&
            ReadFile(h,image.get()+loaded,wanted,&n,nullptr) && n==wanted &&
            GetFileTime(h,nullptr,nullptr,&written) && CompareFileTime(&written,&stamp.time)==0 &&
            GetFileSize(h,nullptr)==stamp.size;
        CloseHandle(h);
        if (!ok) { state=State::Waiting; return; }
        loaded+=n;
        if ((!end && !header(site)) || !index()) { state=State::Invalid; return; }
        if (loaded==stamp.size) state=State::Ready;
    }
};
}
