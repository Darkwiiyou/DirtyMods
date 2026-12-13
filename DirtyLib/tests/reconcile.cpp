#include "../src/station.cpp"
#include <cassert>
namespace {
unsigned char initialized=1;
BoardRow boardRows[]={{"new_id",nullptr,nullptr,0x100,0},{"later",nullptr,nullptr,0x100,0}};
Vector<Offer> offers{};
bool available=false;
struct Items { char pad[24]; Vector<VehicleItem> rows; } items{};
struct Ships { char pad[32]; ShipNode header; } ships{};
ShipNode seed{};
size_t& shipmentCount(){return *reinterpret_cast<size_t*>(reinterpret_cast<char*>(&ships)+64);}
Vector<Offer>* catalogue(){return available ? &offers : nullptr;}
char* registry(){return reinterpret_cast<char*>(&items);}
char* shipments(){return reinterpret_cast<char*>(&ships);}
BoardSpan* board(BoardSpan* out){ *out={boardRows,2};return out; }
void insert(bool left,ShipNode* node,ShipNode* parent,ShipNode*) {
    if(left)parent->left=node;else parent->right=node;
}
}
int main(){
    allocate=malloc; release=free;
    StationLayout mock{0,0,(uintptr_t)catalogue,(uintptr_t)shipments,(uintptr_t)board,
        (uintptr_t)insert,(uintptr_t)registry,(uintptr_t)&initialized};
    stationLayout=&mock; image=0; nativeReady=false; runningGearReady=true;
    assert(copy(seed.key,"dozer",5)); ships.header.parent=&seed;shipmentCount()=1;
    auto api=DirtyLib_GetAPI(1);
    assert(api->axis("Demo","new_id","lift",1));
    assert(api->offer("Demo","new_id","Demo",99,1));
    service();
    assert(shipmentCount()==1 && api->offerState("Demo","new_id")==1);
    available=true;
    auto realAllocate=allocate;
    allocate=+[](size_t)->void*{return nullptr;};
    service();
    assert(!offers.begin && shipmentCount()==1 && api->offerState("Demo","new_id")==1);
    allocate=realAllocate;
    service();
    assert(offers.end-offers.begin==1 && shipmentCount()==2 && api->offerState("Demo","new_id")==2);
    VehicleItem late{};assert(copy(late.id,"later",5));late.definition=1;
    items.rows={&late,&late+1,&late+1};
    service();
    assert(findOffer(offers,"later") && shipmentCount()==3);
    offers={};service();
    assert(findOffer(offers,"new_id") && findOffer(offers,"later") && shipmentCount()==3);
    initialized=0;service();
    assert(api->offerState("Demo","new_id")==1);
    initialized=1;service();
    assert(api->offerState("Demo","new_id")==2);
    assert(api->offer("Late","later","Late owner",27,1));
    service();
    auto row=findOffer(offers,"later");
    assert(row && matches(row->tagline,"Late owner") && row->price==27);
    assert(!transientFree(&offers,false));
    for(auto p=offers.begin;p!=offers.end;++p)p->price=0;
    assert(transientFree(&offers,false) && !transientFree(&offers,true));
    auto storage=offers.begin;
    for(int i=0;i<50;++i)service();
    assert(storage==offers.begin && offers.end-offers.begin==2 && shipmentCount()==3);
    drops::records["later"].definition=late.definition;
    late.definition=2;
    service();
    assert(api->offerState("Late","later")==1);
    late.definition=1;
    service();
    assert(api->offerState("Late","later")==2);
    puts("Station late import, takeover, allocation failure, table replacement and stable replay passed.");
}
