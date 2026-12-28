#pragma once
#include "destroy_brush.h"
#include "earthworks_rain.h"
#include "../ui.h"
#include "imgui.h"
#include <cstdio>

namespace removal {
inline bool controls(float& radius,int gone) {
    // Ctrl-click allows free text, including NaN. Disarm before processing the canvas.
    float requested=radius;
    ImGui::SliderFloat("Radius (m)",&requested,1.f,50.f,"%.1f");
    if (!validRadius(requested)) {
        ui::Toast("Brush deselected. Enter a radius from 1 to 50 m.");
        return false;
    }
    radius=requested;
    ui::Hint("Hold left mouse to delete without confirmation. Scroll to resize.");
    ImGui::Text("Deleted with this brush: %d",gone);
    return true;
}

inline bool scroll(float& radius,float wheel) {
    const float requested=radius+wheel*0.5f;
    if (!validRadius(radius) || !std::isfinite(requested)) return false;
    radius=std::clamp(requested,1.f,50.f);
    return true;
}

inline void ring(const earth::View& view,game::Vec3 hit,float radius) {
    auto draw=ImGui::GetBackgroundDrawList();
    ImVec2 prev{}; bool visible=false;
    const int n=std::clamp(int(radius*4),32,160);
    for (int i=0;i<=n;++i) {
        const double a=i*6.283185307179586/n, x=hit.x+radius*std::cos(a), z=hit.z+radius*std::sin(a);
        float y=float(hit.y); ImVec2 point{};
        if (!game::GroundHeight(x,z,y) || !std::isfinite(y)) y=float(hit.y);
        const bool next=view.project({x,y+0.05,z},point.x,point.y);
        if (visible && next) draw->AddLine(prev,point,IM_COL32(255,90,70,255),2.5f);
        visible=next; prev=point;
    }
}

inline void label(ImVec2 mouse,const char* noun,float radius,size_t count,size_t held) {
    char text[160];
    int len=std::snprintf(text,sizeof text,"%zu %s%s to remove  |  %.1f m",count,noun,count==1?"":"s",radius);
    if (count>previewLimit && len>0 && size_t(len)<sizeof text)
        len+=std::snprintf(text+len,sizeof text-len,"\n(showing the first %zu)",previewLimit);
    if (held && len>0 && size_t(len)<sizeof text)
        std::snprintf(text+len,sizeof text-len,"\n%zu held or attached, skipped",held);
    ImGui::GetForegroundDrawList()->AddText({mouse.x+14,mouse.y+6},IM_COL32(255,255,255,255),text);
}
}
