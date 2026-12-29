/* Windows-compatible runtime adapters for the GNU PE cross-build.
   Never import optional CRT exports at DLL load. Resolve the small set of
   Windows CRT routines when the settings window is first opened. The core
   camera and joystick functions remain usable even if resolution fails. */
#include <stddef.h>
#include <stdint.h>
#include <stdarg.h>
#include "modloader.h"
typedef int (*VPrint)(uint64_t,char*,size_t,const char*,void*,va_list);
typedef int (*LegacyPrint)(char*,size_t,const char*,va_list);
typedef int (*LegacyCount)(const char*,va_list);
typedef int (*VScan)(uint64_t,const char*,size_t,const char*,void*,va_list);
typedef double (*Math1)(double);
typedef double (*Math2)(double,double);
typedef void (*Sort)(void*,size_t,size_t,int(*)(const void*,const void*));
typedef double (*ParseDouble)(const char*,char**);
static VPrint printFn;
static LegacyPrint legacyPrint;
static LegacyCount legacyCount;
static VScan scanFn;
static Math1 acosFn,cosFn,logFn,sinFn;
static Math2 atanFn,modFn,powFn;
static Sort sortFn;
static ParseDouble parseFn;
static HMODULE ucrt,msvcrt;
static int ready;
static FARPROC resolve(const char* name){
    FARPROC f=ucrt?GetProcAddress(ucrt,name):0;
    if(!f&&msvcrt)f=GetProcAddress(msvcrt,name);
    return f;
}
int TrackGuiRuntimeInit(const MLApi* api){
    if(ready)return 1;
    // Load only trusted system DLLs. Keep references until process exit.
    if(!ucrt)ucrt=LoadLibraryExW(L"ucrtbase.dll",0,0x800);
    if(!msvcrt)msvcrt=LoadLibraryExW(L"msvcrt.dll",0,0x800);
    int missing=0;
#define NEED(type,field,name) do {field=(type)resolve(name);if(!field){missing++;if(api)api->Log("trackir","GUI runtime missing export: %s",name);}}while(0)
    // The exported UCRT entry point is vsprintf (not vsnprintf).
    // C99 snprintf semantics are selected by option bit 0x2.
    printFn=(VPrint)resolve("__stdio_common_vsprintf");
    if(printFn){
        if(api)api->Log("trackir","GUI format backend: UCRT __stdio_common_vsprintf");
    }else{
        NEED(LegacyPrint,legacyPrint,"_vsnprintf");
        NEED(LegacyCount,legacyCount,"_vscprintf");
        if(legacyPrint&&legacyCount&&api)api->Log("trackir","GUI format backend: legacy _vsnprintf + _vscprintf");
    }
    NEED(VScan,scanFn,"__stdio_common_vsscanf");
    NEED(Math1,acosFn,"acos");
    NEED(Math1,cosFn,"cos");
    NEED(Math1,logFn,"log");
    NEED(Math1,sinFn,"sin");
    NEED(Math2,atanFn,"atan2");
    NEED(Math2,modFn,"fmod");
    NEED(Math2,powFn,"pow");
    NEED(Sort,sortFn,"qsort");
    NEED(ParseDouble,parseFn,"strtod");
#undef NEED
    if(missing){if(api)api->Log("trackir","GUI runtime unavailable (%d missing); keyboard/joystick tracking still active",missing);return 0;}
    ready=1;
    if(api)api->Log("trackir","GUI runtime ready (delay resolved; no static CRT dependency)");
    return 1;
}
/* Memory functions can be called before the UI is requested. These local
   versions also avoid exports MSVC may normally implement as intrinsics. */
