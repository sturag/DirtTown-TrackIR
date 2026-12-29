/* DirtTown TrackIR 0.8.0-staging.1 preview; exact build d92831bb5c11.
   Camera call RVAs from DirtTownModLoader (MIT, veilednet).
   Camera layout reference: Drone Cam (MIT, MattZepolStudio), older build.
   TrackIR API layout: NaturalPoint SDK 2.0 supplied by user.
   No SDK binaries are distributed. */
#include <stddef.h>
#include <stdint.h>
#include "modloader.h"
#define MOD "trackir"
#define BUILD "d92831bb5c11"
#define CAM_CALL 0x922F74u
#define CAM_FN 0x907090u
#define RAD (0.017453292519943295f)
typedef uint64_t (*CamFn)(uint64_t,uint64_t,uint64_t,uint64_t,uint64_t,uint64_t,uint64_t);
typedef int (WINAPI *NoArg)(void);
typedef int (WINAPI *WindowArg)(HWND);
typedef int (WINAPI *UShortArg)(unsigned short);
typedef int (WINAPI *VerArg)(unsigned short*);
#pragma pack(push,1)
typedef struct { uint16_t status,frame; uint32_t io; float roll,pitch,yaw,x,y,z,reserved[9]; } Pose;
typedef struct { char dll[200],app[200]; } Sig;
#pragma pack(pop)
typedef int (WINAPI *PoseArg)(Pose*);
typedef int (WINAPI *SigArg)(Sig*);
typedef struct { double x,y,z,pad; float yaw,pitch,fov,roll; } Camera;
typedef struct { float yaw,pitch; } Angles;
typedef struct { double x,y,z; } Position;
_Static_assert(sizeof(Position)==24,"camera position ABI");
_Static_assert(sizeof(Pose)==68,"TrackIR pose ABI");
_Static_assert(sizeof(Sig)==400,"TrackIR signature ABI");
_Static_assert(offsetof(Camera,yaw)==0x20 && sizeof(Camera)==0x30,"camera reference ABI");
static const MLApi* ml;
static CamFn original;
static const void* volatile relocation_anchor = &original;
static int hookReady;
static HMODULE np;
static NoArg stopData,unreg,centerDevice;
static PoseArg poll;
static int registered,started,active;
static int diagCount,validFrames,hasPose,writeCount,restoreCount,fault;
static uintptr_t lastCam,candidate;
static unsigned candidateFrames;
static int outstanding,posOutstanding;
static Position lastPosBase,lastPosApplied;
static int posWrites,posRestores;
static Angles lastBase,lastApplied;
static int signYaw=-1,signPitch=-1,signZ=-1,signY=1,signX=-1;
static uint16_t lastFrame;
static uint64_t lastGood,lastDiag,lastUpdate;
static uintptr_t machine;
static char machineName[96];
static double player[3];
static float rawYaw,rawPitch,zeroYaw,zeroPitch,filteredYaw,filteredPitch;
static float rawZ,zeroZ,filteredZ;
static float rawY,zeroY,filteredY;
static float rawX,zeroX,filteredX;
static int zCentered,yCentered,xCentered;
static float gainYaw=0.65f,gainPitch=0.65f,gainZ=1.5f,gainY=1.f;
static float yUp=0.15f,yDown=0.15f;
static float gainX=1.f,xLimit=0.15f,xDeadzone=0.02f;
static int xEnabled=1;
static int centerPending;
static const wchar_t regPath[]=L"Software\\NaturalPoint\\NATURALPOINT\\NPClient Location";
static const char expectedDLL[]="precise head tracking\n put your head into the game\n now go look around\n\n Copyright EyeControl Technologies";
static const char expectedApp[]="hardware camera\n software processing data\n track user movement\n\n Copyright EyeControl Technologies";

