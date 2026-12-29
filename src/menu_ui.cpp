// Actual in-game window using Mod Loader 4.1.6's Dear ImGui 1.92.9 docking context.
#include "menu_ui.h"
#include "imgui.h"
#include "imgui_internal.h"
#ifndef TRACKIR_GNU_CRT
extern "C" int TrackGuiRuntimeInit(const MLApi*){return 1;}
#endif
static ImGuiContext* lastContext;
static ImGuiMemAllocFunc lastAlloc;
static ImGuiMemFreeFunc lastFree;
static void* lastUser;
static const ImVec4 ink(0.13f,0.12f,0.10f,1.f);
static const ImVec4 muted(0.35f,0.32f,0.26f,1.f);
static const ImVec4 paper(0.96f,0.93f,0.86f,1.f);
static const ImVec4 panel(0.89f,0.85f,0.76f,1.f);
static const ImVec4 accent(0.22f,0.40f,0.33f,1.f);
static const ImVec4 highlight(0.31f,0.53f,0.44f,1.f);
static void Section(const char* label){ImGui::Spacing();ImGui::TextColored(accent,"%s",label);ImGui::Separator();}
static void Row(const char* name,int i,int inv,const TrackMenuModel* m,TrackMenuResult* r,float k){
    ImGui::PushID(i);
    ImGui::AlignTextToFramePadding();ImGui::TextUnformatted(name);
    ImGui::SameLine(180*k);
    ImGui::SetNextItemWidth(-116*k);
    int v=m->value[i];
    if(ImGui::SliderInt("##gain",&v,0,200,"%d%%",ImGuiSliderFlags_AlwaysClamp|ImGuiSliderFlags_NoInput)){
        r->changed|=1u<<i;r->value[i]=v;
    }
    ImGui::SameLine();
    bool b=m->value[inv]!=0;
    if(ImGui::Checkbox("Invert",&b)){r->changed|=1u<<inv;r->value[inv]=b;}
    ImGui::PopID();
}
static void Limit(const char* name,int i,int cap,const TrackMenuModel* m,TrackMenuResult* r,float k){
    ImGui::PushID(i);
    ImGui::AlignTextToFramePadding();ImGui::TextUnformatted(name);
    ImGui::SameLine(180*k);
    ImGui::SetNextItemWidth(-116*k);
    int v=m->value[i];
    if(ImGui::SliderInt("##limit",&v,0,cap,"%d cm",ImGuiSliderFlags_AlwaysClamp|ImGuiSliderFlags_NoInput)){
        r->changed|=1u<<i;r->value[i]=v;
    }
    ImGui::PopID();
}
extern "C" int TrackMenuDraw(const MLImGui* g,const TrackMenuModel* m,TrackMenuResult* r){
    if(!g||!g->context||!g->alloc||!g->free||!m||!r)return 0;
    if(lastContext!=g->context||lastAlloc!=g->alloc||lastFree!=g->free||lastUser!=g->user){
        ImGui::SetAllocatorFunctions(g->alloc,g->free,g->user);
        lastContext=(ImGuiContext*)g->context;lastAlloc=g->alloc;lastFree=g->free;lastUser=g->user;
    }
    ImGui::SetCurrentContext((ImGuiContext*)g->context);
    // Verify that the shared context is in a live frame before touching it.
    if(!lastContext->WithinFrameScope||!ImGui::GetIO().Fonts)return 0;
    float k=g->scale>0.6f&&g->scale<3.0f?g->scale:1.f;
    ImGuiIO& io=ImGui::GetIO();
    if(io.DisplaySize.x<100||io.DisplaySize.y<100)return 0;
    const float w=ImMin(650*k,io.DisplaySize.x-24*k);
    const float h=ImMin(850*k,io.DisplaySize.y-32*k);
    ImGui::SetNextWindowSize(ImVec2(w,h),ImGuiCond_Appearing);
    ImGui::SetNextWindowSizeConstraints(ImVec2(ImMin(500*k,w),ImMin(400*k,h)),ImVec2(io.DisplaySize.x-8,io.DisplaySize.y-8));
    ImGui::SetNextWindowPos(ImVec2(io.DisplaySize.x*.5f,io.DisplaySize.y*.5f),ImGuiCond_Appearing,ImVec2(.5f,.5f));
    ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding,ImVec2(20*k,14*k));
    ImGui::PushStyleVar(ImGuiStyleVar_ItemSpacing,ImVec2(10*k,8*k));
    ImGui::PushStyleVar(ImGuiStyleVar_FramePadding,ImVec2(8*k,5*k));
    ImGui::PushStyleVar(ImGuiStyleVar_WindowRounding,5*k);
    ImGui::PushStyleVar(ImGuiStyleVar_FrameRounding,3*k);
    ImGui::PushStyleVar(ImGuiStyleVar_GrabRounding,3*k);
    ImGui::PushStyleVar(ImGuiStyleVar_WindowBorderSize,1*k);
    ImGui::PushStyleColor(ImGuiCol_Text,ink);
    ImGui::PushStyleColor(ImGuiCol_TextDisabled,muted);
    ImGui::PushStyleColor(ImGuiCol_WindowBg,paper);
    ImGui::PushStyleColor(ImGuiCol_TitleBg,panel);
    ImGui::PushStyleColor(ImGuiCol_TitleBgActive,panel);
    ImGui::PushStyleColor(ImGuiCol_Border,ImVec4(.67f,.60f,.48f,1));
    ImGui::PushStyleColor(ImGuiCol_FrameBg,panel);
    ImGui::PushStyleColor(ImGuiCol_FrameBgHovered,ImVec4(.81f,.82f,.72f,1));
    ImGui::PushStyleColor(ImGuiCol_FrameBgActive,ImVec4(.76f,.79f,.67f,1));
    ImGui::PushStyleColor(ImGuiCol_Button,panel);
    ImGui::PushStyleColor(ImGuiCol_ButtonHovered,ImVec4(.78f,.81f,.7f,1));
    ImGui::PushStyleColor(ImGuiCol_ButtonActive,ImVec4(.69f,.76f,.62f,1));
    ImGui::PushStyleColor(ImGuiCol_CheckMark,accent);
    ImGui::PushStyleColor(ImGuiCol_SliderGrab,accent);
    ImGui::PushStyleColor(ImGuiCol_SliderGrabActive,highlight);
    ImGui::PushStyleColor(ImGuiCol_Separator,ImVec4(.72f,.66f,.55f,1));
    ImGui::PushStyleColor(ImGuiCol_ScrollbarBg,paper);
    ImGui::PushStyleColor(ImGuiCol_ScrollbarGrab,ImVec4(.65f,.64f,.56f,1));
    ImGui::PushStyleColor(ImGuiCol_ScrollbarGrabHovered,accent);
    ImGui::PushStyleColor(ImGuiCol_ScrollbarGrabActive,highlight);
    bool open=true;
    if(ImGui::Begin("TrackIR 5 - Settings###DirtTownTrackIRSettings",&open,ImGuiWindowFlags_NoDocking|ImGuiWindowFlags_NoSavedSettings|ImGuiWindowFlags_NoCollapse)){
        // Loader style uses game font; explicitly use its regular face at our intended scale.
        ImFont* f=(ImFont*)g->font_regular;
        bool fontPushed=false;
        if(f){float fs=ImGui::GetStyle().FontScaleMain*ImGui::GetStyle().FontScaleDpi;if(fs<.05f)fs=1.f;ImGui::PushFont(f,16*k/fs);fontPushed=true;}
        ImGui::TextColored(!m->hookReady?ImVec4(.67f,.13f,.10f,1):m->active?accent:muted,"%s",!m->hookReady?"Camera unavailable":m->active?"Tracking active":"Tracking off");
        ImGui::SameLine();
        ImGui::BeginDisabled(!m->hookReady);
        if(ImGui::Button(m->active?"Stop tracking":"Start tracking"))r->toggle=1;
        ImGui::EndDisabled();
        ImGui::SameLine();
        ImGui::BeginDisabled(!m->active);
        if(ImGui::Button("Recenter"))r->recenter=1;
        ImGui::EndDisabled();
        Section("Head tracking");
        Row("Horizontal look",0,6,m,r,k);
        Row("Vertical look",1,7,m,r,k);
        Row("Lean forward / back",2,8,m,r,k);
        Row("Raise / lower head",3,9,m,r,k);
        Section("Cab height limits");
        Limit("Maximum up",4,40,m,r,k);
        Limit("Maximum down",5,20,m,r,k);
        Section("Sideways lean");
        bool enabled=m->value[14]!=0;
        if(ImGui::Checkbox("Enable sideways movement",&enabled)){
            r->changed|=1u<<14;r->value[14]=enabled;
        }
        ImGui::BeginDisabled(!enabled);
        Row("Sideways sensitivity",10,13,m,r,k);
        Limit("Maximum left / right",11,40,m,r,k);
        Limit("Deadzone",12,5,m,r,k);
        ImGui::EndDisabled();
        Section("Joystick buttons");
        for(int i=0;i<2;i++){
            ImGui::PushID(100+i);
            ImGui::TextUnformatted(i==0?"Toggle tracking":"Recenter");
            ImGui::SameLine(180*k);
            if(m->learning==i){
                ImGui::TextColored(accent,"Press joystick button...");
                ImGui::SameLine();if(ImGui::Button("Cancel"))r->cancel=1;
            }else{
                ImGui::BeginDisabled(m->learning>=0);
                if(ImGui::Button("Learn",ImVec2(76*k,0)))r->learn=i+1;
                ImGui::SameLine();if(ImGui::Button("Clear",ImVec2(76*k,0)))r->clear=i+1;
                ImGui::EndDisabled();
            }
            ImGui::SetCursorPosX(180*k);
            ImGui::TextWrapped("%s",m->binding[i]);
            ImGui::PopID();
        }
        ImGui::TextDisabled("%d controller(s) detected%s",m->controllerCount,m->controllerError?" - DirectInput error":"");
        ImGui::SameLine();
        if(ImGui::Button("Refresh controllers"))r->refresh=1;
        ImGui::Spacing();ImGui::Separator();
        if(ImGui::Button("Reset movement settings"))r->reset=1;
        ImGui::SameLine();if(ImGui::Button("Close",ImVec2(92*k,0)))r->close=1;
        ImGui::TextDisabled("Changes are saved automatically. Menu: %s",m->shortcut);
        if(fontPushed)ImGui::PopFont();
    }
    ImGui::End();
    ImGui::PopStyleColor(20);
    ImGui::PopStyleVar(7);
    if(!open)r->close=1;
    return 1;
}