void* memcpy(void* dst,const void* src,size_t n){
    unsigned char* d=dst;const unsigned char* s=src;
    while(n--)*d++=*s++;
    return dst;
}
void* memmove(void* dst,const void* src,size_t n){
    unsigned char* d=dst;const unsigned char* s=src;
    if((uintptr_t)d<=(uintptr_t)s){for(size_t i=0;i<n;i++)d[i]=s[i];}
    else while(n){n--;d[n]=s[n];}
    return dst;
}
void* memset(void* dst,int c,size_t n){unsigned char* d=dst;while(n--)*d++=(unsigned char)c;return dst;}
int memcmp(const void* a,const void* b,size_t n){
    const unsigned char* x=a,*y=b;while(n--){if(*x!=*y)return (int)*x-(int)*y;x++;y++;}return 0;
}
void* memchr(const void* a,int c,size_t n){const unsigned char* p=a;while(n--){if(*p==(unsigned char)c)return (void*)p;p++;}return 0;}
size_t strlen(const char* p){const char* q=p;while(*q)q++;return (size_t)(q-p);}
int strcmp(const char* a,const char* b){while(*a&&*a==*b){a++;b++;}return (unsigned char)*a-(unsigned char)*b;}
int strncmp(const char* a,const char* b,size_t n){while(n&&*a&&*a==*b){a++;b++;n--;}return n?(unsigned char)*a-(unsigned char)*b:0;}
char* strncpy(char* dst,const char* src,size_t n){size_t i=0;for(;i<n&&src[i];i++)dst[i]=src[i];for(;i<n;i++)dst[i]=0;return dst;}
char* strchr(const char* s,int c){while(*s){if(*s==(char)c)return (char*)s;s++;}return (char)c==0?(char*)s:0;}
/* Float math uses the standard double exports, available on Windows even
   when a float variant or an intrinsic is not exported by the system CRT. */
float fabsf(float f){union {float f;uint32_t i;} x={f};x.i&=0x7fffffffu;return x.f;}
double fabs(double f){union {double f;uint64_t i;} x={f};x.i&=UINT64_C(0x7fffffffffffffff);return x.f;}
float sqrtf(float x){float y;__asm__("sqrtss %1,%0":"=x"(y):"x"(x));return y;}
float ceilf(float x){if(!(x>-8388608.f&&x<8388608.f)||x==0.f)return x;int i=(int)x;return (float)i<x?(float)(i+1):(float)i;}
float acosf(float x){return (float)acosFn((double)x);}
float cosf(float x){return (float)cosFn((double)x);}
float sinf(float x){return (float)sinFn((double)x);}
float logf(float x){return (float)logFn((double)x);}
double log(double x){return logFn(x);}
float atan2f(float a,float b){return (float)atanFn((double)a,(double)b);}
float fmodf(float a,float b){return (float)modFn((double)a,(double)b);}
float powf(float a,float b){return (float)powFn((double)a,(double)b);}
double pow(double a,double b){return powFn(a,b);}
void qsort(void* a,size_t n,size_t s,int(*cmp)(const void*,const void*)){sortFn(a,n,s,cmp);}
double strtod(const char* a,char** b){return parseFn(a,b);}
int vsnprintf(char* b,size_t n,const char* f,va_list args){
    if(printFn)return printFn(2,b,n,f,0,args);
    // Legacy CRT can truncate without NUL and return -1. Count first so
    // we provide standard snprintf return and termination semantics.
    va_list copy;va_copy(copy,args);
    int needed=legacyCount(f,copy);va_end(copy);
    if(b&&n){
        if(needed<0){b[0]=0;return -1;}
        va_copy(copy,args);
        int written=legacyPrint(b,n,f,copy);va_end(copy);
        if(written<0&&(size_t)needed<n){b[0]=0;return -1;}
        b[(size_t)needed<n?(size_t)needed:n-1]=0;
    }
    return needed;
}
int __isoc23_sscanf(const char* b,const char* f,...){va_list a;va_start(a,f);int rc=scanFn(0,b,(size_t)-1,f,0,a);va_end(a);return rc;}
int __isoc99_sscanf(const char* b,const char* f,...){va_list a;va_start(a,f);int rc=scanFn(0,b,(size_t)-1,f,0,a);va_end(a);return rc;}
// Only used by ImGui debug paths; do not activate process stdout or register
// destruction of game-owned memory on shutdown.
int printf(const char* f,...){(void)f;return 0;}
int atexit(void (*f)(void)){(void)f;return 0;}