static int equal(const char* a,const char* b) { if(!a||!b)return 0; while(*a&&*a==*b){a++;b++;}return *a==*b; }
static int fixedEqual(const char* a,const char* b,size_t max) { size_t i=0; for(;i<max;i++){if(a[i]!=b[i])return 0;if(a[i]==0)return 1;}return 0; }
static float clamp(float x,float low,float high){return x<low?low:x>high?high:x;}
static float absf(float f){return f<0?-f:f;}
static double absd(double f){return f<0?-f:f;}
static int validFloat(float v,float max){return v>=-max&&v<=max;}
static void clear(void* p,size_t n){volatile unsigned char* q=p;while(n--)*q++=0;}
static void copyText(char* out,const char* src,size_t cap){size_t i=0;while(i+1<cap&&src[i]){out[i]=src[i];i++;}out[i]=0;}
#include "joystick.h"
static int foreground(void){DWORD pid=0;HWND w=GetForegroundWindow();if(w)GetWindowThreadProcessId(w,&pid);return w&&pid==GetCurrentProcessId();}
static int readMem(uintptr_t p,void* out,size_t n){SIZE_T done=0;return p>0x10000&&ReadProcessMemory(GetCurrentProcess(),(void*)p,out,n,&done)&&done==n;}
static float wrapYaw(float v){while(v>3.141592654f)v-=6.283185307f;while(v< -3.141592654f)v+=6.283185307f;return v;}
static int writeAngles(uintptr_t p,Angles v){
    SIZE_T done=0;
    return p>0x10000&&WriteProcessMemory(GetCurrentProcess(),(void*)(p+offsetof(Camera,yaw)),&v,sizeof(v),&done)&&done==sizeof(v);
}
// Bounded polynomial on [-pi/2,pi/2]; no external math DLL dependency.
static float sinAngle(float a){
    a=wrapYaw(a);
    if(a>1.570796327f)a=3.141592654f-a;
    if(a< -1.570796327f)a=-3.141592654f-a;
    float x2=a*a;
    return a*(1.f+x2*(-1.f/6.f+x2*(1.f/120.f+x2*(-1.f/5040.f+x2*(1.f/362880.f)))));
}
static int writePosition(uintptr_t p,Position v){
    SIZE_T done=0;
    return p>0x10000&&WriteProcessMemory(GetCurrentProcess(),(void*)p,&v,sizeof(v),&done)&&done==sizeof(v);
}
static void restorePrevious(uintptr_t p){
    if(!outstanding&&!posOutstanding)return;
    if(lastCam!=p){outstanding=posOutstanding=0;fault=1;return;}
    // Restore only the components that still equal our previous output.
    if(outstanding){
        Angles cur;
        if(!readMem(p+offsetof(Camera,yaw),&cur,sizeof cur))fault=1;
        else if(cur.yaw==lastApplied.yaw&&cur.pitch==lastApplied.pitch){
            if(writeAngles(p,lastBase))restoreCount++;
            else fault=1;
        }
        outstanding=0;
    }
    if(posOutstanding){
        Position cur;
        if(!readMem(p,&cur,sizeof cur))fault=1;
        else if(cur.x==lastPosApplied.x&&cur.y==lastPosApplied.y&&cur.z==lastPosApplied.z){
            if(writePosition(p,lastPosBase))posRestores++;
            else fault=1;
        }
        posOutstanding=0;
    }
}
static float boundedPercent(const char* setting,float fallback,unsigned maximum){
    char buf[64];clear(buf,sizeof buf);
    if(!ml->Setting(MOD,setting,buf,sizeof buf)||!buf[0])return fallback;
    unsigned value=0;int i=0;
    while(buf[i]>='0'&&buf[i]<='9'&&i<3){value=value*10u+(unsigned)(buf[i]-'0');i++;}
    if(!i||buf[i]||value>maximum)return fallback;
    return (float)value/100.f;
}
static float sensitivity(const char* setting,float fallback){return boundedPercent(setting,fallback,200);}
static int inversion(const char* setting){
    char buf[64];clear(buf,sizeof buf);
    return ml->Setting(MOD,setting,buf,sizeof buf)&&equal(buf,"true")?1:-1;
}
static int lateralEnabled(void){
    char buf[64];clear(buf,sizeof buf);
    return !(ml->Setting(MOD,"x enabled",buf,sizeof buf)&&equal(buf,"false"));
}
static void loadMotionSettings(void){
    gainYaw=sensitivity("yaw sensitivity",0.65f);gainPitch=sensitivity("pitch sensitivity",0.65f);
    gainZ=sensitivity("z sensitivity",1.5f);gainY=sensitivity("y sensitivity",1.f);
    yUp=boundedPercent("y limit up cm",0.15f,40);yDown=boundedPercent("y limit down cm",0.15f,20);
    signYaw=inversion("invert yaw");signPitch=inversion("invert pitch");signZ=inversion("invert z");signY=-inversion("invert y");
    gainX=sensitivity("x sensitivity",1.f);
    xLimit=boundedPercent("x limit cm",0.15f,40);
    xDeadzone=boundedPercent("x deadzone cm",0.02f,5);
    signX=inversion("invert x");xEnabled=lateralEnabled();
}
#include "settings_menu.h"
static void disconnect(void){
    if(started&&stopData)stopData();
    if(registered&&unreg)unreg();
    started=registered=0;poll=0;stopData=unreg=centerDevice=0;
    if(np){FreeLibrary(np);np=0;}
    hasPose=0;lastGood=0;zCentered=yCentered=xCentered=0;
}
static int check(const char* op,int rc){ml->Log(MOD,"TrackIR %s = %d",op,rc);return rc==0;}
static int connectTrackIR(void){
    wchar_t path[520]; DWORD n;
    HWND hwnd=GetForegroundWindow();
    if(!foreground())return 0;
    for(int view=0;view<2;view++){
        n=sizeof path;clear(path,sizeof path);
        DWORD flags=RRF_RT_REG_SZ|RRF_RT_REG_EXPAND_SZ|(view?RRF_SUBKEY_WOW6432KEY:RRF_SUBKEY_WOW6464KEY);
        if(RegGetValueW(HKEY_CURRENT_USER,regPath,L"Path",flags,0,path,&n))continue;
        size_t k=0;while(k<510&&path[k])k++;
        if(!k||k>=500)continue;
        if(path[k-1]!=L'\\'&&path[k-1]!=L'/')path[k++]=L'\\';
        const wchar_t tail[]=L"NPClient64.dll";
        for(size_t j=0;j<sizeof(tail)/sizeof(tail[0]);j++)path[k+j]=tail[j];
        np=LoadLibraryExW(path,0,LOAD_LIBRARY_SEARCH_DLL_LOAD_DIR|LOAD_LIBRARY_SEARCH_DEFAULT_DIRS);
        if(np)break;
    }
    if(!np){ml->Log(MOD,"TrackIR NPClient64.dll not found/loaded");return 0;}
    SigArg sig=(SigArg)GetProcAddress(np,"NP_GetSignature");
    WindowArg reg=(WindowArg)GetProcAddress(np,"NP_RegisterWindowHandle");
    VerArg ver=(VerArg)GetProcAddress(np,"NP_QueryVersion");
    UShortArg profile=(UShortArg)GetProcAddress(np,"NP_RegisterProgramProfileID");
    UShortArg request=(UShortArg)GetProcAddress(np,"NP_RequestData");
    NoArg begin=(NoArg)GetProcAddress(np,"NP_StartDataTransmission");
    stopData=(NoArg)GetProcAddress(np,"NP_StopDataTransmission");
    unreg=(NoArg)GetProcAddress(np,"NP_UnregisterWindowHandle");
    centerDevice=(NoArg)GetProcAddress(np,"NP_ReCenter");
    poll=(PoseArg)GetProcAddress(np,"NP_GetData");
    if(!sig||!reg||!ver||!profile||!request||!begin||!stopData||!unreg||!poll)goto fail;
    Sig s;clear(&s,sizeof s);
    if(!check("signature",sig(&s))||!fixedEqual(s.dll,expectedDLL,200)||!fixedEqual(s.app,expectedApp,200))goto fail;
    if(!check("register window",reg(hwnd)))goto fail;
    registered=1;
    unsigned short version=0;
    if(!check("query version",ver(&version)))goto fail;
    ml->Log(MOD,"TrackIR API=%u.%u",version>>8,version&255);
    if(!check("developer profile 1000",profile(1000))||!check("request 6DOF",request(0x77))||!check("start",begin()))goto fail;
    started=1;hasPose=0;centerPending=1;lastFrame=0;return 1;
fail:
    ml->Log(MOD,"TrackIR connection failed; released session");disconnect();return 0;
}
static void sample(uint64_t now){
    Pose p;clear(&p,sizeof p);
    if(!started||!poll||poll(&p)||p.status||!p.frame||!validFloat(p.yaw,16383.1f)||!validFloat(p.pitch,16383.1f))return;
    if(hasPose&&p.frame==lastFrame)return;
    lastFrame=p.frame;lastGood=now;validFrames++;
    rawYaw=p.yaw*(180.f/16383.f);rawPitch=p.pitch*(180.f/16383.f);
    int zValid=validFloat(p.z,16383.1f),yValid=validFloat(p.y,16383.1f),xValid=validFloat(p.x,16383.1f);
    if(zValid)rawZ=p.z*(50.f/16383.f); // TrackIR position: centimeters, +Z backward
    if(yValid)rawY=p.y*(50.f/16383.f); // +Y upward
    if(xValid)rawX=p.x*(50.f/16383.f); // +X left in TrackIR coordinates
    if(centerPending){
        zeroYaw=rawYaw;zeroPitch=rawPitch;filteredYaw=filteredPitch=filteredZ=filteredY=filteredX=0;
        zCentered=yCentered=xCentered=0;centerPending=0;
    }
    if(zValid&&!zCentered){zeroZ=rawZ;zCentered=1;}
    if(yValid&&!yCentered){zeroY=rawY;yCentered=1;}
    if(xValid&&!xCentered){zeroX=rawX;xCentered=1;}
    float y=(rawYaw-zeroYaw)*gainYaw*(float)signYaw;
    float pch=(rawPitch-zeroPitch)*gainPitch*(float)signPitch;
    // Limit view angle and slew rate for extreme tracker data.
    y=clamp(y,-100.f,100.f);pch=clamp(pch,-70.f,35.f);
    if(absf(y)<0.25f)y=0;
    if(absf(pch)<0.25f)pch=0;
    float dt=lastUpdate?(float)(now-lastUpdate)*0.001f:0.016f;
    dt=clamp(dt,0.001f,0.05f);
    float a=dt/(dt+0.055f),lim=400.f*dt;
    filteredYaw+=clamp((y-filteredYaw)*a,-lim,lim);
    filteredPitch+=clamp((pch-filteredPitch)*a,-lim,lim);
    float forward=(zValid&&zCentered)?(rawZ-zeroZ)*0.01f*gainZ*(float)signZ:0.f;
    forward=clamp(forward,-0.20f,0.30f);
    if(absf(forward)<0.003f)forward=0;
    float zStep=1.2f*dt;
    filteredZ+=clamp((forward-filteredZ)*a,-zStep,zStep);
    float up=(yValid&&yCentered)?(rawY-zeroY)*0.01f*gainY*(float)signY:0.f;
    up=clamp(up,-yDown,yUp);
    if(absf(up)<0.003f)up=0;
    float yStep=0.9f*dt;
    filteredY+=clamp((up-filteredY)*a,-yStep,yStep);
    // Lateral position is entirely independent of head yaw. Remove the
    // physical deadzone continuously rather than jumping at its boundary.
    float side=0.f;
    if(xEnabled&&gainX>0.f&&xLimit>0.f&&xValid&&xCentered){
        float delta=(rawX-zeroX)*0.01f;
        if(delta>xDeadzone)side=(delta-xDeadzone)*gainX*(float)signX;
        else if(delta< -xDeadzone)side=(delta+xDeadzone)*gainX*(float)signX;
        side=clamp(side,-xLimit,xLimit);
    }
    float xStep=0.9f*dt;
    if(!xEnabled||gainX==0.f||xLimit==0.f)filteredX=0.f;
    else filteredX+=clamp((side-filteredX)*a,-xStep,xStep);
    lastUpdate=now;hasPose=1;
}
static int camRead(uintptr_t addr,Camera* v){
    if(!readMem(addr,v,sizeof *v))return -1;
    return absd(v->x)<100000&&absd(v->y)<10000&&absd(v->z)<100000&&
        validFloat(v->yaw,25.2f)&&validFloat(v->pitch,1.8f)&&validFloat(v->roll,6.4f)&&v->fov>0.1f&&v->fov<180.f;
}
static int nearMachine(const Camera* c){
    double x=c->x-player[0],y=c->y-player[1],z=c->z-player[2];
    return x*x+y*y+z*z<49.0;
}
static uint64_t CameraHook(uint64_t a,uint64_t b,uint64_t c,uint64_t d,uint64_t e,uint64_t f,uint64_t g){
    uintptr_t p=(uintptr_t)c;
    // Remove only our prior offset BEFORE the game recomputes its camera.
    // The mouse, vehicle orientation and the normal camera update remain authoritative.
    restorePrevious(p);
    uint64_t result=original(a,b,c,d,e,f,g);
    if(!active||fault||!foreground())return result;
    uint64_t now=GetTickCount64();
    Camera cam;
    if(camRead(p,&cam)!=1||!nearMachine(&cam)||cam.fov<10.f||cam.fov>150.f){
        candidate=0;candidateFrames=0;
        return result;
    }
    if(candidate!=p){candidate=p;candidateFrames=0;}
    if(candidateFrames<3){candidateFrames++;return result;}
    // Confirmed by Staging5 camera probe: arg3 is the valid camera, arg4 is not.
    // Check the latter periodically and refuse ambiguous camera structs.
    if(now-lastDiag>=750){
        Camera other;int v4=camRead((uintptr_t)d,&other);
        if(c!=d&&v4==1&&nearMachine(&other)&&other.fov>=10.f&&other.fov<=150.f){
            fault=1;ml->Log(MOD,"ambiguous camera arguments; disabled");return result;
        }
        lastDiag=now;diagCount++;
        if(diagCount<=100)ml->Log(MOD,"sample %d machine=%s frames=%d raw=(%.2f %.2f) filtered=(%.2f %.2f) base=(%.4f %.4f) Zraw=%.2f cm lean=%.3f m Yraw=%.2f cm rise=%.3f m Xraw=%.2f cm side=%.3f m writes=%d restores=%d posWrites=%d posRestores=%d age=%llu ms",
            diagCount,machineName,validFrames,(double)rawYaw,(double)rawPitch,(double)filteredYaw,(double)filteredPitch,(double)cam.yaw,(double)cam.pitch,(double)rawZ,(double)filteredZ,(double)rawY,(double)filteredY,(double)rawX,(double)filteredX,writeCount,restoreCount,posWrites,posRestores,(unsigned long long)(hasPose?now-lastGood:0));
    }
    if(!hasPose||centerPending||now-lastGood>=500)return result;
    // Fade back to the game camera if the tracker stops supplying new data.
    float fade=now-lastGood>250?1.f-(float)(now-lastGood-250)/250.f:1.f;
    float dy=filteredYaw*RAD*fade,dp=filteredPitch*RAD*fade,lean=filteredZ*fade,rise=filteredY*fade,side=(xEnabled&&gainX>0.f)?filteredX*fade:0.f;
    // Ellipsoidal envelope: independent axis caps with reduced combined movement.
    lean=clamp(lean,-0.20f,0.30f);rise=clamp(rise,-yDown,yUp);side=clamp(side,-xLimit,xLimit);
    if(absf(lean)<0.0001f)lean=0;
    if(absf(rise)<0.0001f)rise=0;
    if(absf(side)<0.0001f)side=0;
    float zLimit=lean<0?0.20f:0.30f,yLimit=rise<0?yDown:yUp;
    float nz=lean/zLimit,ny=yLimit>0?rise/yLimit:0;
    float nx=xLimit>0?side/xLimit:0;
    float norm=nz*nz+ny*ny+nx*nx;
    if(norm>1.f){
        float root=norm;
        for(int i=0;i<5;i++)root=0.5f*(root+norm/root);
        lean/=root;rise/=root;side/=root;
    }
    if(absf(dy)>=0.00005f||absf(dp)>=0.00005f){
        Angles base={cam.yaw,cam.pitch};
        Angles out={wrapYaw(base.yaw+dy),dp==0?base.pitch:clamp(base.pitch+dp,-1.48f,1.48f)};
        if(writeAngles(p,out)){
            lastBase=base;lastApplied=out;lastCam=p;outstanding=1;writeCount++;
        }else{fault=1;ml->Log(MOD,"camera angle write failed; disabled");return result;}
    }
    if(absf(lean)>=0.0001f||absf(rise)>=0.0001f||absf(side)>=0.0001f){
        // Move horizontally along the BASE camera's heading, not its head yaw/pitch.
        // Forward = (sin yaw, 0, -cos yaw); right = (cos yaw, 0, sin yaw).
        // Both follow the original cab camera heading, never tracked head yaw.
        // Raise/lower follows world up.
        float sy=sinAngle(cam.yaw),cy=sinAngle(cam.yaw+1.570796327f);
        Position base={cam.x,cam.y,cam.z};
        Position out={base.x+(double)(sy*lean+cy*side),base.y+(double)rise,
                      base.z+(double)(-cy*lean+sy*side)};
        if(writePosition(p,out)){
            lastPosBase=base;lastPosApplied=out;lastCam=p;posOutstanding=1;posWrites++;
        }else{fault=1;ml->Log(MOD,"camera position write failed; disabled");}
    }
    return result;
}
static void stopRun(const char* why){
    active=0;
    // If the previous frame is still ours, the next camera hook restores it.
    disconnect();ml->Log(MOD,"stopped: %s; samples=%d valid TrackIR frames=%d writes=%d restores=%d posWrites=%d posRestores=%d",why,diagCount,validFrames,writeCount,restoreCount,posWrites,posRestores);
    ml->Toast("TrackIR off");
}
static void OnFrame(uintptr_t site){
    uint64_t now=GetTickCount64();
    uintptr_t m=site?ml->Controlled(site):0;
    if(active&&(fault||!site||!m||m!=machine||ml->Session(0)||!foreground())){
        stopRun(fault?"camera safety guard":"site/machine/focus changed");resetJoyEdges();closeMenu();return;
    }
    int toggleKey=ml->KeyPressed(MOD,"toggle test"), centerKey=ml->KeyPressed(MOD,"recenter");
    int menuKey=ml->KeyPressed(MOD,"open settings");
    static int loaded;
    if(!loaded){readBindings();loadMotionSettings();loaded=1;}
    if(!site||!foreground()){
        closeMenu();resetJoyEdges();return;
    }
    if(menuKey){
        if(menuOpen)closeMenu();
        else openMenu();
    }
    if(!joyScanned&&(bindings[0].valid||bindings[1].valid))scanJoys();
    JoyEvents input;clear(&input,sizeof input);
    if(joyCount)input=pollJoys();
    int wasMenu=menuOpen||menuKey;
    unsigned uiActions=menuOpen?drawMenu(input,now):0;
    // Mapped buttons are ignored while the settings menu is open or closing.
    int toggleButton=!wasMenu&&(input.actions&1);
    int centerButton=!wasMenu&&(input.actions&2);
    if(toggleKey||toggleButton||(uiActions&1)){
        if(!hookReady){ml->Toast("TrackIR: camera unavailable; check modloader.log");return;}
        if(active){stopRun("hotkey");return;}
        if(!site||!m||ml->Session(0)||!foreground()||!ml->PlayerPos(site,player)){
            ml->Toast("TrackIR: enter a machine in singleplayer first");return;
        }
        machine=m;clear(machineName,sizeof machineName);
        if(ml->MachineName(m,machineName,sizeof machineName)<=0)copyText(machineName,"unknown",sizeof machineName);
        validFrames=diagCount=writeCount=restoreCount=posWrites=posRestores=0;lastDiag=0;lastUpdate=0;filteredYaw=filteredPitch=filteredZ=filteredY=filteredX=0;zCentered=yCentered=xCentered=0;
        candidate=0;candidateFrames=0;fault=0;
        if(menuOpen)flushMenu();
        loadMotionSettings();
        if(!connectTrackIR()){ml->Toast("TrackIR connection failed; check modloader.log");return;}
        active=1;ml->Log(MOD,"tracking started: machine=%s yaw gain=%.2f pitch gain=%.2f z gain=%.2f y gain=%.2f y limits=%.2f/%.2f x gain=%.2f cap=%.2f deadzone=%.2f enabled=%d signs=%d,%d,%d,%d,%d",machineName,(double)gainYaw,(double)gainPitch,(double)gainZ,(double)gainY,(double)yUp,(double)yDown,(double)gainX,(double)xLimit,(double)xDeadzone,xEnabled,signYaw,signPitch,signZ,signY,signX);
        ml->Toast("TrackIR on - yaw, pitch and 3-axis position");
    }
    if(!active)return;
    if(!ml->PlayerPos(site,player)){stopRun("position unavailable");return;}
    if(centerKey||centerButton||(uiActions&2)){centerPending=1;ml->Toast("TrackIR centered");}
    sample(now);
}
BOOL WINAPI DllMain(HINSTANCE h,DWORD why,LPVOID reserved){
    (void)reserved;
    if(why!=DLL_PROCESS_ATTACH)return TRUE;
    DisableThreadLibraryCalls(h);
    ml=MLBind();
    if(!ml||ml->version<5||!equal(ml->game_id,BUILD))return TRUE;
    if(!ml->Subscribe(MOD,ML_FRAME,(void*)&OnFrame)){ml->Log(MOD,"frame unavailable; no mod active");return TRUE;}
    if(!relocation_anchor)return TRUE;
    if(!ml->HookCall(MOD,CAM_CALL,CAM_FN,(void*)&CameraHook,(void**)&original)){
        ml->Log(MOD,"camera HookCall refused; tracking unavailable; settings remain available with Ctrl+Alt+J");return TRUE;
    }
    hookReady=1;
    ml->Log(MOD,"v0.8.0-staging.1 ready; build %s; Ctrl+Alt+J settings window; direct joystick learning; confirmed camera arg3",BUILD);
    return TRUE;
}
