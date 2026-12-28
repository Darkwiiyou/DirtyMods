// Build against the actual ImGui, widget and key objects from build.bat.
#include "../src/ui.h"
#include "../src/keys.h"
#include "../src/settings.h"
#include "../src/features/overlay.cpp"
#include "../src/features/earthworks_buttons.h"
#include "imgui_internal.h"
#include <windows.h>
#include <cassert>
#include <cmath>
#include <cstdio>
#include <map>
#include <string>

static std::map<std::string,float> saved;
namespace settings {
    int I(const char* key,int def) { return int(F(key,float(def))); }
    float F(const char* key,float initial) { return saved.count(key) ? saved.at(key) : initial; }
    float F(const char* key,float initial,float lo,float hi) {
        float value=F(key,initial);
        return std::isfinite(value) && value>=lo && value<=hi ? value : initial;
    }
    bool B(const char* key,bool initial) { return F(key,initial)!=0; }
    void Set(const char* key,float v) { saved[key]=v; }
    void Set(const char* key,bool v) { saved[key]=float(v); }
    void Flush() {}
}

static bool canvas=false;
namespace earth { bool BrushCanvasActive() { return canvas; } }
namespace rocks { bool CanvasActive() { return canvas; } }
namespace game {
    uintptr_t Session() { return 1; }
    int Seat() { return -1; }
    bool Camera(Vec3&,float& yaw,float& pitch,float*) { yaw=pitch=0; return true; }
    size_t MachineCount() { return 0; }
    size_t PlayerMachine() { return 0; }
    uintptr_t Machine(size_t) { return 0; }
    bool MachineName(size_t,char*,size_t) { return false; }
    bool MachinePos(size_t,Vec3&) { return false; }
}
namespace tp {
    bool PlayerPos(game::Vec3&) { return false; }
    void Pretty(const char* raw,char* out,size_t n) { snprintf(out,n,"%s",raw); }
}

static void DrawHud(HudOverlay& hud) {
    ImGui::NewFrame();
    ui::BeginHud();
    const auto anchor=ui::HudAnchor();
    hud.Overlay();
    assert(hud.hudPosition.x>=10 && hud.hudPosition.y>=10);
    const auto display=ImGui::GetIO().DisplaySize;
    assert(hud.hudPosition.x+hud.hudSize.x<=display.x-10);
    assert(hud.hudPosition.y+hud.hudSize.y<=display.y-10);
    if (hud.placed) assert(ui::HudAnchor().y==anchor.y);
    else if (hud.bottom || canvas) assert(ui::HudAnchor().y<anchor.y-hud.hudSize.y);
    bool paper=false;
    for (auto& vertex:ImGui::GetBackgroundDrawList()->VtxBuffer) {
        if (vertex.col!=ui::kPaperTop && vertex.col!=ui::kPaperBot) continue;
        paper=true;
        assert(vertex.pos.x>=hud.hudPosition.x && vertex.pos.x<=hud.hudPosition.x+hud.hudSize.x);
        assert(vertex.pos.y>=hud.hudPosition.y && vertex.pos.y<=hud.hudPosition.y+hud.hudSize.y);
    }
    assert(paper);
    ImGui::Render();
}

static void CheckPlacement() {
    HudOverlay hud;
    hud.LoadSettings();
    assert(!hud.placed && hud.bottom);
    DrawHud(hud);
    assert(hud.hudPosition.x==std::round(12*ui::S()));
    hud.bottom=false;
    DrawHud(hud);
    assert(hud.hudPosition.y==10);
    canvas=true;
    DrawHud(hud);
    assert(hud.hudPosition.x==std::round(12*ui::S()));
    hud.placed=true;
    for (auto x:{0.f,0.5f,1.f}) for (auto y:{0.f,0.5f,1.f}) {
        hud.placement={x,y};
        DrawHud(hud);
        auto display=ImGui::GetIO().DisplaySize;
        if (x==0.5f) assert(std::abs(hud.hudPosition.x+hud.hudSize.x/2-display.x/2)<=0.5f);
        if (y==0.5f) assert(std::abs(hud.hudPosition.y+hud.hudSize.y/2-display.y/2)<=0.5f);
        if (x==0) assert(hud.hudPosition.x==10);
        if (y==0) assert(hud.hudPosition.y==10);
        if (x==1) assert(hud.hudPosition.x+hud.hudSize.x==display.x-10);
        if (y==1) assert(hud.hudPosition.y+hud.hudSize.y==display.y-10);
    }
    hud.placement={0.5f,0.5f};
    hud.SaveSettings();
    HudOverlay restored;
    restored.LoadSettings();
    assert(restored.placed && restored.placement.x==0.5f && restored.placement.y==0.5f);
    for (auto display:{ImVec2(960,540),ImVec2(1920,1080),ImVec2(2560,1440)}) {
        ImGui::GetIO().DisplaySize=display;
        for (auto best:{0.,30.}) {
            restored.best=best;
            DrawHud(restored);
            assert(std::abs(restored.hudPosition.x+restored.hudSize.x/2-display.x/2)<=0.5f);
            assert(std::abs(restored.hudPosition.y+restored.hudSize.y/2-display.y/2)<=0.5f);
        }
    }
    canvas=false;
    saved["hud.x"]=NAN; saved["hud.y"]=5;
    restored.LoadSettings();
    assert(restored.placement.x==0 && restored.placement.y==1);
    saved.clear();
}

