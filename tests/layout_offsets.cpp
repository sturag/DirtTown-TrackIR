#include <stddef.h>
#include <stdio.h>
#include "imgui.h"
#include "imgui_internal.h"
int main(){
#define OFF(t,f) printf("#define " #t "_" #f " %zu\n",offsetof(t,f))
 OFF(ImGuiIO,DisplaySize); OFF(ImGuiIO,DeltaTime); OFF(ImGuiIO,IniFilename); OFF(ImGuiIO,Fonts);
 OFF(ImGuiWindow,Pos);OFF(ImGuiWindow,Size);OFF(ImGuiWindow,Scroll);
 OFF(ImGuiWindow,ID);OFF(ImGuiContext,HoveredId);OFF(ImDrawData,TotalVtxCount);
#undef OFF
}
