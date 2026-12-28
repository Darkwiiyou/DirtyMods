#pragma once
#include "rock_geometry.h"
#include "body_attachments.h"
#include <limits>
#include <vector>
#include <utility>

namespace rocks {
// Staging 27212622. Only this prefix of a 0x480-byte site rock is needed.
struct Span {
    uintptr_t first,last,cap;
    bool valid(size_t stride,size_t limit) const {
        return (first || (!last && !cap)) && first<=last && last<=cap &&
               (last-first)%stride==0 && (last-first)/stride<=limit;
    }
};
struct Rock {
    int body;
    unsigned char pad04[12];
    float half[4];
    double volume;
    float mass;
    int material;
    unsigned char pad30[0x10];
    double savedOrigin[4];
    DirectX::XMFLOAT4 savedRotation;
    int shape;
    unsigned char pad74[4];
    Span vertices,planes;
    unsigned char pada8[16];
    uint64_t key;
    double radius() const { return std::hypot(double(half[0]),double(half[1]),double(half[2])); }
};
static_assert(offsetof(Rock,key)==0xb8 && offsetof(Rock,savedOrigin)==0x40 && offsetof(Rock,savedRotation)==0x60 && offsetof(Rock,shape)==0x70 && sizeof(Rock)==0xc0);
struct alignas(32) Planes { Face face[64]; int count; };
struct alignas(32) Points { float point[32][4]; int count; };
struct alignas(32) Crush {
    float impulse=0.1f; // wheeled_crusher.toml break_throw
    unsigned char pad04[0x24]{};
    int pieces=3;
    unsigned char pad2c[8]{}, jaw=1, fragments=1, tail[0x2a]{};
};
static_assert(sizeof(Crush)==0x60 && offsetof(Crush,jaw)==0x34 && offsetof(Crush,pieces)==0x28);

struct World {
    uintptr_t session,physics,registry,queue;
    int (*find)(uintptr_t,uint64_t);
    Pose* (*pose)(Pose*,uintptr_t,int);
    void (*place)(uintptr_t,uintptr_t,const double*,const float*);
    void (*sync)(uintptr_t,uintptr_t);
    void (*contacts)(uintptr_t,uintptr_t,const Pose*);
    bool (*held)(uintptr_t,int);
    void (*remove)(uintptr_t,size_t);
    void (*crush)(uintptr_t,const double*,const Crush*);
    Planes* (*shapePlanes)(Planes*,int,const float*,const float*);
    Points* (*shapePoints)(Points*,int,const float*,const Span*);

    bool counted = false;
    bool bind() {
        const auto& b=game::B();
        counted=b.counted_arrays;
        session=game::Session(); physics=session+b.physics; registry=session+b.rocks; queue=session+b.rock_queue;
        find=reinterpret_cast<decltype(find)>(game::Fn(b.rock_find));
        pose=reinterpret_cast<decltype(pose)>(game::Fn(b.rock_pose));
        place=reinterpret_cast<decltype(place)>(game::Fn(b.rock_place));
        sync=reinterpret_cast<decltype(sync)>(game::Fn(b.rock_sync));
        contacts=reinterpret_cast<decltype(contacts)>(game::Fn(b.rock_contacts));
        held=placement::bodyAttachmentCheck();
        remove=reinterpret_cast<decltype(remove)>(game::Fn(b.rock_remove));
        crush=reinterpret_cast<decltype(crush)>(game::Fn(b.rock_crush));
        shapePlanes=reinterpret_cast<decltype(shapePlanes)>(game::Fn(b.rock_planes));
        shapePoints=reinterpret_cast<decltype(shapePoints)>(game::Fn(b.rock_vertices));
        return session && b.rocks && find && pose && place && sync && contacts && held && remove && crush && shapePlanes && shapePoints;
    }

    static constexpr size_t stride=0x480;
    bool normalize(Span& s,size_t bytes) const {
        return game::ArrayBounds(counted,s.first,s.last,s.cap,bytes);
    }
    bool list(Span& s) const { return game::ReadAt(registry,s) && normalize(s,stride) && s.valid(stride,200000); }
    bool at(const Span& s,size_t i,Rock& r) const {
        return i<(s.last-s.first)/stride && game::ReadAt(s.first+i*stride,r) &&
               normalize(r.vertices,16) && normalize(r.planes,16);
    }
    bool resolve(uint64_t key,int& index,Rock& rock) const {
        Span s;
        if (!key || !list(s)) return false;
        index=find(session,key);
        return index>=0 && at(s,index,rock) && rock.key==key && rock.body!=-1;
    }
    // An earlier editor could pass a zero quaternion to placement. Use the
    // site's stored transform to select and move that rock if physics is invalid.
    bool editorPose(const Rock& rock,Pose& matrix) const {
        pose(&matrix,physics,rock.body);
        if (validPose(matrix)) return true;
        using namespace DirectX;
        auto q=XMLoadFloat4(&rock.savedRotation);
        if (!(std::abs(XMVectorGetX(XMVector4LengthSq(q))-1)<0.002f)) return false;
        XMFLOAT4X4 m;
        XMStoreFloat4x4(&m,XMMatrixRotationQuaternion(XMQuaternionNormalize(q)));
        for (int i=0;i<3;++i) {
            for (int j=0;j<4;++j) matrix.axis[i][j]=m.m[i][j];
            matrix.origin[i]=rock.savedOrigin[i];
        }
        matrix.origin[3]=0;
        return validPose(matrix);
    }
    bool faces(const Rock& rock,Planes& planes) const {
        if (!rock.vertices.valid(16,32) || !rock.planes.valid(16,64)) return false;
        if (rock.vertices.first!=rock.vertices.last) {
            planes.count=int((rock.planes.last-rock.planes.first)/16);
            return planes.count>=4 && game::CopyIn(rock.planes.first,planes.face,planes.count*16);
        }
        alignas(16) const float identity[4]={0,0,0,1};
        shapePlanes(&planes,rock.shape,rock.half,identity);
        return planes.count>=4 && planes.count<=64;
    }