static void CheckPixelSlider() {
    float value=500;
    ImRect plus,minus,ruler;
    auto frame=[&]() {
        ImGui::NewFrame();
        ImGui::SetNextWindowPos({30,30});
        ImGui::SetNextWindowSize({540*ui::S(),200*ui::S()});
        ImGui::Begin("Slider test",nullptr,ImGuiWindowFlags_NoSavedSettings|ImGuiWindowFlags_NoDecoration);
        float full=ImGui::GetContentRegionAvail().x;
        ui::PixelSlider("Horizontal",&value,10,990);
        plus={ImGui::GetItemRectMin(),ImGui::GetItemRectMax()};
        float width=std::floor(full*0.36f),gap=5*ui::S();
        ruler={{plus.Min.x-gap-width,plus.Min.y},{plus.Min.x-gap,plus.Max.y}};
        minus={{ruler.Min.x-gap-plus.GetWidth(),plus.Min.y},{ruler.Min.x-gap,plus.Max.y}};
        ImGui::End();
        ImGui::Render();
    };
    auto click=[&](ImVec2 p,int button) {
        auto& io=ImGui::GetIO();
        io.AddMousePosEvent(p.x,p.y); frame();
        io.AddMouseButtonEvent(button,true); frame();
        io.AddMouseButtonEvent(button,false); frame();
    };
    frame(); frame();
    click(plus.GetCenter(),0); assert(value==501);
    click(minus.GetCenter(),0); assert(value==500);
    click(minus.GetCenter(),0); assert(value==499);
    click(ruler.GetCenter(),0); assert(value==500);
    click({ruler.GetCenter().x+3*ui::S(),ruler.GetCenter().y},0); assert(value==500);
    value=750;
    click(ruler.GetCenter(),1); assert(value==500);
    value=990;
    click(plus.GetCenter(),0); assert(value==990);
    value=10;
    click(minus.GetCenter(),0); assert(value==10);
    click({ruler.Min.x+1,ruler.GetCenter().y},0); assert(value==10);
    click({ruler.Max.x-1,ruler.GetCenter().y},0); assert(value==990);
}
static void CheckEarthworkButtons() {
    for (float width : {260.f,380.f}) {
        ImGui::NewFrame();
        ImGui::SetNextWindowPos({20,20});
        ImGui::SetNextWindowSize({width*ui::S(),700*ui::S()});
        ImGui::Begin("##earthwork_button_check",nullptr,ImGuiWindowFlags_NoSavedSettings);
        const float left=ImGui::GetCursorScreenPos().x, full=ImGui::GetContentRegionAvail().x;
        const char* brushes[]={"Pile","Circle","Excavate","Rain","Restore","Replace","Spread","Flatten","Grade","Compact"};
        float firstY=0, lastY=0, pileWidth=0, digWidth=0;
        {
            earth::buttons::Flow row;
            for (int i=0;i<int(std::size(brushes));++i) {
                row.Button(brushes[i],i==2,ui::kPaperTop,static_cast<earth::buttons::Icon>(i+1));
                const auto a=ImGui::GetItemRectMin(), b=ImGui::GetItemRectMax();
                assert(a.x>=left-1 && b.x<=left+full+1);
                if (i==0) { firstY=a.y; pileWidth=b.x-a.x; }
                if (i==2) digWidth=b.x-a.x;
                lastY=a.y;
            }
        }
        assert(lastY>firstY && digWidth>pileWidth);
        // Exercise the selected brush's actual formatter, including the literal percent sign.
        ImGui::LogToBuffer();
        earth::buttons::CompactHint();
        assert(std::string(ImGui::GetCurrentContext()->LogBuffer.c_str()).find("100% without changing its height.")!=std::string::npos);
        ImGui::LogFinish();
        ui::Sub("Grade sticks");
        {
            earth::buttons::Flow row;
            row.Button("Closest",true,earth::buttons::allColor);
            const char* colors[]={"Red","Blue","Yellow","Green","Black","Purple","Pink","Cyan"};
            for (int i=0;i<8;++i) {
                row.Button(colors[i],false,earth::buttons::gradeColors[i]);
                assert(ImGui::GetItemRectMin().x>=left-1 && ImGui::GetItemRectMax().x<=left+full+1);
            }
        }
        ui::Sub("Materials");
        {
            earth::buttons::Flow row;
            for (size_t i=0;i<std::size(earth::materials);++i) {
                row.Button(earth::materials[i].name,i==3,earth::buttons::materialColors[i]);
                const auto a=ImGui::GetItemRectMin(), b=ImGui::GetItemRectMax();
                assert(a.x>=left-1 && b.x<=left+full+1);
            }
        }
        double amount=-1;
        earth::buttons::Number("Metric tons per hold (-1 = infinite)",&amount);
        assert(ImGui::GetItemRectMin().x>=left-1 && ImGui::GetItemRectMax().x<=left+full+1);
        earth::buttons::RateControl rate;
        amount=1;
        rate.Draw("Metric tons/s",&amount);
        assert(ImGui::GetItemRectMin().x>=left-1 && ImGui::GetItemRectMax().x<=left+full+1);
        ImGui::End();
        ImGui::Render();
    }
}

