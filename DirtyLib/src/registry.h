#pragma once
#include "../sdk/dirtylib.h"
#include <map>
#include <mutex>
#include <vector>
#include <string>
#include <cmath>
#include <algorithm>

struct Listing {
    std::string owner, id, text;
    float price;
    bool delivery, explicitPrice=false, pending=true;
    unsigned long long revision=0;
    std::string lastStatus;
    float registeredPrice=price;
    bool trailer=false;
    std::string profileMod;
    const char* publishedTag = nullptr;
    float appliedPrice = 0;
};
struct MenuEntry {
    std::string owner,key,label;
    int initial;
    DirtyAction action;
};
using Key=std::pair<std::string,std::string>;
std::mutex registryLock;
std::map<std::string,Listing> listings;
std::map<Key, MenuEntry> menus;
struct AxisValue {std::string owner; float value;};
std::map<Key,AxisValue> axes;
std::map<Key,std::string> instanceClaims;
std::atomic<bool> axesActive{false};
bool identifier(const char* p) {
    if (!p || !*p || strlen(p)>80) return false;
    for (;*p;++p) if (!( (*p>='a' && *p<='z') || (*p>='A' && *p<='Z') ||
        (*p>='0' && *p<='9') || *p=='_' || *p=='-' || *p=='.')) return false;
    return true;
}
int registerListing(const char* owner,const char* id,const char* text,float price,int delivery,bool trailer) {
    if (!dirtycore::acceptsListings()) return 0;
    if (!identifier(owner)||!identifier(id)||!text||strlen(text)>1024||!std::isfinite(price)||price<0) return 0;
    std::lock_guard guard(registryLock);
    auto [it,added]=listings.try_emplace(id,Listing{owner,id,text,price,delivery!=0});
    auto& r=it->second;
    if (added) r.trailer=trailer;
    return added || (r.owner==owner && r.text==text && r.delivery==(delivery!=0) && r.registeredPrice==price && r.trailer==trailer);
}
int registerOffer(const char* owner,const char* id,const char* text,float price,int delivery) {
    return registerListing(owner,id,text,price,delivery,false);
}
int setPrice(const char* owner,const char* id,float price) {
    if (!dirtycore::acceptsListings() || !identifier(owner)||!identifier(id)||!std::isfinite(price)||price<0) return 0;
    std::lock_guard guard(registryLock);
    auto it=listings.find(id);
    if(it==listings.end()||it->second.owner!=owner) return 0;
    it->second.price=price; ++it->second.revision; it->second.lastStatus.clear(); it->second.explicitPrice=true; it->second.pending=true;
    return 1;
}
int registerAxis(const char* owner,const char* vehicle,const char* name,float value) {
    if (dirtycore::candidate) return 0;
    if(!identifier(owner)||!identifier(vehicle)||!identifier(name)||!std::isfinite(value)||fabs(value)>1) return 0;
    std::lock_guard guard(registryLock);
    auto claim=instanceClaims.find({vehicle,name});
    if(claim!=instanceClaims.end() && claim->second!=owner)return 0;
    auto [it,added]=axes.try_emplace({vehicle,name},AxisValue{owner,value});
    if(it->second.owner!=owner) return 0;
    it->second.value=value; axesActive=true;
    return 1;
}
int registerMenu(const char* owner,const char* key,const char* label,int initial,DirtyAction fn) {
    if(!identifier(owner)||!identifier(key)||!label||!*label||strlen(label)>200||!fn||initial < -1||initial>1) return 0;
    std::lock_guard guard(registryLock);
    auto [it,added]=menus.try_emplace({owner,key},MenuEntry{owner,key,label,initial,fn});
    return added || (it->second.label==label && it->second.action==fn && it->second.initial==initial);
}

