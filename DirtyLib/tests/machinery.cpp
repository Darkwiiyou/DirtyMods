#include "../src/machinery_gear.h"
#include <cassert>
#include <cstdio>
using namespace dirtygear;
static std::array<Span<Item>,2> registryRows{};
static int assemblies=0,completions=0;
static Span<Center>* expected=nullptr;
static void assemble(char*,void*,uint32_t,Span<Center>* left,Span<Center>*,void*){assert(left==expected);++assemblies;}
static void complete(char*,Span<uint32_t>*){++completions;}
static String text(char* s){return {s,strlen(s),{}};}
int main(){
    DirtyRunningGearSpec spec{};spec.size=sizeof(spec);spec.bodyCount=2;
    strcpy_s(spec.vehicleClass,"fixture");strcpy_s(spec.modId,"testmod");strcpy_s(spec.rootName,"root");
    spec.travel=.18f;spec.hz=2.35f;spec.damping=.75f;
    for(int i=0;i<8;++i)spec.wheels[i]={i<4?1.f:-1.f,0,float(i%4),1,"knuckle"};
    assert(valid(spec));auto bad=spec;bad.wheels[0].body=2;assert(!valid(bad));
    bad=spec;bad.hz=NAN;assert(!valid(bad));bad=spec;bad.wheels[0].x=INFINITY;assert(!valid(bad));
    installed=true;assert(registerGear("Test",&spec)==1 && registerGear("Test",&spec)==1);
    assert(registerGear("Rival",&spec)==-2);bad=spec;bad.travel=.2f;assert(registerGear("Test",&bad)==-2);
    char definition[0x600]{},machine[0x1200]{},bodySpecs[2*0x130]{},bodies[2*128]{},contacts[8*0x1a0]{};
    char id[]="fixture",mod[]="testmod",root[]="root",knuckle[]="knuckle";
    field<String>(bodySpecs,0)=text(root);field<String>(bodySpecs,0x130)=text(knuckle);
    field<Span<char>>(definition,0x20)={bodySpecs,bodySpecs+sizeof(bodySpecs),bodySpecs+sizeof(bodySpecs)};
    Item item{text(id),text(mod),{},definition,nullptr};registryRows[1]={&item,&item+1,&item+1};
    registry=+[]()->const char*{return reinterpret_cast<const char*>(registryRows.data());};
    nativeAssemble=assemble;nativeFinish=complete;
    field<char*>(machine,0x1048)=definition;
    field<Span<char>>(machine,0x1058)={bodies,bodies+sizeof(bodies),bodies+sizeof(bodies)};
    field<Span<char>>(machine,0xef8)={contacts,contacts+sizeof(contacts),contacts+sizeof(contacts)};
    field<uint32_t>(bodies,0)=50;field<uint32_t>(bodies,128)=61;
    for(int i=0;i<8;++i)field<uint32_t>(contacts,i*0x1a0)=50;
    std::array<Center,4> left{},right{};
    Span<Center> a{left.data(),left.data()+4,left.data()+4},b{right.data(),right.data()+4,right.data()+4};expected=&a;
    rear(machine,nullptr,50,&a,&b,definition+0x564);finish(machine,nullptr);
    assert(assemblies==1&&completions==1&&pending.empty()&&left[3].z==3&&right[0].x==-1);
    for(int i=0;i<8;++i)assert(field<uint32_t>(contacts,i*0x1a0)==61);
    mod[0]='X';left[0].x=77;rear(machine,nullptr,50,&a,&b,definition+0x564);finish(machine,nullptr);
    assert(left[0].x==77&&assemblies==2&&completions==2&&pending.empty());
    puts("Shared wheel assembly: schema, ownership, native vector identity, body remap and foreign-mod passthrough PASS");
}
