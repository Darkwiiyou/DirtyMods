#pragma once
#include "earthworks_math.h"
#include "../ui.h"
#include <iterator>
#include <cfloat>

namespace earth::buttons {
enum class Icon { None, Pile, Circle, Excavate, Rain, Restore, Replace, Spread, Flatten, Grade, Compact };

inline void CompactHint() {
    ui::Hint("%s", "Click or drag to compact exposed ground to 100% without changing its height.");
}

inline constexpr ImU32 gradeColors[]={
    IM_COL32(221,68,54,255), IM_COL32(74,131,217,255), IM_COL32(230,204,62,255), IM_COL32(82,166,87,255),
    IM_COL32(60,62,66,255), IM_COL32(152,100,197,255), IM_COL32(226,130,177,255), IM_COL32(88,199,207,255)
};

inline constexpr ImU32 materialColors[] = {
    IM_COL32(213,190,132,255), IM_COL32(140,137,128,255), IM_COL32(185,129,91,255),
    IM_COL32(63,69,69,255), IM_COL32(186,216,221,255), IM_COL32(236,236,227,255),
    IM_COL32(123,123,113,255), IM_COL32(163,150,123,255), IM_COL32(166,170,163,255),
    IM_COL32(112,90,64,255), IM_COL32(98,70,45,255), IM_COL32(163,152,124,255),
    IM_COL32(148,115,77,255), IM_COL32(216,209,192,255), IM_COL32(184,173,163,255),
    IM_COL32(161,94,62,255), IM_COL32(92,120,139,255), IM_COL32(134,77,54,255)
};
static_assert(std::size(materialColors)==std::size(materials));
inline constexpr ImU32 allColor=IM_COL32(202,196,176,255);

inline bool NumberEntry(double* value,float width,double step,double fastStep,const char* format="%.6g") {
    ui::Font font(ui::mono,ui::kMono);
    const float button=ImGui::GetFrameHeight(), gap=ImGui::GetStyle().ItemInnerSpacing.x;
    ImGui::SetNextItemWidth(std::max(1.0f,width-2*(button+gap)));
    bool changed=ImGui::InputDouble("##value",value,0,0,format);
    const double amount=ImGui::GetIO().KeyCtrl ? fastStep : step;
    ImGui::SameLine(0,gap);
    ImGui::PushItemFlag(ImGuiItemFlags_ButtonRepeat,true);
    if (ImGui::Button("-",{button,button})) { *value-=amount; changed=true; }
    ImGui::SameLine(0,gap);
    if (ImGui::Button("+",{button,button})) { *value+=amount; changed=true; }
    ImGui::PopItemFlag();
    return changed;
}

inline bool Number(const char* label,double* value,double step=1,double fastStep=10) {
    ImGui::PushID(label);
    ImGui::BeginGroup();
    ImGui::TextWrapped("%s",label);
    const bool changed=NumberEntry(value,ImGui::GetContentRegionAvail().x,step,fastStep);
    ImGui::EndGroup();
    ImGui::PopID();
    return changed;
}

struct RateControl {
    double start=1;
    float position=0;
    static double Rounded(double value) {
        return value<DBL_MAX/10 ? std::max(0.1,std::round(value*10)/10) : value;
    }
    bool Draw(const char* label,double* value) {
        ImGui::PushID(label);
        ImGui::BeginGroup();
        ImGui::TextWrapped("%s",label);
        ui::Font font(ui::mono,ui::kMono);
        const float s=ui::S(), gap=ImGui::GetStyle().ItemInnerSpacing.x;
        const float full=ImGui::GetContentRegionAvail().x, height=ImGui::GetFrameHeight();
        const float entry=std::min(88*s,full*0.28f)+2*(height+gap);
        const float width=std::max(1.0f,full-entry-gap);
        const ImVec2 a=ImGui::GetCursorScreenPos();
        ImGui::InvisibleButton("##relative_rate",{width,height});
        const float x0=a.x+5*s, x1=a.x+width-5*s, middle=(x0+x1)*0.5f;
        bool changed=false;
        if (ImGui::IsItemActivated()) start=std::isfinite(*value) && *value>0 ? *value : 1;
        if (ImGui::IsItemActive() && ImGui::GetIO().MouseDown[0] && x1>x0) {
            position=std::clamp((ImGui::GetIO().MousePos.x-middle)/((x1-x0)*0.5f),-1.0f,1.0f);
            if (std::abs(position)<0.035f) position=0;
            const double next=Rounded(start*std::exp2(position));
            if (std::isfinite(next) && next>0 && next!=*value) { *value=next; changed=true; }
        } else position=0;
        auto draw=ImGui::GetWindowDrawList();
        const float y=a.y+height*0.68f;
        draw->AddLine({x0,y},{x1,y},ui::Col(ui::kInk),s);
        for (int i=0;i<5;++i) {
            const float x=std::lerp(x0,x1,i/4.0f);
            draw->AddLine({x,y-5*s},{x,y+3*s},ui::Col(ui::kInk),s);
        }
        const float thumb=std::lerp(x0,x1,(position+1)*0.5f);
        draw->AddLine({thumb-2*s,y-10*s},{thumb+2*s,y+4*s},ui::Col(ui::kRed),3*s);
        if (ImGui::IsItemHovered()) ImGui::SetTooltip("Drag: 1/2x to 2x the starting density, rounded to 0.1. Release to centre.");
        ImGui::SameLine(0,gap);
        if (NumberEntry(value,entry,0.1,1,"%.1f")) {
            if (std::isfinite(*value) && *value>0) *value=Rounded(*value);
            changed=true;
        }
        ImGui::EndGroup();
        ImGui::PopID();
        return changed;
    }
};

inline void DrawIcon(ImDrawList* draw,ImVec2 origin,float size,Icon icon,ImU32 ink) {
    const auto p=[&](float x,float y) { return ImVec2(origin.x+x*size,origin.y+y*size); };
    const float line=1.6f*ui::S();
    switch (icon) {
    case Icon::Compact:
        draw->AddLine(p(0.5f,0.02f),p(0.5f,0.4f),ink,line);
        draw->AddTriangleFilled(p(0.5f,0.6f),p(0.25f,0.3f),p(0.75f,0.3f),ink);
        draw->AddLine(p(0.08f,0.7f),p(0.92f,0.7f),ink,line);
        draw->AddLine(p(0.08f,0.94f),p(0.92f,0.94f),ink,line);
        break;
    case Icon::Spread:
        draw->AddLine(p(0.5f,0.5f),p(0.05f,0.5f),ink,line);
        draw->AddLine(p(0.5f,0.5f),p(0.95f,0.5f),ink,line);
        draw->AddTriangleFilled(p(0,0.5f),p(0.3f,0.28f),p(0.3f,0.72f),ink);
        draw->AddTriangleFilled(p(1,0.5f),p(0.7f,0.28f),p(0.7f,0.72f),ink);
        break;
    case Icon::Flatten:
        draw->AddLine(p(0.08f,0.5f),p(0.92f,0.5f),ink,line);
        draw->AddLine(p(0.5f,0.05f),p(0.5f,0.95f),ink,line);
        draw->AddTriangleFilled(p(0.5f,0.48f),p(0.3f,0.2f),p(0.7f,0.2f),ink);
        draw->AddTriangleFilled(p(0.5f,0.52f),p(0.3f,0.8f),p(0.7f,0.8f),ink);
        break;
    case Icon::Grade:
        draw->AddLine(p(0.15f,0.2f),p(0.15f,0.95f),ink,line);
        draw->AddLine(p(0.85f,0.05f),p(0.85f,0.8f),ink,line);
        draw->AddLine(p(0.15f,0.65f),p(0.85f,0.35f),ink,line);
        draw->AddTriangleFilled(p(0.15f,0.2f),p(0.5f,0.2f),p(0.15f,0.45f),ink);
        break;
    case Icon::Pile:
        draw->AddTriangleFilled(p(0.08f,0.85f),p(0.5f,0.15f),p(0.92f,0.85f),ink);
        break;
    case Icon::Circle:
        draw->AddCircleFilled(p(0.5f,0.5f),size*0.4f,ink,20);
        break;
    case Icon::Excavate:
        draw->AddLine(p(0.75f,0.1f),p(0.35f,0.65f),ink,line);
        draw->AddLine(p(0.6f,0.05f),p(0.9f,0.25f),ink,line);
        draw->AddQuadFilled(p(0.25f,0.5f),p(0.55f,0.7f),p(0.35f,0.95f),p(0.05f,0.75f),ink);
        break;
    case Icon::Rain:
        draw->AddCircleFilled(p(0.25f,0.55f),size*0.2f,ink,16);
        draw->AddCircleFilled(p(0.48f,0.35f),size*0.27f,ink,16);
        draw->AddCircleFilled(p(0.75f,0.52f),size*0.22f,ink,16);
        draw->AddRectFilled(p(0.25f,0.48f),p(0.75f,0.75f),ink);
        break;
    case Icon::Restore:
        draw->PathArcTo(p(0.5f,0.5f),size*0.35f,-0.6f,4.2f,16);
        draw->PathStroke(ink,0,line);
        draw->AddTriangleFilled(p(0.08f,0.14f),p(0.42f,0.15f),p(0.25f,0.45f),ink);
        break;
    case Icon::Replace:
        draw->AddLine(p(0.1f,0.3f),p(0.85f,0.3f),ink,line);
        draw->AddTriangleFilled(p(1,0.3f),p(0.7f,0.08f),p(0.7f,0.52f),ink);
        draw->AddLine(p(0.15f,0.75f),p(0.9f,0.75f),ink,line);
        draw->AddTriangleFilled(p(0,0.75f),p(0.3f,0.53f),p(0.3f,0.97f),ink);
        break;
    default: break;
    }
}

struct Flow {
    float full=std::max(1.0f,ImGui::GetContentRegionAvail().x), used=0;

