#pragma once

namespace saveTest {
namespace fs=std::filesystem;
using drops::saved::Revision;

void write(const fs::path& path,const std::string& text) {
    std::ofstream out(path,std::ios::binary);
    out<<text;
    out.close();
    assert(out);
}

void exercise() {
    const auto folder=fs::temp_directory_path()/("DirtyLib-save-"+std::to_string(GetCurrentProcessId())+
        "-"+std::to_string(GetTickCount64()));
    assert(fs::create_directory(folder));
    const auto library=folder/"revisions";
    nativefamilies::Aliases aliases;
    auto sell=[] {return true;};
    auto reject=[] {return false;};
    for(auto id:{"truck_r1","truck_r2"}) {
        const auto root=library/id;
        fs::create_directories(root/"vehicle/models");
        write(root/"ready.ini",std::string("[Vehicle]\nOwner=Test\nRevision=")+id[7]+"\n");
        write(root/"vehicle/mod.toml",id);
        write(root/"vehicle/models/truck.mesh","original");
        Revision revision(library,id);
        assert(drops::saved::inventory(root,id,revision.expected));
        auto claim=[&] {return aliases.publishProfile(id,"Test",reject);};
        assert(!revision.publish(root,claim) && !fs::exists(revision.archive));
        write(root/"vehicle/models/truck.mesh","modified");
        assert(!revision.publish(root,sell) && !fs::exists(revision.archive));
        write(root/"vehicle/models/truck.mesh","original");
        assert(revision.publish(root,[&] {return aliases.publishProfile(id,"Test",sell);}));
        assert(!aliases.add(id,"hauler") && !revision.publish(root,sell));
        assert(fs::is_regular_file(revision.archive/"sha256.txt"));
    }
    assert(aliases.add("stock_r1","hauler"));
    assert(!aliases.publishProfile("stock_r1","Test",sell));

    const auto a=library/"truck_r1",b=library/"truck_r2";
    for(int pass=0;pass<2;++pass) {
        for(auto id:{"truck_r1","truck_r2","truck_r1","truck_r2"}) {
            Revision replay(library,id);
            assert(replay.select(library/id)==library/id && !replay.recovered);
            assert(replay.publish(library/id,sell));
        }
    }
    Revision one(library,"truck_r1"),two(library,"truck_r2");
    const auto backup=one.archive/"package";
    assert(!one.publish(a,reject));
    fs::rename(a,folder/"missing");
    assert(one.select(a)==backup && one.recovered && one.publish(backup,sell));
    fs::copy(b,a,fs::copy_options::recursive);
    assert(one.select(a)==backup && fs::exists(a/"vehicle/mod.toml"));
    assert(two.select(b)==b && !two.recovered);
    write(a/"vehicle/mod.toml","truck_r1");
    assert(one.select(a)==backup); // The marker still belongs to B.
    fs::copy_file(folder/"missing/ready.ini",a/"ready.ini",fs::copy_options::overwrite_existing);
    fs::rename(a/"vehicle/models/truck.mesh",a/"vehicle/models/wrong.mesh");
    assert(one.select(a)==backup);
    write(backup/"vehicle/models/truck.mesh","modified");
    assert(!one.publish(backup,sell) && one.select(a).empty());
    fs::rename(a/"vehicle/models/wrong.mesh",a/"vehicle/models/truck.mesh");
    assert(Revision(library,"truck_r1").select(a)==a);
    write(one.archive/"sha256.txt","incomplete");
    assert(one.select(a).empty());
    assert(two.select(b)==b && !two.publish(b,reject) && two.select(b)==b);
    fs::remove_all(folder);
    puts("PASS saved A/B revisions, rollback, missing and changed files, corrupt copies and native ID conflicts");
}

void serviceStatus() {
    auto caps=DirtyLib_GetCapabilityAPI(1);
    DirtyCapability status{sizeof(status)};
    auto state=[&] {
        assert(caps->query(DIRTY_SERVICE_VERSIONED_SAVE,&status));
        return status.state;
    };
    stationLayout=&station14317;
    dirtyvehicles::staging=true;
    assert(state()==DIRTY_CAP_UNSUPPORTED);
    stationLayout=&stationStaging3;
    assert(state()==DIRTY_CAP_UNSUPPORTED);
    site3::savesEnabled=true;
    assert(state()==DIRTY_CAP_DISABLED);
    drops::active=true;
    assert(state()==DIRTY_CAP_STARTING);
    drops::saved::state=drops::saved::State::ready;
    assert(state()==DIRTY_CAP_READY);
    auto& r=drops::records["truck_r1"];
    r.savedRevision=true;
    r.receipt.state=DIRTY_DROP_PUBLISHED;
    assert(state()==DIRTY_CAP_CONFLICT);
    listings["truck_r1"].pending=false;
    assert(state()==DIRTY_CAP_READY);
    listings["truck_r1"].pending=true;
    assert(state()==DIRTY_CAP_CONFLICT);
    drops::records.erase("truck_r1");
    listings.erase("truck_r1");
    drops::saved::state=drops::saved::State::conflict;
    assert(state()==DIRTY_CAP_CONFLICT);
    drops::saved::state=drops::saved::State::waiting;
    drops::active=false;
    site3::savesEnabled=false;
    dirtyvehicles::staging=false;
    stationLayout=nullptr;
    puts("PASS versioned save status, pending registration, conflict, disabled and old builds");
}
}
