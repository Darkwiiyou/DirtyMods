#include "../src/station.cpp"
#include <cassert>
#include <thread>

int main() {
    using namespace nativefamilies;
    assert(!machineLayout());
    for (const auto& build : machineBuilds) {
        familyBuild = build.build;
        assert(machineLayout() == &build);
    }
    familyBuild = nullptr;
    for (const size_t n : {64,65,80,81}) {
        std::string id(n,'v');
        NativeString key{};
        key.data = id.data(); key.size = n;
        const bool accepted = aliases.add(id.c_str(), "dozer");
        assert(accepted == (n <= 64) && accepted == aliases.belongsTo(key,"dozer"));
    }
    assert(validMachine("123456789012","hauler"));
    assert(!validMachine("1234567890123","hauler"));
    assert(validMachine("compactor_wp12","compactor"));
    assert(!validMachine("compactor_wp123","compactor"));
    assert(!validMachine("dozer","hauler") && !validMachine("v","unknown"));
    assert(!DirtyLib_RegisterMachineOfferV1("..","v","hauler","V",10));
    assert(!DirtyLib_RegisterMachineOfferV1("Demo","missing","dozer","Missing",10));
    assert(!DirtyLib_RequestDeliveryV1("Demo","v"));
    assert(!queueMachine("Demo","missing","dozer","Missing",10,{}));
    assert(!listings.count("missing") && !aliases.machine("missing"));

    // Neither side of a failed reservation may leave a dangling counterpart.
    assert(aliases.add("reserved","hauler"));
    assert(!queueMachine("Demo","reserved","dozer","D",10,"d.toml"));
    assert(!listings.count("reserved"));
    assert(registerOffer("Other","occupied","Taken",10,1));
    assert(!queueMachine("Demo","occupied","hauler","H",10,"h.toml"));
    assert(!aliases.machine("occupied") && listings.at("occupied").owner == "Other");
    for (auto pair : {std::make_pair("one","two"),std::make_pair("four","three")}) {
        for (auto id : {pair.first,pair.second}) {
            const char* owner = !strcmp(id,"one") || !strcmp(id,"three") ? "A" : "B";
            const auto path = std::string("machines/") + id + ".toml";
            assert(queueMachine(owner,id,"hauler","Original",10,path));
            assert(offerState(owner,id)==1);
            assert(setPrice(owner,id,20));
            assert(queueMachine(owner,id,"hauler","Original",10,path));
            assert(!queueMachine("Other",id,"hauler","Original",10,path));
            assert(!queueMachine(owner,id,"dozer","Original",10,path));
            assert(!queueMachine(owner,id,"hauler","Changed",10,path));
            assert(!queueMachine(owner,id,"hauler","Original",10,"different.toml"));
            assert(listings.at(id).price==20 && aliases.machine(id)->path == path);
        }
    }
    bool a = false, b = false;
    std::thread first([&] { a=queueMachine("A","concurrent","compactor","A",10,"a.toml"); });
    std::thread second([&] { b=queueMachine("B","concurrent","compactor","B",20,"b.toml"); });
    first.join(); second.join();
    assert(a!=b && listings.at("concurrent").owner==(a?"A":"B"));
    assert(aliases.machine("concurrent")->owner==listings.at("concurrent").owner);
    puts("PASS native machine offers, alias lengths, conflicts, two owner orders, concurrent claims and price preservation");
}
