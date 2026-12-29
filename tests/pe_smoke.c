/* Linux x64 smoke harness for the exact PE DLL, not a Windows/game runtime test.
   Maps the PE image and binds imports to mock Microsoft-ABI functions. */
#define _GNU_SOURCE
#include <stdio.h>
#include <stdint.h>
#include <stdlib.h>
#include <string.h>
#include <assert.h>
#include <sys/mman.h>
#include "modloader.h"
#define MS __attribute__((ms_abi))
#include "pe_crt_mock.h"
#include "layout_offsets.h"
#include "pe_symbols.h"
typedef struct { double x,y,z,pad; float yaw,pitch,fov,roll; } Camera;
typedef uint64_t (MS *Hook)(uint64_t,uint64_t,uint64_t,uint64_t,uint64_t,uint64_t,uint64_t);
typedef void (MS *Frame)(uintptr_t);
static Camera cam={1,2,3,0,.2f,.1f,70,0};
static Camera camInitial;
static Camera expected;
static int freeze;
static float zInput=-3276.6f,yInput=0.f,xInput=0.f,yawInput=4000.f,pitchInput=-2000.f;
static unsigned char invalid[64];
static MLApi api;
static Hook hook;
static Frame frame;
static unsigned logs,writes,reads,origCalls,poseCalls,toggle=1,ready,stopped;
static uint64_t now=1000;
static const char* pressed;
static char bindingText[2][64]={{0}},gainText[16]="65",cardState[112];
static char yUpText[16]="10";
static char xGainText[16]="100",xLimitText[16]="15",xDeadzoneText[16]="2",xInvertText[16]="false",xEnabledText[16]="true";
static int saves,centers,cardCalls,foregroundNow=1,mouseOwned,mouseClaims,mouseReleases;
static unsigned char* peBase;
static int missingRuntime, fallbackRuntime, crtLoads, crtLookups, hookRefused, unavailableToast;
static void *uiContext,*uiIO,*uiWindow;
static unsigned char joyState[2][128];
static int joyAvailable[2]={1,1};
static unsigned joyScans;
typedef struct { uint32_t a;uint16_t b,c;unsigned char d[8]; } Guid;
typedef struct { uint32_t size;Guid id,product;uint32_t type;char name[260],productName[260]; } Instance;
typedef struct { uint32_t size;Guid guid;uint32_t offset,type,flags;char name[260]; } Object;
typedef struct { const Guid* guid;uint32_t offset,type,flags; } FormatObject;
typedef struct { uint32_t size,objectSize,flags,dataSize,count; FormatObject* objects; } Format;
typedef struct { void** v;int index; } MockCOM;
static void *diTable[5],*joyTable[26];
static MockCOM directInput={diTable,-1},devices[2]={{joyTable,0},{joyTable,1}};
static MS uint32_t DIRelease(MockCOM* p){return 0;}
static MS int DISimple(MockCOM* p){return joyAvailable[p->index]?0:-1;}
static MS int DIState(MockCOM* p,uint32_t n,void* out){assert(n==128);if(!joyAvailable[p->index])return -1;memcpy(out,joyState[p->index],n);return 0;}
static MS int DICoop(MockCOM* p,void* hwnd,uint32_t flags){assert(hwnd==(void*)3&&flags==6);return 0;}
static MS int DIFormat(MockCOM* p,const Format* f){assert(f->size==32&&f->objectSize==24&&f->flags==1&&f->dataSize==128&&f->count==40);for(int i=0;i<40;i++)assert(f->objects[i].offset==(unsigned)i&&f->objects[i].type==((unsigned)i<<8|4));return 0;}
typedef int (MS *ObjectCB)(const Object*,void*);
static MS int DIObjects(MockCOM* p,ObjectCB cb,void* context,uint32_t filter){assert(filter==12);for(int i=0;i<40;i++){Object o={0};o.size=sizeof o;o.type=(unsigned)i<<8|4;assert(cb(&o,context));}return 0;}
static MS int DIDevice(MockCOM* p,const Guid* g,MockCOM** result,void* unused){assert(p==&directInput&&g->a>=101&&g->a<=102);*result=&devices[g->a-101];return 0;}
typedef int (MS *DeviceCB)(const Instance*,void*);
static MS int DIEnum(MockCOM* p,uint32_t type,DeviceCB cb,void* context,uint32_t flags){assert(p==&directInput&&type==4&&flags==1);joyScans++;for(int i=0;i<2;i++)if(joyAvailable[i]){Instance a={0};a.size=sizeof a;a.id.a=101+i;strcpy(a.name,"Thrustmaster FarmStick");assert(cb(&a,context));}return 0;}
static MS int DICreate(void* h,uint32_t version,const Guid* iid,MockCOM** out,void* outer){assert(version==0x800&&iid->a==0xbf798030&&outer==0);diTable[3]=DIDevice;diTable[4]=DIEnum;joyTable[2]=DIRelease;joyTable[4]=DIObjects;joyTable[7]=joyTable[8]=joyTable[25]=DISimple;joyTable[9]=DIState;joyTable[11]=DIFormat;joyTable[13]=DICoop;*out=&directInput;return 0;}

