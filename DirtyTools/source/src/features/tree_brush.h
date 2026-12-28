#pragma once
#include "creative_objects.h"
#include "destroy_brush.h"

namespace creative {
// Keep the exact rows shown under the cursor until the game window processes the edit.
// Highest indices first survive both swap-with-last and order-preserving removal.
struct TreeBrush {
    struct Target { size_t index; Tree tree; };
    std::array<Target,removal::previewLimit> shown{};
    size_t count=0,held=0;
    static constexpr size_t batch=32;
    size_t visible() const { return std::min(count,shown.size()); }

    bool scan(game::Vec3 hit,float radius) {
        count=held=0;
        TreeList trees;
        if (!rocks::finite(hit) || !removal::validRadius(radius) || !game::Fn(game::B().remove_tree) ||
            !mp::authority(mp::role()) || !editReady() || !trees.read()) return false;
        const auto& build=game::B();
        size_t found=0,attached=0;
        for (size_t i=trees.count;i-- > 0;) {
            const auto row=trees.first+i*trees.stride;
            unsigned char flag=0;
            if (!game::ReadAt(row+build.tree_standing,flag) || flag>1) return false;
            if (!flag) continue; // Fallen trees and logs have their own cleanup tool.
            game::Vec3 root;
            if (!game::ReadAt(row+build.tree_root,root) || !rocks::finite(root)) return false;
            double dx=root.x-hit.x,dz=root.z-hit.z;
            if (dx*dx+dz*dz>double(radius)*radius) continue;
            if (!trees.freeBody(i)) { ++attached; continue; }
            if (found<shown.size()) {
                Tree tree; bool standing;
                if (!trees.at(i,tree,standing) || !standing) return false;
                shown[found]={i,tree};
            }
            ++found;
        }
        count=found; held=attached;
        return true;
    }

    // Consume a preview once. Never look for substitutes if the roster changed.
    size_t apply(bool& stopped) {
        const auto limit=std::min(visible(),batch);
        count=0;
        stopped=false;
        TreeList trees;
        if (!limit || !mp::authority(mp::role()) || !editReady() || !trees.read()) return 0;
        size_t removed=0;
        for (size_t i=0;i<limit;++i) {
            const auto& target=shown[i];
            Tree live; bool standing;
            if (!trees.at(target.index,live,standing) || !standing || !sameTree(live,target.tree)) continue;
            auto result=eraseAt(trees,target.index);
            if (result==TreeRemoval::Unconfirmed) { stopped=true; break; }
            if (result==TreeRemoval::Removed) ++removed;
        }
        return removed;
    }
};
}