    bool Button(const char* label,bool selected,ImU32 color,Icon icon=Icon::None) {
        const float scale=ui::S(), gap=5*scale;
        char text[64]{};
        for (size_t i=0;label[i] && i+1<sizeof text;++i) {
            const char c=label[i]=='_' ? ' ' : label[i];
            text[i]=c>='a' && c<='z' ? char(c-'a'+'A') : c;
        }
        ui::Font font(ui::caps,ui::kCaps);
        const ImVec2 words=ImGui::CalcTextSize(text);
        const float iconWidth=icon==Icon::None ? 0 : 22*scale;
        const float width=std::min(full,std::ceil(words.x+24*scale+iconWidth));
        const float height=std::ceil(30*scale);
        if (used>0 && used+gap+width<=full) { ImGui::SameLine(0,gap); used+=gap; }
        else used=0;
        const ImVec2 a=ImGui::GetCursorScreenPos(), b(a.x+width,a.y+height);
        const bool clicked=ImGui::InvisibleButton(label,{width,height});
        used+=width;
        ImVec4 tint=ImGui::ColorConvertU32ToFloat4(color);
        const ImVec4 paper=ImGui::ColorConvertU32ToFloat4(ui::kPaperTop);
        const float strength=ImGui::IsItemHovered() ? 0.8f : 0.6f;
        tint.x=std::lerp(paper.x,tint.x,strength);
        tint.y=std::lerp(paper.y,tint.y,strength);
        tint.z=std::lerp(paper.z,tint.z,strength);
        const ImU32 ink=tint.x*0.2126f+tint.y*0.7152f+tint.z*0.0722f>0.46f ? ui::kInk : ui::kPaper;
        auto draw=ImGui::GetWindowDrawList();
        draw->AddRectFilled(a,b,ui::Col(ImGui::ColorConvertFloat4ToU32(tint)));
        draw->AddRect(a,b,ui::Col(ui::kInk),0,0,1.2f*scale);
        const float left=a.x+(width-words.x-iconWidth)*0.5f;
        draw->PushClipRect(a,b,true);
        if (icon!=Icon::None) DrawIcon(draw,{left,a.y+(height-16*scale)*0.5f},16*scale,icon,ui::Col(ink));
        draw->AddText({left+iconWidth,a.y+(height-words.y)*0.5f},ui::Col(ink),text);
        draw->PopClipRect();
        if (selected) ui::Underline(draw,a.x+5*scale,b.x-5*scale,b.y-3*scale);
        return clicked;
    }
};

// The palette never takes site IDs. Keep both rows in the same order even
// when a mix or replacement needs a different second material.
inline bool Materials(const char* label,int& selected,bool* all=nullptr,int first=-1) {
    ui::Sub(label);
    ImGui::PushID(label);
    Flow row;
    bool changed=false;
    if (selected==first) {
        selected=first==0 ? 1 : 0;
        changed=true;
    }
    if (all && row.Button("All",*all,allColor)) { *all=true; changed=true; }
    for (int i=0;i<int(std::size(materials));++i) {
        ImGui::BeginDisabled(i==first);
        if (row.Button(materials[i].name,(!all || !*all) && selected==i,materialColors[i])) {
            selected=i;
            if (all) *all=false;
            changed=true;
        }
        ImGui::EndDisabled();
    }
    ImGui::PopID();
    return changed;
}
}
