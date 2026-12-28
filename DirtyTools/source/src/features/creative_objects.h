#pragma once
#include "creative_placement.h"
#include "pipe_placement.h"
#include <array>

namespace creative {
// The standing-tree constructor on both supported builds records the site's
// species index, scale, seed, orientation and planted root in this order.
struct Tree {
    int speciesIndex=-1;
    float scale{};
    int seed{};
    std::array<float,4> rotation{};
    game::Vec3 root{};
};
inline rocks::Pose treePose(const Tree& tree,game::Vec3 root) {
    using namespace DirectX;
    const auto& q=tree.rotation;
    XMFLOAT4X4 matrix;
    XMStoreFloat4x4(&matrix,XMMatrixRotationQuaternion(XMVectorSet(q[0],q[1],q[2],q[3])));
    rocks::Pose pose=placement::upright(root,0);
    std::memcpy(pose.axis,matrix.m,sizeof pose.axis);
    return pose;
}
inline bool sameTree(const Tree& a,const Tree& b) {
    return a.speciesIndex==b.speciesIndex && a.seed==b.seed && a.scale==b.scale &&
           a.root.x==b.root.x && a.root.y==b.root.y && a.root.z==b.root.z && a.rotation==b.rotation;
}
struct TreeList {
    uintptr_t first{};
    size_t count{};
    size_t stride=game::B().tree_stride;
    bool read() {
        uintptr_t span[3]{};
        if (!stride || !game::ReadArray(game::B().trees,span,stride) || span[0]>span[1] || span[1]>span[2] ||
            (!span[0] && span[2]) || (span[1]-span[0])%stride || (span[1]-span[0])/stride>200000) return false;
        first=span[0]; count=(span[1]-span[0])/stride; return true;
    }
    bool freeBody(size_t i) const {
        int body=-1;
        if (i>=count || !game::ReadAt(first+i*stride+game::B().tree_body,body)) return false;
        if (body==-1) return true;
        auto held=placement::bodyAttachmentCheck();
        return body>=0 && held && !held(game::Session(),body);
    }
    bool at(size_t i,Tree& t,bool& standing) const {
        auto row=first+i*stride;
        unsigned char flag=0;
        if (i>=count || !game::ReadAt(row+game::B().tree_standing,flag) || flag>1) return false;
        standing=flag!=0;
        return !standing || (game::ReadAt(row,t.speciesIndex) && game::ReadAt(row+4,t.scale) &&
            game::ReadAt(row+8,t.seed) && game::ReadAt(row+0x10,t.rotation) &&
            game::ReadAt(row+game::B().tree_root,t.root) && rocks::finite(t.root) && std::isfinite(t.scale));
    }
    bool locate(const Tree& wanted,size_t& index) const {
        bool found=false;
        for (size_t i=0;i<count;++i) {
            Tree t; bool standing;
            if (!at(i,t,standing)) return false;
            if (standing && sameTree(t,wanted)) {
                if (found) return false;
                index=i; found=true;
            }
        }
        return found;
    }
    // Pick at the ground under the trunk. Equal-distance roots are ambiguous.
    bool nearest(game::Vec3 point,double radius,Tree& result,bool& found) const {
        found=false;
        double best=radius*radius;
        bool ambiguous=false;
        for (size_t i=0;i<count;++i) {
            Tree t; bool standing;
            if (!at(i,t,standing)) return false;
            if (!standing) continue;
            const double dx=t.root.x-point.x,dz=t.root.z-point.z,d=dx*dx+dz*dz;
            if (d<best) { result=t; found=true; best=d; ambiguous=false; }
            else if (found && d==best) ambiguous=true;
        }
        return !ambiguous;
    }
};
inline int speciesKind(int id) {
    uintptr_t table[2]{};
    if (id<0 || !game::B().creative_species || !game::ReadArray(game::B().creative_species,table,0x138) ||
        !table[0] || table[1]<table[0] || (table[1]-table[0])%0x138 ||
        size_t(id)>=(table[1]-table[0])/0x138) return -1;
    uintptr_t name[2]{}; char text[16]{};
    if (!game::ReadAt(table[0]+0x138*size_t(id),name) || !name[0] || !name[1] ||
        name[1]>=sizeof text || !game::CopyIn(name[0],text,name[1])) return -1;
    for (int i=0;i<int(std::size(species));++i) if (!std::strcmp(species[i],text)) return i;
    return -1;
}
inline bool editReady() {
    unsigned char busy=1;
    const auto& b=game::B();
    return game::OnMainThread() && rebuildIdle() &&
           game::Read(b.creative_busy,busy) && !busy;
}
enum class TreeRemoval { Refused, Removed, Unconfirmed };
inline TreeRemoval eraseAt(TreeList& trees,size_t index) {
    auto remove=reinterpret_cast<void(*)(uintptr_t,size_t)>(game::Fn(game::B().remove_tree));
    if (!remove || !editReady() || !trees.freeBody(index)) return TreeRemoval::Refused;
    const size_t before=trees.count;
    remove(game::Session(),index);
    return trees.read() && trees.count+1==before ? TreeRemoval::Removed : TreeRemoval::Unconfirmed;
}
inline TreeRemoval eraseTree(const Tree& wanted) {
    TreeList trees;
    size_t index;
    if (!trees.read() || !trees.locate(wanted,index)) return TreeRemoval::Refused;
    return eraseAt(trees,index);
}

struct Transplant {
    Tree source{};
    game::Vec3 target{};
    uintptr_t session{};
    long long site{};
    size_t count{};
    const char* begin(Edit& edit,const Tree& selected,game::Vec3 point) {
        TreeList list;
        size_t index;
        Tree nearby; bool occupied;
        if (edit.row || session) return "A tree move is already pending.";
        float norm=0;
        for (float v:selected.rotation) norm+=v*v;
        if (!(norm>0.99f && norm<1.01f)) return "Tree orientation unavailable.";
        if (!list.read() || !list.locate(selected,index)) return "The selected tree changed. Pick it again.";
        if (!list.nearest(point,0.5,nearby,occupied) || occupied) return "Choose clear ground for the tree.";
        int kind=speciesKind(selected.speciesIndex);
        if (kind<0) return "The selected tree species is unavailable.";
        const char* result=scheduleEdit(edit,Object::Tree,kind,selected.scale,point,0,selected.rotation.data());
        if (edit.row) {
            source=selected; target=point; count=list.count;
            session=edit.session; site=edit.site;
        }
        return result;
    }
    const char* finish() {
        if (!session || session!=game::Session() || site!=mp::editSite()) return "Tree move cancelled after site change.";
        TreeList list; Tree planted; bool found;
        if (!list.read() || list.count!=count+1 || !list.nearest(target,0.05,planted,found) || !found ||
            planted.speciesIndex!=source.speciesIndex || std::abs(planted.scale-source.scale)>0.001f)
            return "Planting unconfirmed. Original tree kept.";
        auto result=eraseTree(source);
        if (result==TreeRemoval::Removed) return "Selected tree moved.";
        if (result==TreeRemoval::Unconfirmed) return "Move unconfirmed. Check both locations.";
        // The source changed or became attached before the planting tick.
        // Undo only the just-confirmed planting, identified by its full record.
        if (eraseTree(planted)==TreeRemoval::Removed) return "Original could not be removed. New planting rolled back.";
        return "Move incomplete. Check the original and the new planting.";
    }
};

struct ShopTarget {
    uintptr_t machine{};
    size_t slot{};
    int item=-1;
    game::Vec3 pos{};
};
inline bool shopAt(size_t i,ShopTarget& target) {
    const uintptr_t machine=game::Machine(i);
    char type[64]{};
    if (!machine || !game::MachineClass(i,type,sizeof type)) return false;
    for (int k=0;k<int(std::size(shopItems));++k) {
        if (std::strcmp(shopItems[k].id,type)) continue;
        if (k<2) {
            placement::Pipe pipe;
            if (!placement::readPipe(i,game::Fn(game::B().creative_pipe_setter),pipe)) return false;
            k=std::abs(pipe.size.length-placement::stockPipe[0].length) <=
              std::abs(pipe.size.length-placement::stockPipe[1].length) ? 0 : 1;
        }
        target={machine,i,k,{}};
        return game::MachinePos(i,target.pos);
    }
    return false;
}
inline const char* eraseShopItem(const ShopTarget& wanted) {
    ShopTarget live;
    if (!mp::authority(mp::role()) || !editReady() || game::Seat()>=0 || !shopAt(wanted.slot,live) ||
        live.machine!=wanted.machine || live.item!=wanted.item || !mp::simulatedHere(live.slot))
        return "Selection changed or unavailable. Nothing deleted.";
    const auto& b=game::B();
    auto interlock=game::Fn(b.creative_item_interlock);
    auto remove=reinterpret_cast<void(*)(uintptr_t,size_t)>(game::Fn(b.creative_remove_slot));
    if (!interlock || !remove) return "Item removal unavailable on this build.";
    const char* why;
    if (b.player_interlock) {
        int player;
        if (!game::Read(b.local_player,player) || player<0 || player>15) return "Local player unavailable.";
        why=reinterpret_cast<const char*(*)(uintptr_t,int,int)>(interlock)(game::Session(),player,int(live.slot));
    } else {
        why=reinterpret_cast<const char*(*)(uintptr_t,size_t)>(interlock)(game::Session(),live.slot);
    }
    if (why) return why;
    if (live.item<2) {
        placement::Pipe pipe{};
        auto held=placement::bodyAttachmentCheck();
        if (!placement::readPipe(live.slot,game::Fn(b.creative_pipe_setter),pipe) || !held ||
            held(game::Session(),pipe.body)) return "Release the pipe before deleting it.";
    }
    remove(game::Session(),live.slot);
    return game::Machine(live.slot)==0 ? "Selected shop item deleted." : "Item removal unconfirmed.";
}
}
