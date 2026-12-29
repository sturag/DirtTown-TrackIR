/* DirectInput 8, nonexclusive foreground, button-only state.
   Small C ABI declarations used identically by GNU PE and MSVC builds.
   Each binding is the Windows instance GUID plus DirectInput button instance.
   No keyboard injection, no changes to the game's device registration. */
#define MAX_JOY 16
#define MAX_BTN 128
typedef struct { uint32_t a; uint16_t b,c; unsigned char d[8]; } JoyGuid;
typedef struct { uint32_t size; JoyGuid instance,product; uint32_t type; char name[260],productName[260]; } JoyInstance;
typedef struct { uint32_t size; JoyGuid guid; uint32_t offset,type,flags; char name[260]; } JoyObject;
typedef struct { const JoyGuid* guid; uint32_t offset,type,flags; } JoyFormatObject;
typedef struct { uint32_t size,objectSize,flags,dataSize,count; JoyFormatObject* objects; } JoyFormat;
typedef struct { void** v; } JoyCOM;
typedef int32_t (WINAPI *JiCreate)(void*,uint32_t,const JoyGuid*,JoyCOM**,void*);
typedef int32_t (WINAPI *JiEnum)(JoyCOM*,uint32_t,int (WINAPI*)(const JoyInstance*,void*),void*,uint32_t);
typedef int32_t (WINAPI *JiDevice)(JoyCOM*,const JoyGuid*,JoyCOM**,void*);
typedef int32_t (WINAPI *JiObjects)(JoyCOM*,int (WINAPI*)(const JoyObject*,void*),void*,uint32_t);
typedef int32_t (WINAPI *JiFormat)(JoyCOM*,const JoyFormat*);
typedef int32_t (WINAPI *JiCoop)(JoyCOM*,HWND,uint32_t);
typedef int32_t (WINAPI *JiSimple)(JoyCOM*);
typedef int32_t (WINAPI *JiState)(JoyCOM*,uint32_t,void*);
typedef uint32_t (WINAPI *JiRelease)(JoyCOM*);
typedef struct { JoyGuid id; JoyCOM* device; char name[45]; unsigned count; uint16_t ids[MAX_BTN]; unsigned char previous[MAX_BTN]; int ready; } Joy;
typedef struct { JoyGuid id; unsigned button; int valid; } Binding;
_Static_assert(sizeof(JoyGuid)==16 && sizeof(JoyFormatObject)==24 && sizeof(JoyFormat)==32,"DirectInput x64 ABI");
static Joy joys[MAX_JOY];
static int joyCount,joyScanned,joyFailed;
static HMODULE diModule;
static JoyCOM* di;
static Binding bindings[2];
static const char* bindNames[2]={"joystick toggle","joystick recenter"};
static const JoyGuid di8A={0xbf798030,0x483a,0x4da2,{0xaa,0x99,0x5d,0x64,0xed,0x36,0x97,0x00}};
static int guidEqual(const JoyGuid* a,const JoyGuid* b){
    const unsigned char *x=(const unsigned char*)a,*y=(const unsigned char*)b;
    for(int i=0;i<16;i++)if(x[i]!=y[i])return 0;
    return 1;
}
static int bindingEqual(const Binding* a,const Binding* b){return a->valid&&b->valid&&a->button==b->button&&guidEqual(&a->id,&b->id);}
static void append(char* out,size_t cap,const char* s){size_t i=0;while(i<cap&&out[i])i++;if(i<cap)copyText(out+i,s,cap-i);}
static void appendNum(char* out,size_t cap,unsigned n){char tmp[12];unsigned i=0;do{tmp[i++]=(char)('0'+n%10);n/=10;}while(n&&i<10);while(i){char a[2]={tmp[--i],0};append(out,cap,a);}}
static int hexDigit(char c){return c>='0'&&c<='9'?c-'0':c>='a'&&c<='f'?c-'a'+10:c>='A'&&c<='F'?c-'A'+10:-1;}
static Binding parseBinding(const char* s){
    Binding b;clear(&b,sizeof b);unsigned char* p=(unsigned char*)&b.id;
    for(int i=0;i<16;i++){
        if(!s[i*2]||!s[i*2+1])return b;
        int a=hexDigit(s[i*2]),c=hexDigit(s[i*2+1]);if(a<0||c<0)return b;
        p[i]=(unsigned char)(a*16+c);
    }
    if(s[32]!=':')return b;
    unsigned n=0,i=33;while(s[i]>='0'&&s[i]<='9'&&i<38){n=n*10+(unsigned)(s[i]-'0');i++;}
    if(i==33||s[i]||n>65535)return b;
    b.button=n;b.valid=1;return b;
}
static void encodeBinding(const Binding* b,char out[64]){
    if(!b->valid){copyText(out,"none",64);return;}
    const unsigned char* p=(const unsigned char*)&b->id;const char* h="0123456789abcdef";
    for(int i=0;i<16;i++){out[i*2]=h[p[i]>>4];out[i*2+1]=h[p[i]&15];}
    out[32]=':';out[33]=0;appendNum(out,64,b->button);
}
static void readBindings(void){
    for(int i=0;i<2;i++){char b[64];clear(b,sizeof b);ml->Setting(MOD,bindNames[i],b,sizeof b);bindings[i]=parseBinding(b);}
}
static int saveBinding(int action,Binding b){
    if(bindingEqual(&b,&bindings[1-action])){ml->Toast("TrackIR: button already assigned to other action");return 0;}
    char value[64];encodeBinding(&b,value);
    if(!ml->SetSetting(MOD,bindNames[action],value)){ml->Toast("TrackIR: could not save binding");return 0;}
    bindings[action]=b;ml->Log(MOD,"saved %s = %s",bindNames[action],value);
    ml->Toast(b.valid?"TrackIR: joystick button saved":"TrackIR: joystick binding cleared");return 1;
}
static void releaseJoys(void){
    for(int i=0;i<joyCount;i++)if(joys[i].device){
        JoyCOM* p=joys[i].device;((JiSimple)p->v[8])(p);((JiRelease)p->v[2])(p);
    }
    clear(joys,sizeof joys);joyCount=0;
}
static void resetJoyEdges(void){for(int i=0;i<joyCount;i++)joys[i].ready=0;}
typedef struct { Joy* joy; JoyFormatObject objects[MAX_BTN]; } EnumButtons;
static int WINAPI enumButtons(const JoyObject* obj,void* context){
    EnumButtons* e=context;Joy* j=e->joy;
    if(j->count>=MAX_BTN)return 0;
    if(obj->size<32||!(obj->type&0x0c))return 1;
    unsigned n=j->count,instance=(obj->type>>8)&0xffff;
    for(unsigned i=0;i<n;i++)if(j->ids[i]==instance)return 1;
    j->ids[n]=(uint16_t)instance;
    e->objects[n].guid=0; // exact button type and instance; no axis objects
    e->objects[n].offset=n;e->objects[n].type=obj->type&0x00ffff0cu;e->objects[n].flags=0;
    j->count++;return 1;
}
static int WINAPI enumJoy(const JoyInstance* instance,void* context){
    HWND hwnd=context;
    if(joyCount>=MAX_JOY)return 0;
    if(instance->size<sizeof(JoyInstance))return 1;
    Joy* j=&joys[joyCount];clear(j,sizeof *j);j->id=instance->instance;
    if(((JiDevice)di->v[3])(di,&j->id,&j->device,0)<0||!j->device)return 1;
    JoyCOM* p=j->device;
    EnumButtons buttons;clear(&buttons,sizeof buttons);buttons.joy=j;
    if(((JiObjects)p->v[4])(p,enumButtons,&buttons,0x0c)<0||!j->count)goto fail;
    JoyFormat fmt={sizeof(JoyFormat),sizeof(JoyFormatObject),1,MAX_BTN,j->count,buttons.objects};
    if(((JiFormat)p->v[11])(p,&fmt)<0||((JiCoop)p->v[13])(p,hwnd,2|4)<0)goto fail;
    // A different client can hold exclusive access. Poll retries without blocking.
    ((JiSimple)p->v[7])(p);
    for(unsigned i=0;i+1<sizeof j->name&&instance->name[i];i++){
        unsigned char c=(unsigned char)instance->name[i];j->name[i]=c>=32&&c<127?(char)c:'?';
    }
    if(!j->name[0])copyText(j->name,"Joystick",sizeof j->name);
    ml->Log(MOD,"joystick %d: %s (%u buttons)",joyCount+1,j->name,j->count);
    joyCount++;return 1;
fail:
    ml->Log(MOD,"DirectInput device skipped (button format or cooperative level rejected)");
    ((JiRelease)p->v[2])(p);clear(j,sizeof *j);return 1;
}
static void scanJoys(void){
    joyScanned=1;joyFailed=0;releaseJoys();
    if(!di){
        if(!diModule)diModule=LoadLibraryExW(L"dinput8.dll",0,0x800 /* SYSTEM32 */);
        JiCreate create=diModule?(JiCreate)GetProcAddress(diModule,"DirectInput8Create"):0;
        if(!create||create(GetModuleHandleW(0),0x0800,&di8A,&di,0)<0||!di){joyFailed=1;ml->Log(MOD,"DirectInput8 unavailable; keyboard unchanged");return;}
    }
    if(((JiEnum)di->v[4])(di,4,enumJoy,GetForegroundWindow(),1)<0){joyFailed=1;releaseJoys();}
    ml->Log(MOD,"DirectInput scan: %d controllers; status=%d",joyCount,joyFailed);
}
typedef struct { unsigned actions,edges; Binding first; } JoyEvents;
static JoyEvents pollJoys(void){
    JoyEvents e;clear(&e,sizeof e);
    for(int i=0;i<joyCount;i++){
        Joy* j=&joys[i];JoyCOM* p=j->device;unsigned char state[MAX_BTN];clear(state,sizeof state);
        // IDirectInputDevice8::Poll is vtable slot 25.
        int32_t rc=((JiSimple)p->v[25])(p);
        if(rc<0||((JiState)p->v[9])(p,sizeof state,state)<0){
            j->ready=0;
            if(((JiSimple)p->v[7])(p)<0)continue;
            ((JiSimple)p->v[25])(p);
            if(((JiState)p->v[9])(p,sizeof state,state)<0)continue;
        }
        for(unsigned n=0;n<j->count;n++){
            unsigned char down=state[n]&0x80;
            if(j->ready&&down&&!j->previous[n]){
                Binding b={j->id,j->ids[n],1};
                if(!e.edges)e.first=b;
                e.edges++;
                for(int a=0;a<2;a++)if(bindingEqual(&b,&bindings[a]))e.actions|=1u<<a;
            }
            j->previous[n]=down;
        }
        j->ready=1;
    }
    return e;
}
static void describeBinding(const Binding* b,char* text,size_t cap){
    if(!b->valid){append(text,cap,"Not assigned");return;}
    for(int i=0;i<joyCount;i++)if(guidEqual(&b->id,&joys[i].id)){
        append(text,cap,"#");appendNum(text,cap,i+1);append(text,cap," ");append(text,cap,joys[i].name);
        append(text,cap," / button ");appendNum(text,cap,b->button+1);
        if(!joys[i].ready)append(text,cap," (offline)");
        return;
    }
    append(text,cap,"Controller offline / button ");appendNum(text,cap,b->button+1);
}
