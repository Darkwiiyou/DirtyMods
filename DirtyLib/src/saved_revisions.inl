// Included in drops. Only the game thread scans or publishes saved revisions.
namespace saved {
enum class State { waiting, ready, conflict };
std::atomic<State> state{State::waiting};

// Compare a fresh list with the stored list. Never use stored paths as input.
bool inventory(const fs::path& root,const std::string& id,std::string& result) {
    std::vector<fs::path> files;
    if(!content(root,&files)) return false;
    std::sort(files.begin(),files.end());
    result="DirtyLib versioned-save-v1 "+id+"\n";
    constexpr char hex[]="0123456789abcdef";
    for(const auto& path:files) {
        BYTE hash[32]{};
        if(!fileSHA256(path,hash)) return false;
        for(BYTE byte:hash) {
            result+=hex[byte>>4];
            result+=hex[byte&15];
        }
        result+=" "+path.lexically_relative(root).generic_u8string()+"\n";
    }
    return true;
}

struct Revision {
    const fs::path archive;
    const std::string id;
    std::string expected;
    bool replay=false, recovered=false;

    Revision(const fs::path& library,const std::string& key):
        archive(library.parent_path()/"saved-revisions"/key),id(key) {}

    bool matchesCopy(const fs::path& path) const {
        std::string actual;
        try {return inventory(path,id,actual) && actual==expected;}
        catch(const fs::filesystem_error&) {return false;}
    }

    // A missing or edited working folder must not let an inbox package
    // take over a saved ID. Leave both the inbox and the working files alone.
    fs::path select(const fs::path& working) {
        replay=true;
        recovered=false;
        expected.clear();
        const auto index=archive/"sha256.txt";
        if(!plain(archive.parent_path()) || !plain(archive) || !plain(index) ||
           !fs::is_regular_file(index)) return {};
        const auto size=fs::file_size(index);
        if(!size || size>1024*1024) return {};
        expected.resize(size);
        std::ifstream in(index,std::ios::binary);
        if(!in.read(expected.data(),size) || in.peek()!=EOF || in.bad()) return {};
        if(plain(working.parent_path()) && matchesCopy(working)) return working;
        if(!matchesCopy(archive/"package")) return {};
        recovered=true;
        return archive/"package";
    }

    // Publish the verified copy before a station can sell this ID. On a
    // rejected shipment, withdraw only the new copy created by this call.
    template<class Publish>
    bool publish(const fs::path& root,Publish station) const {
        if(replay) return matchesCopy(root) && station();
        const auto parent=archive.parent_path();
        fs::create_directories(parent);
        if(!plain(parent) || fs::exists(archive)) return false;
        const auto pending=parent/("."+id+"."+std::to_string(GetCurrentProcessId())+"."+std::to_string(GetTickCount64()));
        if(!fs::create_directory(pending)) return false;
        struct Staging {
            const fs::path& path;
            const Revision& revision;
            bool moved=false, committed=false;
            ~Staging() {
                if(committed) return;
                if(moved && !MoveFileExW(revision.archive.c_str(),path.c_str(),MOVEFILE_WRITE_THROUGH)) {
                    state=State::conflict;
                    Log("Could not withdraw saved revision %s after station failure",revision.id.c_str());
                    return;
                }
                std::error_code ec;
                fs::remove_all(path,ec);
            }
        } cleanup{pending,*this};
        fs::copy(root,pending/"package",fs::copy_options::recursive);
        if(!matchesCopy(pending/"package") || !matchesCopy(root)) return false;
        std::ofstream index(pending/"sha256.txt",std::ios::binary);
        index.write(expected.data(),expected.size());
        index.close();
        if(!index || !MoveFileExW(pending.c_str(),archive.c_str(),MOVEFILE_WRITE_THROUGH)) return false;
        cleanup.moved=true;
        cleanup.committed=station();
        return cleanup.committed;
    }
};
}