    bool pick(Vec3 eye,Vec3 direction,double end,uint64_t& selected) const {
        Span s;
        selected=0;
        if (!list(s)) return false;
        for (size_t i=0;i<(s.last-s.first)/stride;++i) {
            Rock rock;
            if (!at(s,i,rock)) return false;
            if (!rock.key || rock.body==-1) continue;
            Pose matrix;
            if (!editorPose(rock,matrix)) continue;
            if (!nearRay(subtract(matrix.center(),eye),direction,end,rock.radius()+0.01)) continue;
            Planes planes;
            if (!faces(rock,planes)) return false;
            Vec3 origin=matrix.localVector(subtract(eye,matrix.center()));
            if (hullHit(planes.face,planes.count,origin,matrix.localVector(direction),end)) selected=rock.key;
        }
        return true;
    }
    // Native jaw processing uses a 1 cm point query. Verify it cannot include a second body.
    bool isolated(uint64_t key,Vec3 point) const {
        Span s;
        if (!list(s)) return false;
        for (size_t i=0;i<(s.last-s.first)/stride;++i) {
            Rock other;
            if (!at(s,i,other)) return false;
            if (other.key==key || other.body==-1) continue;
            Pose matrix;
            pose(&matrix,physics,other.body);
            Vec3 local=matrix.localVector(subtract(point,matrix.center()));
            double distance=std::sqrt(dot(local,local)), radius=other.radius();
            if (!std::isfinite(distance)||!std::isfinite(radius)||distance<=0.011) return false;
            if (distance>radius+0.001) continue;
            Planes planes;
            if (!faces(other,planes)) return false;
            bool outside=false;
            for (int f=0;f<planes.count;++f) {
                const auto& plane=planes.face[f];
                Vec3 n{plane.x,plane.y,plane.z};
                if (dot(n,local)>plane.d+0.001*std::sqrt(dot(n,n))) { outside=true; break; }
            }
            if (!outside) return false;
        }
        return true;
    }
    // Fit the rotated collision hull to the destination terrain. The preview
    // and the physics setter use these same vertices and this same origin.
    const char* fit(const Rock& rock, Pose& matrix, Vec3 target, float yaw, Points& points) const;
    const char* act(uint64_t key,int action,Vec3 target,int& pieces,float yaw=0);