static void CheckMaterialPalette() {
    // Measure the full catalogue, then click those positions in the shipping
    // widget. The UI fixture supplies no site material table or ledgers.
    static_assert(std::size(earth::materials)==18);
    ImVec2 centres[18]{};
    auto& io=ImGui::GetIO();
    const struct { const char* label; bool withAll; int first; } rows[]={
        {"Material",false,-1},{"From material",true,-1},{"To material",false,1},{"Second material",false,1}
    };
    for (const auto& [label,withAll,first] : rows) {
        int selected=1;
        bool all=withAll;
        auto frame=[&](bool measure=false) {
            ImGui::NewFrame();
            ImGui::SetNextWindowPos({20,20});
            ImGui::SetNextWindowSize({380*ui::S(),700*ui::S()});
            ImGui::Begin("##palette",nullptr,ImGuiWindowFlags_NoSavedSettings|ImGuiWindowFlags_NoDecoration);
            if (measure) {
                ui::Sub(label);
                earth::buttons::Flow row;
                if (withAll) row.Button("All",true,earth::buttons::allColor);
                for (int i=0;i<18;++i) {
                    row.Button(earth::materials[i].name,false,earth::buttons::materialColors[i]);
                    centres[i]=ImRect(ImGui::GetItemRectMin(),ImGui::GetItemRectMax()).GetCenter();
                }
            } else earth::buttons::Materials(label,selected,withAll ? &all : nullptr,first);
            ImGui::End();
            ImGui::Render();
        };
        frame(true);
        frame();
        for (int i=0;i<18;++i) {
            const int previous=selected;
            io.AddMousePosEvent(centres[i].x,centres[i].y); frame();
            io.AddMouseButtonEvent(0,true); frame();
            io.AddMouseButtonEvent(0,false); frame();
            assert(!all && selected==(first==i ? previous : i));
        }
    }
}
static void CheckRateControl() {
    double value=8;
    earth::buttons::RateControl control;
    ImRect slider,entry,minus,plus;
    auto frame=[&]() {
        ImGui::NewFrame();
        ImGui::SetNextWindowPos({30,30});
        ImGui::SetNextWindowSize({380*ui::S(),180*ui::S()});
        ImGui::Begin("Rate control",nullptr,ImGuiWindowFlags_NoSavedSettings|ImGuiWindowFlags_NoDecoration);
        ImVec2 p=ImGui::GetCursorScreenPos();
        const float full=ImGui::GetContentRegionAvail().x;
        float height;
        { ui::Font font(ui::mono,ui::kMono); height=ImGui::GetFrameHeight(); }
        const float gap=ImGui::GetStyle().ItemInnerSpacing.x;
        const float entryWidth=std::min(88*ui::S(),full*0.28f)+2*(height+gap);
        const float width=full-entryWidth-gap;
        control.Draw("Metric tons/s",&value);
        const float bottom=ImGui::GetItemRectMax().y;
        slider={{p.x,bottom-height},{p.x+width,bottom}};
        entry={{slider.Max.x+gap,slider.Min.y},{p.x+full-2*(height+gap),bottom}};
        minus={{entry.Max.x+gap,slider.Min.y},{entry.Max.x+gap+height,bottom}};
        plus={{minus.Max.x+gap,slider.Min.y},{p.x+full,bottom}};
        assert(entry.GetWidth()<=88*ui::S()+1 && plus.Max.x<=p.x+full+1);
        assert(entry.Min.x>slider.Max.x && minus.Min.x>entry.Max.x && plus.Min.x>minus.Max.x);
        ImGui::End(); ImGui::Render();
    };
    auto& io=ImGui::GetIO();
    auto point=[&](float fraction) {
        float x=std::lerp(slider.Min.x+5*ui::S(),slider.Max.x-5*ui::S(),fraction);
        if (fraction==0) x-=2;
        if (fraction==1) x+=2;
        io.AddMousePosEvent(x,slider.GetCenter().y);
        frame();
    };
    frame();frame();
    point(0.5f); io.AddMouseButtonEvent(0,true);frame();
    point(0); assert(std::abs(value-4)<0.01);
    frame();assert(std::abs(value-4)<0.01); // Holding still never multiplies again.
    io.AddMouseButtonEvent(0,false);frame();
    assert(control.position==0 && std::abs(value-4)<0.01);
    point(0.5f);io.AddMouseButtonEvent(0,true);frame();
    point(1);assert(std::abs(value-8)<0.01);
    io.AddMouseButtonEvent(0,false);frame();
    assert(control.position==0 && std::abs(value-8)<0.01);
    point(0.5f);io.AddMouseButtonEvent(0,true);frame();
    point(1);assert(std::abs(value-16)<0.01);
    io.AddMouseButtonEvent(0,false);frame();
    assert(control.position==0);
    io.AddMousePosEvent(plus.GetCenter().x,plus.GetCenter().y);frame();
    io.AddMouseButtonEvent(0,true);frame();io.AddMouseButtonEvent(0,false);frame();
    assert(std::abs(value-16.1)<0.01);
    io.AddMousePosEvent(minus.GetCenter().x,minus.GetCenter().y);frame();
    io.AddMouseButtonEvent(0,true);frame();io.AddMouseButtonEvent(0,false);frame();
    assert(std::abs(value-16)<0.01);
    point(0.5f);io.AddMouseButtonEvent(0,true);frame();
    point(0.7f);
    assert(std::abs(value*10-std::round(value*10))<1e-8);
    io.AddMouseButtonEvent(0,false);frame();assert(control.position==0);
}

