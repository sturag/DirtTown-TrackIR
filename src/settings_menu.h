/* State adapter for the mouse-operated in-game Dear ImGui window. */
#include "menu_ui.h"
static int menuOpen,learnAction=-1,mouseOwned,menuDrawLogged;
static uint64_t menuLastEdit;
static unsigned menuDirty;
static int menuValues[MENU_MOTION_COUNT];
static const char* const motionNames[MENU_MOTION_COUNT]={
    "yaw sensitivity","pitch sensitivity","z sensitivity","y sensitivity","y limit up cm","y limit down cm","invert yaw","invert pitch","invert z","invert y","x sensitivity","x limit cm","x deadzone cm","invert x","x enabled"
};
static const int motionCaps[MENU_MOTION_COUNT]={200,200,200,200,40,20,1,1,1,1,200,40,5,1,1};
static const int motionDefaults[MENU_MOTION_COUNT]={65,65,150,100,15,15,0,0,0,0,100,15,2,0,1};
static void syncMenuValues(void){
    menuValues[0]=(int)(gainYaw*100.f+.5f);menuValues[1]=(int)(gainPitch*100.f+.5f);
    menuValues[2]=(int)(gainZ*100.f+.5f);menuValues[3]=(int)(gainY*100.f+.5f);
    menuValues[4]=(int)(yUp*100.f+.5f);menuValues[5]=(int)(yDown*100.f+.5f);
    menuValues[6]=signYaw>0;menuValues[7]=signPitch>0;menuValues[8]=signZ>0;menuValues[9]=signY<0;
    menuValues[10]=(int)(gainX*100.f+.5f);menuValues[11]=(int)(xLimit*100.f+.5f);
    menuValues[12]=(int)(xDeadzone*100.f+.5f);menuValues[13]=signX>0;menuValues[14]=xEnabled;
}
static void applyMenuValues(void){
    gainYaw=menuValues[0]/100.f;gainPitch=menuValues[1]/100.f;gainZ=menuValues[2]/100.f;gainY=menuValues[3]/100.f;
    yUp=menuValues[4]/100.f;yDown=menuValues[5]/100.f;
    signYaw=menuValues[6]?1:-1;signPitch=menuValues[7]?1:-1;signZ=menuValues[8]?1:-1;signY=menuValues[9]?-1:1;
    gainX=menuValues[10]/100.f;xLimit=menuValues[11]/100.f;xDeadzone=menuValues[12]/100.f;
    signX=menuValues[13]?1:-1;xEnabled=menuValues[14];
    if(!xEnabled||gainX==0.f||xLimit==0.f)filteredX=0.f;
}
static void changeMotion(int i,int v){
    if(v<0)v=0;
    if(v>motionCaps[i])v=motionCaps[i];
    if(menuValues[i]==v)return;
    menuValues[i]=v;menuDirty|=1u<<i;menuLastEdit=GetTickCount64();applyMenuValues();
}
static void flushMenu(void){
    if(!menuDirty)return;
    int failed=0;
    for(int i=0;i<MENU_MOTION_COUNT;i++)if(menuDirty&(1u<<i)){
        char text[16]={0};
        if(motionCaps[i]==1)copyText(text,menuValues[i]?"true":"false",sizeof text);
        else appendNum(text,sizeof text,(unsigned)menuValues[i]);
        if(!ml->SetSetting(MOD,motionNames[i],text))failed=1;
    }
    menuDirty=0;
    if(failed)ml->Toast("TrackIR: settings could not be saved");
}
static void closeMenu(void){
    if(menuOpen)flushMenu();
    menuOpen=0;learnAction=-1;
    if(mouseOwned){ml->FreeMouse(MOD,0);mouseOwned=0;}
}
static void openMenu(void){
    if(!TrackGuiRuntimeInit(ml)){ml->Toast("TrackIR: settings UI runtime unavailable; see modloader.log");return;}
    ml->Log(MOD,"opening mouse settings window");
    loadMotionSettings();syncMenuValues();menuDirty=0;menuOpen=1;learnAction=-1;menuDrawLogged=0;
    if(!joyScanned)scanJoys();
}
static unsigned drawMenu(JoyEvents input,uint64_t now){
    MLImGui context;clear(&context,sizeof context);
    if(!ml->ImGui||!ml->ImGui(&context)||!context.context){
        ml->Log(MOD,"settings UI unavailable in this frame; returning mouse");ml->Toast("TrackIR: settings window unavailable");closeMenu();return 0;
    }
    if(!mouseOwned){ml->FreeMouse(MOD,1);mouseOwned=1;}
    // An input edge may be consumed only if Learn was already armed on a previous frame.
    if(learnAction>=0){
        if(input.edges==1){if(saveBinding(learnAction,input.first))learnAction=-1;}
        else if(input.edges>1)ml->Toast("TrackIR: press only one joystick button");
    }
    TrackMenuModel model;clear(&model,sizeof model);
    for(int i=0;i<MENU_MOTION_COUNT;i++)model.value[i]=menuValues[i];
    model.active=active;model.hookReady=hookReady;model.learning=learnAction;model.controllerCount=joyCount;model.controllerError=joyFailed;
    describeBinding(&bindings[0],model.binding[0],sizeof model.binding[0]);
    describeBinding(&bindings[1],model.binding[1],sizeof model.binding[1]);
    if(ml->KeyName)ml->KeyName(MOD,"open settings",model.shortcut,sizeof model.shortcut);
    if(!model.shortcut[0])copyText(model.shortcut,"Ctrl+Alt+J",sizeof model.shortcut);
    TrackMenuResult result;clear(&result,sizeof result);
    if(!TrackMenuDraw(&context,&model,&result)){
        ml->Log(MOD,"settings UI unavailable in this frame; returning mouse");ml->Toast("TrackIR: settings window unavailable");closeMenu();return 0;
    }
    if(!menuDrawLogged){ml->Log(MOD,"settings UI first frame drawn successfully");menuDrawLogged=1;}
    for(int i=0;i<MENU_MOTION_COUNT;i++)if(result.changed&(1u<<i))changeMotion(i,result.value[i]);
    if(result.reset)for(int i=0;i<MENU_MOTION_COUNT;i++)changeMotion(i,motionDefaults[i]);
    if(result.cancel)learnAction=-1;
    if(result.refresh){learnAction=-1;scanJoys();ml->Toast("TrackIR: controllers refreshed");}
    if(result.clear>=1&&result.clear<=2){
        Binding b;clear(&b,sizeof b);saveBinding(result.clear-1,b);
        if(learnAction==result.clear-1)learnAction=-1;
    }
    if(result.learn>=1&&result.learn<=2){
        if(!joyCount)scanJoys();
        if(joyCount){learnAction=result.learn-1;resetJoyEdges();}
        else ml->Toast("TrackIR: no joystick detected; refresh controllers");
    }
    if(menuDirty&&(now>=menuLastEdit+350||result.toggle||result.close))flushMenu();
    if(result.close)closeMenu();
    return (result.toggle?1u:0u)|(result.recenter?2u:0u);
}