    // One pass over the registry for the destroy brush: every boulder whose middle stands within `radius` of
    // `centre` across the ground (height ignored), split into the ones the brush may remove and the ones a machine,
    // belt or chain holds. `removable` holds every free key, uncapped, so the count is the true one; the first `show`
    // free rocks keep their record and pose for the preview, so drawing it needs no second lookup.
    struct Circle {
        std::vector<uint64_t> removable;
        size_t held=0;
        std::vector<std::pair<Rock,Pose>> shown;
    };
    static bool validRadius(double radius) {
        return std::isfinite(radius) && radius>=1 && radius<=50;
    }
    bool scan(Vec3 centre,double radius,Circle& out,size_t show=400) const {
        out.removable.clear(); out.shown.clear(); out.held=0;
        if (!finite(centre) || !validRadius(radius)) return false;
        Span s;
        if (!list(s)) return false;
        for (size_t i=0;i<(s.last-s.first)/stride;++i) {
            Rock rock;
            if (!at(s,i,rock)) return false;
            if (!rock.key || rock.body==-1) continue;
            Pose matrix;
            if (!editorPose(rock,matrix)) continue;
            Vec3 c=matrix.center();
            double dx=c.x-centre.x, dz=c.z-centre.z;
            if (dx*dx+dz*dz>radius*radius) continue;
            if (held(session,rock.body)) { ++out.held; continue; }
            out.removable.push_back(rock.key);
            if (out.shown.size()<show) out.shown.emplace_back(rock,matrix);
        }
        return true;
    }
    // Remove up to `budget` of the scanned keys, as Destroy removes one. Each is looked up again by its key just
    // before its removal, since a removal moves the others' places in the list, and its hold is checked again
    // there, since a machine may have taken it since the scan. Only removals count toward the budget, so rocks
    // held or gone since the scan never use it up. `held_` counts the ones newly found held.
    int destroy(const std::vector<uint64_t>& keys,size_t budget,int& held_) {
        held_=0;
        int gone=0;
        for (uint64_t key:keys) {
            if (size_t(gone)>=budget) break;
            int index; Rock rock;
            if (!resolve(key,index,rock)) continue;
            if (held(session,rock.body)) { ++held_; continue; }
            remove(session,size_t(index));
            if (find(session,key)<0) ++gone;
        }
        return gone;
    }
};
enum Action { Select,Move,Break,Destroy };

inline const char* World::fit(const Rock& rock,Pose& matrix,Vec3 target,float yaw,Points& points) const {
    if (!validPose(matrix) || !finite(target) || !std::isfinite(yaw)) return "Invalid placement.";
    double c=std::cos(yaw),s=std::sin(yaw);
    for (auto& axis:matrix.axis) {
        const double x=axis[0], z=axis[2];
        axis[0]=float(c*x+s*z); axis[2]=float(c*z-s*x);
    }
    if (!rock.vertices.valid(16,32)) return "Rock shape unavailable.";
    auto vertices=rock.vertices;
    if (counted) {
        vertices.last=(vertices.last-vertices.first)/16;
        vertices.cap=(vertices.cap-vertices.first)/16;
    }
    shapePoints(&points,rock.shape,rock.half,&vertices);
    if (points.count<4||points.count>32) return "Rock shape unavailable.";
    double x0,z0,x1,z1;
    if (!game::MapRect(x0,z0,x1,z1)) return "Site bounds unavailable.";
    double height=-std::numeric_limits<double>::infinity();
    for (int i=0;i<points.count;++i) {
        const float* v=points.point[i];
        Vec3 d=matrix.worldVector(v[0],v[1],v[2]);
        double x=target.x+d.x,z=target.z+d.z;
        float ground;
        if (!finite(d)) return "The rock has an invalid collision vertex.";
        if (!(x>=x0 && x<x1 && z>=z0 && z<z1)) return "The rock footprint crosses the site boundary.";
        if (!game::GroundHeight(x,z,ground) || !std::isfinite(ground)) return "Terrain height unavailable at the destination.";
        height=std::max(height,ground-d.y);
    }
    if (!std::isfinite(height)) return "Rock placement height unavailable.";
    matrix.origin[0]=target.x; matrix.origin[1]=height+0.015; matrix.origin[2]=target.z;
    return nullptr;
}

inline const char* World::act(uint64_t key,int action,Vec3 target,int& pieces,float yaw) {
    pieces=0;
    int index;
    Rock rock;
    if (!resolve(key,index,rock)) return "That rock is gone. Select another.";
    if (held(session,rock.body)) return "Release the rock from the machine, belt or chain first.";
    if (action==Destroy) {
        remove(session,size_t(index));
        return find(session,key)<0 ? "Destroyed the selected rock." : "Rock still present after removal.";
    }
    Pose matrix;
    if (action==Break) {
        pose(&matrix,physics,rock.body);
        if (!validPose(matrix)) return "Move the rock to restore its physics position before breaking.";
        if (!isolated(key,matrix.center())) return "Move the rock clear of its neighbor before breaking.";
        Span before{},after{};
        if (!game::ReadAt(queue,before)||!normalize(before,0x4e0)||!before.valid(0x4e0,200000)) return "Fragment queue unavailable.";
        Crush options;
        crush(session,matrix.origin,&options);
        if (!game::ReadAt(queue,after)||!normalize(after,0x4e0)||!after.valid(0x4e0,200000)) return "Crusher ran. Fragment count unavailable.";
        auto delta=int((after.last-after.first)/0x4e0)-int((before.last-before.first)/0x4e0);
        if (find(session,key)>=0) return "The crusher left this rock intact.";
        pieces=std::max(0,delta);
        return pieces ? "Broke the selected rock." : "Crusher removed the rock without queuing fragments.";
    }
    if (action!=Move || !finite(target)) return "Choose a point on the terrain.";
    if (!editorPose(rock,matrix)) return "Rock position or orientation unavailable.";
    Points points;
    if (auto reason=fit(rock,matrix,target,yaw,points)) return reason;
    alignas(32) double position[4]={matrix.origin[0],matrix.origin[1],matrix.origin[2],0};
    auto rotation=orientation(matrix);
    alignas(16) float q[4]={rotation.x,rotation.y,rotation.z,rotation.w};
    Span s;
    if (!list(s) || !resolve(key,index,rock)) return "Rock disappeared before placement.";
    uintptr_t record=s.first+size_t(index)*stride;
    // Same sequence as the game separating two settled rocks on this build.
    place(session,record,position,q);
    pose(&matrix,physics,rock.body);
    if (!validPose(matrix)) return "Game returned an invalid transform after placement.";
    Vec3 error=subtract(matrix.center(),{position[0],position[1],position[2]});
    if (!(dot(error,error)<0.0025)) return "The physics body did not reach the destination.";
    sync(session,record);
    contacts(session,record,&matrix);
    return "Moved the selected rock.";
}
}