static uint16_t u16(const void* p){uint16_t v;memcpy(&v,p,2);return v;}
static uint32_t u32(const void* p){uint32_t v;memcpy(&v,p,4);return v;}
static uint64_t u64(const void* p){uint64_t v;memcpy(&v,p,8);return v;}
static void put64(void* p,uint64_t v){memcpy(p,&v,8);}
static MS void Log(const char* m,const char* fmt,...){assert(!strcmp(m,"trackir"));logs++;if(strstr(fmt,"ready;"))ready++;if(strstr(fmt,"stopped:"))stopped++;}
static MS int Subscribe(const char* m,int e,void* fn){assert(e==ML_FRAME);frame=(Frame)fn;return 1;}
static MS uint64_t Orig(uint64_t a,uint64_t b,uint64_t c,uint64_t d,uint64_t e,uint64_t f,uint64_t g){assert(a==1&&b==2&&c==(uintptr_t)&cam&&d==(uintptr_t)&invalid&&e==5&&f==6&&g==7);assert(cam.yaw==expected.yaw&&cam.pitch==expected.pitch&&cam.x==expected.x&&cam.y==expected.y&&cam.z==expected.z);origCalls++;return 456;}
static MS int HookCall(const char* m,uint32_t a,uint32_t b,void* fn,void** out){assert(a==0x922f74&&b==0x907090);if(hookRefused)return 0;hook=(Hook)fn;*out=(void*)&Orig;return 1;}
static MS int KeyPressed(const char* m,const char* n){if(!strcmp(n,"toggle test")&&toggle){toggle=0;return 1;}if(pressed&&!strcmp(pressed,n)){pressed=0;return 1;}return 0;}
static MS int Setting(const char* m,const char* n,char* out,int z){const char* value=!strcmp(n,"joystick toggle")?bindingText[0]:!strcmp(n,"joystick recenter")?bindingText[1]:!strcmp(n,"yaw sensitivity")?gainText:!strcmp(n,"x sensitivity")?xGainText:!strcmp(n,"x limit cm")?xLimitText:!strcmp(n,"x deadzone cm")?xDeadzoneText:!strcmp(n,"invert x")?xInvertText:!strcmp(n,"x enabled")?xEnabledText:!strcmp(n,"z sensitivity")?"150":!strcmp(n,"y sensitivity")?"100":!strcmp(n,"y limit up cm")?yUpText:!strcmp(n,"y limit down cm")?"15":strstr(n,"sensitivity")?"65":"false";snprintf(out,z,"%s",value);return strlen(out);}
static MS int SetSetting(const char* m,const char* n,const char* v){
 if(!strcmp(n,"joystick toggle"))strcpy(bindingText[0],v);
 else if(!strcmp(n,"joystick recenter"))strcpy(bindingText[1],v);
 else if(!strcmp(n,"yaw sensitivity"))strcpy(gainText,v);
 else if(!strcmp(n,"y limit up cm"))strcpy(yUpText,v);
 else if(!strcmp(n,"x sensitivity"))strcpy(xGainText,v);
 else if(!strcmp(n,"x limit cm"))strcpy(xLimitText,v);
 else if(!strcmp(n,"x deadzone cm"))strcpy(xDeadzoneText,v);
 else if(!strcmp(n,"invert x"))strcpy(xInvertText,v);
 else if(!strcmp(n,"x enabled"))strcpy(xEnabledText,v);
 else assert(0);
 saves++;return 1;
}
static MS void* uiAlloc(size_t n,void* user){return malloc(n);}
static MS void uiFree(void* p,void* user){free(p);}
static MS int ImGuiInfo(MLImGui* o){memset(o,0,sizeof *o);o->context=uiContext;o->alloc=(void*)uiAlloc;o->free=(void*)uiFree;o->scale=1;return 1;}
static MS void FreeMouse(const char* m,int on){assert(!strcmp(m,"trackir"));mouseOwned=on;if(on)mouseClaims++;else mouseReleases++;}
static MS void Card(const MLCard* c){assert(0);}
#define CALL(r,t) ((t)(peBase+RVA_##r))
static void startUI(void){
 assert(CALL(guiInit,int(MS*)(const MLApi*))(&api));
 typedef void (MS *AllocCall)(void* (MS*)(size_t,void*),void (MS*)(void*,void*),void*);
 CALL(setAlloc,AllocCall)(uiAlloc,uiFree,0);
 uiContext=CALL(create,void* (MS*)(void*))(0);assert(uiContext);
 uiIO=CALL(getIO,void* (MS*)(void))();assert(uiIO);
 float* display=(float*)((char*)uiIO+ImGuiIO_DisplaySize);display[0]=1280;display[1]=900;
 *(float*)((char*)uiIO+ImGuiIO_DeltaTime)=.016f;
 *(void**)((char*)uiIO+ImGuiIO_IniFilename)=0;
 void* atlas=*(void**)((char*)uiIO+ImGuiIO_Fonts);
 unsigned char* pixels=0;int w=0,h=0,bpp=0;
 CALL(fontPixels,void(MS*)(void*,unsigned char**,int*,int*,int*))(atlas,&pixels,&w,&h,&bpp);
 assert(pixels&&w&&h&&bpp==4);
}
static void uiStep(void){
 now+=16;CALL(newFrame,void(MS*)(void))();frame(1);if(hook)hook(1,2,(uintptr_t)&cam,(uintptr_t)&invalid,5,6,7);
 CALL(render,void(MS*)(void))();
 if(mouseOwned){void* draw=CALL(getDrawData,void*(MS*)(void))();assert(draw);if(*(int*)((char*)draw+ImDrawData_TotalVtxCount)>0)cardCalls++;}
}
static void mousePos(float x,float y){CALL(mousePos,void(MS*)(void*,float,float))(uiIO,x,y);}
static void click(float x,float y){mousePos(x,y);uiStep();CALL(mouseBtn,void(MS*)(void*,int,int))(uiIO,0,1);uiStep();CALL(mouseBtn,void(MS*)(void*,int,int))(uiIO,0,0);uiStep();}
static unsigned hovered(void){return *(unsigned*)((char*)uiContext+ImGuiContext_HoveredId);}
static unsigned hashStr(const char* s,unsigned seed){return CALL(hashStr,unsigned(MS*)(const char*,size_t,unsigned))(s,0,seed);}
static unsigned itemID(int id,const char* s){unsigned seed=*(unsigned*)((char*)uiWindow+ImGuiWindow_ID);if(id>=0)seed=CALL(hashData,unsigned(MS*)(const void*,size_t,unsigned))(&id,sizeof id,seed);return hashStr(s,seed);}
static void findAndClick(int id,const char* label,float x,float y0,float y1){
 unsigned target=itemID(id,label);
 for(float y=y0;y<=y1;y+=5){mousePos(x,y);uiStep();if(hovered()==target){printf("Click %s/%d at %.0f %.0f\n",label,id,x,y);click(x,y);return;}}
 fprintf(stderr,"could not find ImGui item %s id %u in x=%.0f y=%.0f..%.0f\n",label,target,x,y0,y1);abort();
}
static MS void Toast(const char* t){if(strstr(t,"centered"))centers++;if(strstr(t,"camera unavailable"))unavailableToast++;}
static MS uintptr_t Controlled(uintptr_t s){return s?1234:0;}
static MS int PlayerPos(uintptr_t s,double* v){v[0]=1;v[1]=2;v[2]=3;return 1;}
static MS int Name(uintptr_t m,char* o,int n){strcpy(o,"excavator");return 9;}
static MS int Session(int* p){return 0;}
static MS const MLApi* ModLoaderApi(int version){assert(version==5);return &api;}
static MS int NP_Sig(char* p){strcpy(p,"precise head tracking\n put your head into the game\n now go look around\n\n Copyright EyeControl Technologies");strcpy(p+200,"hardware camera\n software processing data\n track user movement\n\n Copyright EyeControl Technologies");return 0;}
static MS int NP_Zero(void){return 0;}
static MS int NP_Reg(void* p){assert(p==(void*)3);return 0;}
static MS int NP_Version(uint16_t* p){*p=0x505;return 0;}
static MS int NP_Profile(uint16_t v){assert(v==1000);return 0;}
static MS int NP_Request(uint16_t v){assert(v==0x77);return 0;}
static MS int NP_Pose(char* p){memset(p,0,68);uint16_t f=freeze?poseCalls:++poseCalls;float y=f>1?yawInput:0.f,pitch=f>1?pitchInput:0.f;memcpy(p+2,&f,2);memcpy(p+16,&y,4);memcpy(p+12,&pitch,4);float z=f>1?zInput:0.f;memcpy(p+28,&z,4);float yy=f>1?yInput:0.f;memcpy(p+24,&yy,4);float xx=f>1?xInput:0.f;memcpy(p+20,&xx,4);return 0;}
static MS uint32_t GetModuleFileNameW(void* m,uint16_t* p,uint32_t n){const char* q="C:\\Game\\dirttown.exe";size_t i;for(i=0;q[i];i++)p[i]=q[i];p[i]=0;return i;}
static MS void* GetModuleHandleW(const uint16_t* p){return (void*)1;}
static void* bind(const char* n);
static MS void* GetProcAddress(void* m,const char* n){
 if(m==(void*)10||m==(void*)11){
   crtLookups++;
   // Mimic UCRT missing some math exports; these must fall back to MSVCRT.
   if(m==(void*)10 && (!strcmp(n,"acos")||!strcmp(n,"sin")))return 0;
   if(!strcmp(n,"__stdio_common_vsnprintf"))return 0; // nonexistent on Windows
   if((missingRuntime||fallbackRuntime)&&!strcmp(n,"__stdio_common_vsprintf"))return 0;
   if(missingRuntime&&(!strcmp(n,"_vsnprintf")||!strcmp(n,"_vscprintf")))return 0;
   return bind(n);
 }
 if(m==(void*)9&&!strcmp(n,"DirectInput8Create"))return (void*)&DICreate;
 if(m==(void*)1&&!strcmp(n,"ModLoaderApi"))return (void*)&ModLoaderApi;
 if(!strcmp(n,"NP_GetSignature"))return(void*)&NP_Sig;
 if(!strcmp(n,"NP_RegisterWindowHandle"))return(void*)&NP_Reg;
 if(!strcmp(n,"NP_QueryVersion"))return(void*)&NP_Version;
 if(!strcmp(n,"NP_RegisterProgramProfileID"))return(void*)&NP_Profile;
 if(!strcmp(n,"NP_RequestData"))return(void*)&NP_Request;
 if(!strcmp(n,"NP_GetData"))return(void*)&NP_Pose;
 if(!strcmp(n,"NP_StartDataTransmission")||!strcmp(n,"NP_StopDataTransmission")||!strcmp(n,"NP_UnregisterWindowHandle")||!strcmp(n,"NP_ReCenter"))return(void*)&NP_Zero;
 return 0;
}
static MS int DisableThreadLibraryCalls(void* p){return 1;}
static MS void* LoadLibraryExW(const uint16_t* p,void* r,uint32_t flags){if(p[0]=='d'&&p[1]=='i'){assert(flags==0x800);return (void*)9;}if(p[0]=='u'&&p[1]=='c'){assert(flags==0x800);crtLoads++;return (void*)10;}if(p[0]=='m'&&p[1]=='s'){assert(flags==0x800);crtLoads++;return (void*)11;}const char* end="NPClient64.dll";size_t n=0;while(p[n])n++;assert(n>=strlen(end));for(size_t i=0;i<strlen(end);i++)assert(p[n-strlen(end)+i]==end[i]);return(void*)2;}
static MS int FreeLibrary(void* p){return 1;}
static MS void* GetCurrentProcess(void){return(void*)-1;}
static MS uint32_t GetCurrentProcessId(void){return 42;}
static MS int ReadProcessMemory(void* h,const void* p,void* out,size_t n,size_t* done){uintptr_t q=(uintptr_t)p,c=(uintptr_t)&cam,d=(uintptr_t)&invalid;if(!((q>=c&&q+n<=c+sizeof cam)||(q>=d&&q+n<=d+sizeof invalid)))return 0;memcpy(out,p,n);*done=n;reads++;return 1;}
static MS int WriteProcessMemory(void* h,void* p,const void* v,size_t n,size_t* done){assert((p==(void*)((uintptr_t)&cam+32)&&n==8)||(p==(void*)&cam&&n==24));memcpy(p,v,n);*done=n;writes++;return 1;}
static MS uint64_t GetTickCount64(void){return now;}
static MS void* GetForegroundWindow(void){return foregroundNow?(void*)3:0;}
static MS uint32_t GetWindowThreadProcessId(void* h,uint32_t* pid){*pid=42;return 1;}
static MS int32_t RegGetValueW(void* h,const uint16_t* path,const uint16_t* name,uint32_t flags,uint32_t* type,void* dst,uint32_t* bytes){const char* p="C:\\TrackIR5";uint16_t* v=dst;size_t i;for(i=0;p[i];i++)v[i]=p[i];v[i]=0;*bytes=(i+1)*2;return 0;}
static void* bind(const char* n){
#define B(x) if(!strcmp(n,#x))return(void*)&x
 B(GetModuleFileNameW);B(GetModuleHandleW);B(GetProcAddress);B(DisableThreadLibraryCalls);B(LoadLibraryExW);B(FreeLibrary);B(GetCurrentProcess);B(GetCurrentProcessId);B(ReadProcessMemory);B(WriteProcessMemory);B(GetTickCount64);B(GetForegroundWindow);B(GetWindowThreadProcessId);B(RegGetValueW);
#define CRT(sym) if(!strcmp(n,#sym))return (void*)&mock_##sym
 CRT(__stdio_common_vsprintf);CRT(_vsnprintf);CRT(_vscprintf);CRT(__stdio_common_vsscanf);CRT(acos);CRT(cos);CRT(sin);CRT(atan2);CRT(fmod);CRT(acosf);CRT(atan2f);CRT(ceilf);CRT(cosf);CRT(fabs);CRT(fabsf);CRT(fmodf);CRT(log);CRT(logf);CRT(memchr);CRT(memcmp);CRT(memcpy);CRT(memmove);CRT(memset);CRT(pow);CRT(powf);CRT(qsort);CRT(sinf);CRT(sqrtf);CRT(strchr);CRT(strcmp);CRT(strlen);CRT(strncmp);CRT(strncpy);CRT(strtod);
#undef CRT
#undef B
 fprintf(stderr,"unexpected import %s\n",n);abort();
}
static void advance(int count){
 for(int i=0;i<count;i++){now+=16;assert(hook(1,2,(uintptr_t)&cam,(uintptr_t)&invalid,5,6,7)==456);frame(1);}
}
static double sideways(void){return (cam.x-expected.x)*cos(expected.yaw)+(cam.z-expected.z)*sin(expected.yaw);}
static double foreaft(void){return (cam.x-expected.x)*sin(expected.yaw)-(cam.z-expected.z)*cos(expected.yaw);}
static float poseCm(float cm){return cm*16383.f/50.f;}
static void stopSide(void){
 toggle=1;frame(1);assert(hook(1,2,(uintptr_t)&cam,(uintptr_t)&invalid,5,6,7)==456);
 assert(!memcmp(&cam,&expected,sizeof cam));
}
static void lateralSmoke(void){
 xInput=zInput=yInput=yawInput=pitchInput=0;
 frame(1);advance(20);
 // Excessive left/right yaw with no physical positional motion is angle-only.
 yawInput=15000.f;advance(100);assert(cam.x==expected.x&&cam.y==expected.y&&cam.z==expected.z&&fabs(cam.yaw-expected.yaw)>1.5);
 yawInput=-15000.f;advance(100);assert(cam.x==expected.x&&cam.y==expected.y&&cam.z==expected.z&&fabs(cam.yaw-expected.yaw)>1.5);
 puts("Extreme yaw left AND right produced zero position offset.");
 xInput=poseCm(1.9f);advance(80);assert(cam.x==expected.x&&cam.z==expected.z);
 xInput=poseCm(2.1f);advance(80);assert(sideways()<-.0008&&sideways()>-.0012);
 xInput=poseCm(10.f);advance(100);assert(sideways()<-.0799&&sideways()>-.0801&&fabs(foreaft())<.00001);
 double held=sideways();yawInput=15000;advance(100);assert(fabs(sideways()-held)<.00001&&fabs(foreaft())<.00001);
 puts("2 cm physical deadzone, continuous onset, 10 cm physical motion -> 8 cm left; tracked yaw does not rotate lean.");
 xInput=poseCm(-50.f);advance(100);assert(sideways()>.1499&&sideways()<.15001);
 xInput=poseCm(50.f);advance(100);assert(sideways()<-.1499&&sideways()>-.15001);
 puts("Both sideways limits clamped to 15 cm.");
 yInput=16383.f;zInput=-16383.f;advance(100);
 double lateral=sideways(),f=foreaft(),up=cam.y-expected.y;
 double norm=(lateral*lateral)/(.15*.15)+(f*f)/(.30*.30)+(up*up)/(.10*.10);
 assert(norm>.99&&norm<=1.00001&&lateral<-.08&&f>.15&&up>.05);
 printf("Combined three-dimensional envelope norm squared=%.6f.\n",norm);
 // Recenter all axes including a nonzero sideways position.
 pressed="recenter";advance(30);assert(!memcmp(&cam,&expected,sizeof cam)&&centers==1);
 xInput=poseCm(40.f);advance(100);assert(sideways()>.0799&&sideways()<.0801);
 xInput=NAN;advance(100);assert(cam.x==expected.x&&cam.z==expected.z);
 puts("Recenter and invalid X sample handling passed.");
 xInput=poseCm(-50);advance(100);assert(sideways()>.1499);
 freeze=1;advance(40);assert(!memcmp(&cam,&expected,sizeof cam));
 freeze=0;stopSide();
 // New base camera is turned 90 degrees. Recenter on current neutral pose.
 cam.yaw=1.570796327f;expected=cam;xInput=yInput=zInput=yawInput=pitchInput=0;
 strcpy(xGainText,"150");strcpy(xLimitText,"5");strcpy(xDeadzoneText,"3");strcpy(xInvertText,"true");
 toggle=1;frame(1);advance(40);xInput=poseCm(20);advance(100);
 assert(fabs(cam.x-expected.x)<.00001&&cam.z-expected.z>.0499&&cam.z-expected.z<.05001);
 puts("Adjusted gain/deadzone/limit and inversion confirmed at rotated base yaw.");
 stopSide();
 strcpy(xEnabledText,"false");xInput=0;toggle=1;frame(1);advance(20);
 xInput=poseCm(-40);yawInput=15000;advance(100);
 assert(cam.x==expected.x&&cam.z==expected.z&&fabs(cam.yaw-expected.yaw)>1.5);
 stopSide();
 strcpy(xEnabledText,"true");strcpy(xGainText,"0");xInput=yawInput=0;toggle=1;frame(1);advance(20);
 xInput=poseCm(40);advance(100);assert(cam.x==expected.x&&cam.z==expected.z);
 stopSide();
 puts("Sideways enable and zero-gain controls suppress translation while ordinary tracking remains independent.");
 printf("Lateral PE smoke PASSED: %u exact camera calls.\n",origCalls);
}
static void extendedLimitsSmoke(void){
 xInput=zInput=yInput=yawInput=pitchInput=0;
 // An existing config stays at its old value; missing settings get new defaults.
 yUpText[0]=0;xLimitText[0]=0;
 frame(1);advance(20);yInput=poseCm(50);advance(100);
 assert(cam.y-expected.y>.1499&&cam.y-expected.y<.15001);
 yInput=0;xInput=poseCm(50);advance(100);
 assert(sideways()<-.1499&&sideways()>-.15001);
 puts("Missing settings: 15 cm up and 15 cm sideways defaults confirmed.");
 stopSide();
 strcpy(xLimitText,"40");strcpy(yUpText,"40");xInput=yInput=0;
 toggle=1;frame(1);advance(20);
 xInput=poseCm(50);advance(100);assert(sideways()<-.3999&&sideways()>-.40001);
 xInput=poseCm(-50);advance(100);assert(sideways()>.3999&&sideways()<.40001);
 xInput=0;yInput=poseCm(50);advance(100);assert(cam.y-expected.y>.3999&&cam.y-expected.y<.40001);
 puts("Configured 40 cm left/right and upward cap confirmed.");
 xInput=poseCm(50);zInput=poseCm(-50);advance(100);
 double lateral=sideways(),f=foreaft(),up=cam.y-expected.y;
 double norm=(lateral*lateral)/(.40*.40)+(f*f)/(.30*.30)+(up*up)/(.40*.40);
 assert(norm>.99&&norm<=1.00001);
 printf("Extended three-axis movement remains bounded (norm squared %.6f).\n",norm);
 yInput=poseCm(-50);xInput=zInput=0;advance(100);assert(cam.y-expected.y<-.1499&&cam.y-expected.y>-.15001);
 stopSide();
 strcpy(xLimitText,"41");strcpy(yUpText,"99");xInput=yInput=0;
 toggle=1;frame(1);advance(20);xInput=poseCm(50);advance(100);
 assert(sideways()<-.1499&&sideways()>-.15001);
 xInput=0;yInput=poseCm(50);advance(100);assert(cam.y-expected.y>.1499&&cam.y-expected.y<.15001);
 stopSide();
 puts("Downward setting unchanged; out-of-range config reverts to safe 15 cm defaults.");
}
int main(int argc,char** argv){
 assert(argc==2||argc==3);fallbackRuntime=argc==3&&!strcmp(argv[2],"fallback");FILE* file=fopen(argv[1],"rb");assert(file);fseek(file,0,SEEK_END);size_t n=ftell(file);rewind(file);unsigned char* buf=malloc(n);assert(fread(buf,1,n,file)==n);fclose(file);
 uint32_t off=u32(buf+0x3c);assert(u32(buf+off)==0x4550);unsigned char* coff=buf+off+4,* opt=coff+20;assert(u16(coff)==0x8664&&u16(opt)==0x20b);
 uint32_t size=u32(opt+56),entry=u32(opt+16);uint64_t base=u64(opt+24);
 unsigned char* image=mmap(0,size,PROT_READ|PROT_WRITE|PROT_EXEC,MAP_PRIVATE|MAP_ANONYMOUS,-1,0);assert(image!=MAP_FAILED);
 memcpy(image,buf,u32(opt+60));unsigned char* section=opt+u16(coff+16);
 for(int i=0;i<u16(coff+2);i++,section+=40){uint32_t va=u32(section+12),raw=u32(section+16),ptr=u32(section+20);if(raw){assert(ptr+raw<=n&&va+raw<=size);memcpy(image+va,buf+ptr,raw);}}
 uint32_t rel=u32(opt+112+5*8),rs=u32(opt+116+5*8);
 for(uint32_t pos=0;pos<rs;){unsigned char* b=image+rel+pos;uint32_t page=u32(b),len=u32(b+4);assert(len>=8);for(uint32_t i=8;i<len;i+=2){uint16_t v=u16(b+i);if(v>>12==10){unsigned char* p=image+page+(v&0xfff);put64(p,u64(p)+(uintptr_t)image-base);}else assert(v>>12==0);}pos+=len;}
 for(unsigned char* d=image+u32(opt+112+8);u32(d);d+=20){
  unsigned char* names=image+u32(d),*iat=image+u32(d+16);
  while(u64(names)){uint64_t r=u64(names);assert(r<size);put64(iat,(uintptr_t)bind((char*)image+r+2));names+=8;iat+=8;}
 }
 peBase=image;api.version=5;api.game_id="d92831bb5c11";
 hookRefused=argc==3&&!strcmp(argv[2],"conflict");
 if(argc==3&&!strcmp(argv[2],"unsupported"))api.game_id="8bc760ee0dcf";
#define A(field,fn) api.field=(__typeof__(api.field))(void*)&fn
 A(Log,Log);A(Subscribe,Subscribe);A(HookCall,HookCall);A(KeyPressed,KeyPressed);A(Setting,Setting);A(SetSetting,SetSetting);A(Card,Card);A(ImGui,ImGuiInfo);A(FreeMouse,FreeMouse);A(Toast,Toast);A(Controlled,Controlled);A(PlayerPos,PlayerPos);A(MachineName,Name);A(Session,Session);
#undef A
 typedef int (MS *Entry)(void*,uint32_t,void*);
 assert(((Entry)(image+entry))(image,1,0)==1);
 if(argc==3&&!strcmp(argv[2],"unsupported")){assert(!hook&&!frame&&!ready);puts("Public and unsupported builds safely rejected.");return 0;}
 if(hookRefused){
  assert(!hook&&!ready&&frame);
  frame(1);assert(unavailableToast==1&&!poseCalls&&!writes);
  startUI();pressed="open settings";uiStep();uiStep();
  assert(mouseOwned&&cardCalls>0&&joyScans==1&&!poseCalls&&!writes);
  uiWindow=CALL(findWindow,void*(MS*)(const char*))("TrackIR 5 - Settings###DirtTownTrackIRSettings");assert(uiWindow);
  float* pos=(float*)((char*)uiWindow+ImGuiWindow_Pos);float y=pos[1];
  findAndClick(0,"##gain",pos[0]+400,y+60,y+250);
  for(int i=0;i<30;i++)uiStep();
  assert(saves==1&&strcmp(gainText,"65")&&!poseCalls&&!writes);
  pressed="open settings";uiStep();assert(!mouseOwned&&mouseReleases==1);
  toggle=1;frame(1);assert(unavailableToast==2&&!poseCalls&&!writes);
  puts("Refused hook: settings opened, slider saved, mouse released; tracking blocked, zero camera writes.");
  return 0;
 }
 assert(ready&&hook&&frame);
 camInitial=expected=cam;
 if(argc==3&&!strcmp(argv[2],"limits")){extendedLimitsSmoke();return 0;}
 if(argc==3&&!strcmp(argv[2],"side")){lateralSmoke();return 0;}
 if(argc==3&&!strcmp(argv[2],"missing")){
  missingRuntime=1;
  frame(1);assert(poseCalls==1&&crtLoads==0);
  pressed="open settings";now+=16;frame(1);
  assert(crtLoads==2&&crtLookups>0&&!mouseOwned&&poseCalls==2);
  now+=16;frame(1);assert(poseCalls==3);
  toggle=1;frame(1);assert(stopped==1);
  puts("Missing CRT export: UI refused safely; tracking and toggle remained usable.");
  return 0;
 }
 if(argc==3&&!strcmp(argv[2],"restart")){
  strcpy(bindingText[0],"65000000000000000000000000000000:39");
  strcpy(bindingText[1],"66000000000000000000000000000000:39");
  toggle=0;joyState[0][39]=0x80;frame(1);assert(joyScans==1&&poseCalls==0);
  now+=16;frame(1);assert(poseCalls==0); // held while starting cannot toggle
  joyState[0][39]=0;now+=16;frame(1);joyState[0][39]=0x80;now+=16;frame(1);assert(poseCalls==1);
  joyState[1][39]=0x80;now+=16;frame(1);assert(centers==1);
  joyState[0][39]=0;now+=16;frame(1);joyState[0][39]=0x80;now+=16;frame(1);assert(stopped==1);
  puts("Persistent GUID bindings loaded after restart; initial held button suppressed.");
  return 0;
 }
 frame(1);
 for(int i=0;i<100;i++){now+=16;assert(hook(1,2,(uintptr_t)&cam,(uintptr_t)&invalid,5,6,7)==456);frame(1);}
 assert(cam.yaw<camInitial.yaw-.3f&&cam.yaw>camInitial.yaw-.65f);
 assert(cam.pitch>camInitial.pitch+.15f&&cam.pitch<camInitial.pitch+.35f);
 assert(cam.roll==camInitial.roll&&cam.fov==camInitial.fov&&cam.pad==camInitial.pad&&cam.y==camInitial.y);
 assert(cam.x>camInitial.x+.025&&cam.x<camInitial.x+.035);
 assert(cam.z>camInitial.z-.155&&cam.z<camInitial.z-.140);
 printf("100 frames: stable combined yaw=%.4f, pitch=%.4f, forward lean x=%.4f z=%.4f. No accumulation.\n",cam.yaw,cam.pitch,cam.x-camInitial.x,cam.z-camInitial.z);
 zInput=3276.6f;
 for(int i=0;i<60;i++){now+=16;assert(hook(1,2,(uintptr_t)&cam,(uintptr_t)&invalid,5,6,7)==456);frame(1);}
 assert(cam.x<camInitial.x-.025&&cam.x>camInitial.x-.035);
 assert(cam.z<camInitial.z+.155&&cam.z>camInitial.z+.140);
 puts("Backward lean validated; yaw/pitch unchanged.");
 zInput=0.f;yInput=16383.f;
 for(int i=0;i<80;i++){now+=16;assert(hook(1,2,(uintptr_t)&cam,(uintptr_t)&invalid,5,6,7)==456);frame(1);}
 assert(cam.y>camInitial.y+.099&&cam.y<camInitial.y+.10001);
 assert(cam.x==camInitial.x&&cam.z==camInitial.z);
 puts("Vertical up extreme clamped to 10 cm with no lean.");
 yInput=-16383.f;
 for(int i=0;i<80;i++){now+=16;assert(hook(1,2,(uintptr_t)&cam,(uintptr_t)&invalid,5,6,7)==456);frame(1);}
 assert(cam.y<camInitial.y-.149&&cam.y>camInitial.y-.15001);
 puts("Vertical down extreme clamped to 15 cm.");
 yInput=16383.f;zInput=-16383.f;
 for(int i=0;i<100;i++){now+=16;assert(hook(1,2,(uintptr_t)&cam,(uintptr_t)&invalid,5,6,7)==456);frame(1);}
 double yDelta=cam.y-camInitial.y,zDelta=cam.z-camInitial.z,xDelta=cam.x-camInitial.x;
 double norm=(xDelta*xDelta+zDelta*zDelta)/(.30*.30)+yDelta*yDelta/(.10*.10);
 assert(norm<=1.0001&&norm>.99&&yDelta>.065&&yDelta<.075);
 printf("Combined movement envelope normalized squared distance=%.6f.\n",norm);
 freeze=1;
 for(int i=0;i<40;i++){now+=16;assert(hook(1,2,(uintptr_t)&cam,(uintptr_t)&invalid,5,6,7)==456);frame(1);}
 assert(!memcmp(&cam,&camInitial,sizeof cam));
 puts("Tracking-loss fade returned camera to exact game angles AND position.");
 freeze=0;zInput=3276.6f;yInput=0.f;
 for(int i=0;i<80;i++){now+=16;assert(hook(1,2,(uintptr_t)&cam,(uintptr_t)&invalid,5,6,7)==456);frame(1);}
 assert(cam.yaw<expected.yaw-.3f&&cam.z>expected.z+.14);
 toggle=1;frame(1);
 assert(hook(1,2,(uintptr_t)&cam,(uintptr_t)&invalid,5,6,7)==456);
 assert(stopped&&poseCalls>=460&&origCalls==541&&reads>0&&writes>0&&!memcmp(&cam,&camInitial,sizeof cam));
 printf("PE execution smoke PASSED: %u TrackIR frames, %u camera calls, %u reads, %u logs, %u angle/position writes (apply + restore).\n",poseCalls,origCalls,reads,logs,writes);
 // Use the exact PE's Dear ImGui, with a headless font atlas and input events.
 assert(crtLoads==0&&crtLookups==0);startUI();assert(crtLoads==2&&crtLookups>=11);
 pressed="open settings";uiStep();uiStep();
 assert(mouseOwned&&joyScans==1&&cardCalls>0);
 uiWindow=CALL(findWindow,void*(MS*)(const char*))("TrackIR 5 - Settings###DirtTownTrackIRSettings");assert(uiWindow);
 float* pos=(float*)((char*)uiWindow+ImGuiWindow_Pos);float* sz=(float*)((char*)uiWindow+ImGuiWindow_Size);
 printf("Window: %.0f %.0f / %.0f %.0f\n",pos[0],pos[1],sz[0],sz[1]);
 float x=pos[0]+220,y=pos[1];
 findAndClick(100,"Learn",x,y+300,y+760);
 uiStep();joyState[0][39]=0x80;uiStep();assert(saves==1&&strstr(bindingText[0],":39"));
 joyState[0][39]=0;uiStep();
 findAndClick(101,"Learn",x,y+300,y+780);
 uiStep();joyState[1][39]=0x80;uiStep();assert(saves==2&&strstr(bindingText[1],":39")&&strcmp(bindingText[0],bindingText[1]));
 joyState[1][39]=0;uiStep();
 findAndClick(0,"##gain",pos[0]+400,y+60,y+250);
 for(int i=0;i<30;i++)uiStep();
 assert(saves==3&&strcmp(gainText,"65"));
 printf("Slider changed and persisted yaw gain=%s\n",gainText);
 findAndClick(10,"##gain",pos[0]+400,y+300,y+590);
 findAndClick(11,"##limit",pos[0]+510,y+300,y+620);
 findAndClick(12,"##limit",pos[0]+400,y+300,y+650);
 for(int i=0;i<30;i++)uiStep();
 assert(saves==6&&strcmp(xGainText,"100")&&atoi(xLimitText)>15&&atoi(xLimitText)<=40&&strcmp(xDeadzoneText,"2"));
 printf("Sideways sliders saved: gain=%s%% cap=%scm deadzone=%scm\n",xGainText,xLimitText,xDeadzoneText);
 findAndClick(-1,"Enable sideways movement",pos[0]+32,y+300,y+590);
 for(int i=0;i<30;i++)uiStep();
 assert(saves==7&&!strcmp(xEnabledText,"false"));
 findAndClick(-1,"Enable sideways movement",pos[0]+32,y+300,y+590);
 for(int i=0;i<30;i++)uiStep();
 assert(saves==8&&!strcmp(xEnabledText,"true"));
 findAndClick(4,"##limit",pos[0]+510,y+200,y+400);
 for(int i=0;i<30;i++)uiStep();
 assert(saves==9&&atoi(yUpText)>15&&atoi(yUpText)<=40);
 printf("Extended upward slider saved: %scm\n",yUpText);
 findAndClick(-1,"Close",pos[0]+230,y+450,y+840);assert(!mouseOwned&&mouseClaims==1&&mouseReleases==1);
 joyState[0][39]=0x80;uiStep();assert(stopped==1);
 joyState[0][39]=0;uiStep();joyState[1][39]=0x80;uiStep();assert(centers==1);
 joyState[1][39]=0;uiStep();joyState[0][39]=0x80;uiStep();assert(stopped==2);
 joyState[0][39]=0;uiStep();
 printf("Actual PE ImGui mouse smoke PASSED: %d rendered frames, %d setting saves, two separate controllers, mouse release.\n",cardCalls,saves);
 munmap(image,size);free(buf);return 0;
}
