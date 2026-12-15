// Included inside the station namespace, after the v1 settings service.
namespace modactions {
std::vector<MenuEntry> pending;
std::atomic<bool> requested{false};

void visit(DirtyVisitAction visitor, void* context) {
    if (!visitor) return;
    std::vector<MenuEntry> entries;
    {
        std::lock_guard guard(registryLock);
        for (const auto& pair : menus) entries.push_back(pair.second);
    }
    // UI and mod code can call back into the registry.
    for (const auto& row : entries) {
        int state = row.initial < 0 ? -1 : !!setting(row.owner.c_str(), row.key.c_str(), row.initial);
        visitor(context, row.owner.c_str(), row.key.c_str(), row.label.c_str(), state);
    }
}

int queue(const char* owner, const char* key) {
    if (dirtycore::candidate && (!runtimeadapter::initialized || dirtycore::failure || !dirtyvehicles::messageThread))
        return 0;
    if (!identifier(owner) || !identifier(key)) return 0;
    std::lock_guard guard(registryLock);
    auto it = menus.find({owner, key});
    if (it == menus.end() || pending.size() >= 64) return 0;
    pending.push_back(it->second);
    requested = true;
    return 1;
}

void dispatch() {
    if (!requested.exchange(false)) return;
    std::vector<MenuEntry> work;
    {
        std::lock_guard guard(registryLock);
        work.swap(pending);
    }
    for (const auto& row : work) activate(row);
}
}
