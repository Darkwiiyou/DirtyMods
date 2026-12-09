#pragma once
#include "earthworks_rain.h"
#include "pipe_placement.h"
#include "rock_world.h"
#include "imgui.h"
#include <array>

namespace placement {
struct Ghost {
    const earth::View& view;
    ImDrawList* draw=ImGui::GetBackgroundDrawList();
    static constexpr ImU32 edge=IM_COL32(92,249,189,235), fill=IM_COL32(72,222,165,55);
    bool screen(game::Vec3 p, ImVec2& s) const { return view.project(p,s.x,s.y); }
    static game::Vec3 vertex(const rocks::Pose& pose,double x,double y,double z) {
        auto d=pose.worldVector(x,y,z), c=pose.center(); return {c.x+d.x,c.y+d.y,c.z+d.z};
    }
    void line(game::Vec3 a,game::Vec3 b) const {
        ImVec2 u,v; if (screen(a,u)&&screen(b,v)) draw->AddLine(u,v,edge,1.8f);
    }
    void quad(game::Vec3 a,game::Vec3 b,game::Vec3 c,game::Vec3 d) const {
        ImVec2 p,q,r,s;
        if (screen(a,p)&&screen(b,q)&&screen(c,r)&&screen(d,s))
            draw->AddQuadFilled(p,q,r,s,fill);
    }
    void direction(const rocks::Pose& m,double length) const {
        auto tip=vertex(m,length,0,0);
        line(m.center(),tip);
        for (int sign:{-1,1}) line(tip,vertex(m,length*.77,0,sign*length*.15));
    }
    void pipe(const rocks::Pose& m,PipeSize size) const {
        constexpr int slices=24;
        const double half=size.length*.5,r=size.radius();
        for(int i=0;i<slices;++i) {
            const double a=i*6.283185307/slices,b=(i+1)*6.283185307/slices;
            auto rim=[&](double along,double t,double rad) {return pipePoint(m,along,rad*std::cos(t),rad*std::sin(t));};
            auto p=rim(-half,a,r),q=rim(-half,b,r),s=rim(half,a,r),t=rim(half,b,r);
            quad(p,q,t,s); line(p,q); line(s,t);
            line(rim(-half,a,size.bore*.5),rim(-half,b,size.bore*.5));
            line(rim(half,a,size.bore*.5),rim(half,b,size.bore*.5));
            if(i%6==0) line(p,s);
        }
        auto tip=pipePoint(m,half);
        line(m.center(),tip);
        for (int sign:{-1,1}) line(tip,pipePoint(m,half*.77,0,sign*half*.15));
    }
    void hull(const rocks::Pose& m,const rocks::Points& points) const {
        // Convex silhouette of the actual collision vertices in screen space.
        std::array<ImVec2,32> projected{};
        int n=0;
        for(int i=0;i<points.count;++i) {
            auto v=points.point[i]; ImVec2 p;
            if (screen(vertex(m,v[0],v[1],v[2]),p)) projected[n++]=p;
        }
        if(n<3) return;
        std::sort(projected.begin(),projected.begin()+n,[](auto a,auto b){return a.x<b.x || (a.x==b.x && a.y<b.y);});
        auto turn=[](auto a,auto b,auto c){return (b.x-a.x)*(c.y-a.y)-(b.y-a.y)*(c.x-a.x);};
        ImVec2 poly[64]; int k=0;
        for(int i=0;i<n;++i) {
            while(k>=2 && turn(poly[k-2],poly[k-1],projected[i])<=0) --k;
            poly[k++]=projected[i];
        }
        const int lower=k;
        for(int i=n-2;i>=0;--i) {
            while(k>lower && turn(poly[k-2],poly[k-1],projected[i])<=0) --k;
            poly[k++]=projected[i];
        }
        if (--k<3) return;
        draw->AddConvexPolyFilled(poly,k,fill);
        draw->AddPolyline(poly,k,edge,ImDrawFlags_Closed,2.f);
    }
    void attachment(rocks::Pose m,int item) const {
        // Approximate stock attachment envelopes in metres. X across, Z along.
        constexpr float bounds[][6]={{-.8f,0,-.4f,.8f,1.2f,1.6f}, // forks
            {-.47f,-.26f,-.30f,.47f,.90f,2.47f},{-.61f,-1.31f,-.30f,.61f,1.31f,1.70f},
            {-1.19f,-.49f,-.30f,1.19f,1.12f,1.38f},{-.74f,-.44f,-.26f,.74f,1.20f,1.86f},
            {-1.60f,-.04f,-.40f,1.60f,1.f,1.69f},{-1.58f,-.06f,-.45f,1.58f,1.59f,1.62f}};
        const auto& b=bounds[item-2];
        game::Vec3 p[8];
        for(int i=0;i<8;++i) p[i]=vertex(m,b[(i&1)?3:0],b[(i&2)?4:1],b[(i&4)?5:2]);
        quad(p[0],p[1],p[5],p[4]);
        for(int i=0;i<8;++i) for(int bit : {1,2,4}) if(!(i&bit)) line(p[i],p[i|bit]);
        direction(m,1);
    }
    void tree(const rocks::Pose& m,int kind,float scale) const {
        constexpr float species[][3]={{14,2.4f,4.5f},{11,2.6f,4},{16,5.5f,5}};
        double h=species[kind][0]*scale,r=species[kind][1]*scale,base=species[kind][2]*scale;
        auto top=vertex(m,0,h,0), trunk=vertex(m,0,base,0);
        line(m.center(),trunk);
        for(int i=0;i<12;++i) {
            double a=i*6.283185307/12,b=(i+1)*6.283185307/12;
            auto crown=[&](double t){return vertex(m,r*std::cos(t),kind==0?base:(base+h)*.5,r*std::sin(t));};
            line(crown(a),crown(b)); if(i%3==0){line(crown(a),top);line(crown(a),trunk);}
        }
        direction(m,r);
    }
};
}