int main() {
    ImGui::CreateContext();
    auto& io=ImGui::GetIO();
    io.IniFilename=nullptr;
    unsigned char* pixels; int w,h;
    io.Fonts->GetTexDataAsRGBA32(&pixels,&w,&h);
    saved["key.flymouse"]=VK_F7;
    assert(keys::Vk(keys::FlyMouse)==VK_F7 && keys::Default(keys::FlyMouse)==VK_OEM_3);
    keys::Set(keys::FlyMouse,keys::Vk(keys::Menu));
    assert(keys::Vk(keys::Menu)==VK_F6 && keys::Vk(keys::FlyMouse)==VK_F7);
    keys::Set(keys::FlyMouse,VK_OEM_3);
    assert(saved.at("key.flymouse")==VK_OEM_3);
    for (auto size : {ImVec2(960,540),ImVec2(1920,1080),ImVec2(2560,1440)}) {
        io.DisplaySize=size;
        for(int i=0;i<3;++i) {
            ImGui::NewFrame();
            ImGui::GetStyle().FontScaleMain=size.y>1080?1.25f:1.f;
            ui::BeginHud();
            auto lower=ui::HudAnchor();
            assert(lower.x>0 && lower.x<24 && lower.y<size.y && lower.y>size.y-24);
            ui::ReserveHud(48);
            auto brush=ui::HudAnchor();
            assert(brush.x==lower.x && brush.y<lower.y-48);
            ui::ReserveHud(112);
            auto toast=ui::HudAnchor();
            ui::Toast("Restored test surface");
            ui::DrawToasts();
            auto list=ImGui::GetForegroundDrawList();
            assert(list->VtxBuffer.Size>0);
            for(auto& v:list->VtxBuffer) {
                assert(v.pos.x>=0 && v.pos.x<size.x && v.pos.y>=0 && v.pos.y<=toast.y+5);
            }
            ImGui::Render();
        }
    }
    for (float scale:{1.f,1.25f}) {
        ImGui::GetIO().DisplaySize={1920,1080};
        ImGui::GetStyle().FontScaleMain=scale;
        CheckPlacement();
        CheckPixelSlider();
        CheckEarthworkButtons();
        CheckMaterialPalette();
        CheckRateControl();
    }
    puts("Compact hint rendered with literal 100% at both UI scales.");
    puts("All 18 Earthworks material buttons, paired choices, number fields and rate drags passed at both UI scales.");
    ImGui::DestroyContext();
    puts("Saved keys, menu-key protection and bottom-left tool/toast stacking passed at 960x540, 1920x1080 and 2560x1440.");
    puts("HUD placement, centre snapping, one-pixel buttons, bounds, resize and saved placement passed at both UI scales.");
}

