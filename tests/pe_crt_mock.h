/* Host-side Microsoft ABI -> Linux CRT adapters. Only in test executable. */
#include <math.h>
#include <ctype.h>
typedef __builtin_ms_va_list MVA;
#define M1(t,n) static MS t mock_##n(t a){return n(a);}
#define M2(t,n) static MS t mock_##n(t a,t b){return n(a,b);}
M1(float,acosf) M1(float,ceilf) M1(float,cosf) M1(double,fabs) M1(float,fabsf)
M1(double,acos) M1(double,cos) M1(double,sin) M2(double,atan2) M2(double,fmod) M1(double,log) M1(float,logf) M1(float,sinf) M1(float,sqrtf)
M2(float,atan2f) M2(float,fmodf) M2(double,pow) M2(float,powf)
#undef M1
#undef M2
static MS void* mock_memchr(const void* a,int c,size_t n){return memchr(a,c,n);}
static MS int mock_memcmp(const void* a,const void* b,size_t n){return memcmp(a,b,n);}
static MS void* mock_memcpy(void* a,const void* b,size_t n){return memcpy(a,b,n);}
static MS void* mock_memmove(void* a,const void* b,size_t n){return memmove(a,b,n);}
static MS void* mock_memset(void* a,int b,size_t n){return memset(a,b,n);}
static MS char* mock_strchr(const char* a,int c){return strchr(a,c);}
static MS int mock_strcmp(const char* a,const char* b){return strcmp(a,b);}
static MS size_t mock_strlen(const char* a){return strlen(a);}
static MS int mock_strncmp(const char* a,const char* b,size_t n){return strncmp(a,b,n);}
static MS char* mock_strncpy(char* a,const char* b,size_t n){return strncpy(a,b,n);}
static MS double mock_strtod(const char* a,char** b){return strtod(a,b);}
static int (MS *cmp_ms)(const void*,const void*);
static int cmp_sys(const void*a,const void*b){return cmp_ms(a,b);}
static MS void mock_qsort(void* p,size_t n,size_t s,int (MS *cmp)(const void*,const void*)){cmp_ms=cmp;qsort(p,n,s,cmp_sys);}
// Supports the standard formats used in the tested UI (including width and precision).
static MS int mock___stdio_common_vsprintf(uint64_t opts,char* out,size_t cap,const char* format,void* loc,MVA args){
 size_t count=0;char tmp[4096];
#define OUT(c) do{char outChar=(c);if(out&&count+1<cap)out[count]=outChar;count++;}while(0)
 for(const char* f=format;*f;){
  if(*f!='%'){OUT(*f++);continue;}f++;
  if(*f=='%'){OUT('%');f++;continue;}
  char spec[64]="%";size_t l=1;
  while(*f&&strchr("-+ #0",*f))spec[l++]=*f++;
  if(*f=='*'){int n=__builtin_va_arg(args,int);l+=snprintf(spec+l,sizeof spec-l,"%d",n);f++;}
  else while(isdigit((unsigned char)*f))spec[l++]=*f++;
  if(*f=='.'){spec[l++]=*f++;if(*f=='*'){int n=__builtin_va_arg(args,int);l+=snprintf(spec+l,sizeof spec-l,"%d",n<0?0:n);f++;}else while(isdigit((unsigned char)*f))spec[l++]=*f++;}
  int ll=0;while(*f&&strchr("hljztL",*f)){if(*f=='l'||*f=='j'||*f=='z'||*f=='t')ll++;spec[l++]=*f++;}
  char k=*f++;spec[l++]=k;spec[l]=0;int n;
  if(k=='s'){const char* v=__builtin_va_arg(args,const char*);n=snprintf(tmp,sizeof tmp,spec,v?v:"(null)");}
  else if(k=='p'){void* v=__builtin_va_arg(args,void*);n=snprintf(tmp,sizeof tmp,spec,v);}
  else if(strchr("fFeEgGaA",k)){double v=__builtin_va_arg(args,double);n=snprintf(tmp,sizeof tmp,spec,v);}
  else if(strchr("di",k)){if(ll)n=snprintf(tmp,sizeof tmp,spec,__builtin_va_arg(args,long long));else n=snprintf(tmp,sizeof tmp,spec,__builtin_va_arg(args,int));}
  else if(strchr("uoxX",k)){if(ll)n=snprintf(tmp,sizeof tmp,spec,__builtin_va_arg(args,unsigned long long));else n=snprintf(tmp,sizeof tmp,spec,__builtin_va_arg(args,unsigned));}
  else if(k=='c')n=snprintf(tmp,sizeof tmp,spec,__builtin_va_arg(args,int));
  else {fprintf(stderr,"unhandled format %s\n",spec);abort();}
  assert(n>=0&&n<(int)sizeof tmp);for(int j=0;j<n;j++)OUT(tmp[j]);
 }
 if(out&&cap)out[count<cap?count:cap-1]=0;
 return (int)count;
#undef OUT
}
static MS int mock___stdio_common_vsscanf(uint64_t opt,const char* b,size_t len,const char* f,void* loc,MVA args){
 // No keyboard numeric input is enabled and no ini is loaded in the headless test.
 fprintf(stderr,"unexpected sscanf: %s\n",f);abort();
}

static MS int mock__vscprintf(const char* fmt,MVA args){return mock___stdio_common_vsprintf(2,0,0,fmt,0,args);}
static MS int mock__vsnprintf(char* b,size_t n,const char* fmt,MVA args){
 int k=mock___stdio_common_vsprintf(2,b,n,fmt,0,args);
 // Old _vsnprintf returns -1 on truncation.
 if(k>=0&&(size_t)k>=n){if(n)b[n-1]='X';return -1;}return k;
}
