// Eigener Testlader: startet ein VISE-Windows-Plugin unter Linux, ausserhalb des Spiels.
#define _GNU_SOURCE
#include <stdio.h>
#include <math.h>
#include <stdlib.h>
#include <string.h>
#include <stdint.h>
#include <stdarg.h>
#include <pthread.h>
#include <unistd.h>
#include <fcntl.h>
#include <signal.h>
#include <time.h>
#include <sched.h>
#include <malloc.h>
#include <ucontext.h>
#include <sys/mman.h>
#include <sys/stat.h>
#include <sys/syscall.h>
#include <asm/prctl.h>
#define W __attribute__((ms_abi))
typedef uint8_t u8; typedef uint16_t u16; typedef uint32_t u32; typedef uint64_t u64;
typedef struct { const char *p; u64 n; } sv;
static u8 *base; static u32 imgsize; static u8 *raw; static char plug[512];
#define GAME 0x140000000ull
#ifdef OHNE_VISE
#define EXE "Z:\\super\\gta6.exe"
#else
#define EXE "Z:\\spiel\\gta6.exe"
#endif
#ifdef ALS_MOD
static u64 FAKE;static char EXE_[600];
#undef EXE
#define EXE EXE_
#define FH 0x7a000000ull
static void say(const char*f,...);
#else
#define FAKE 0x190000000ull
#define FH 0x10000ull
#endif
static void*ffx_fn;
static u32 rd32(const void*p){u32 v;memcpy(&v,p,4);return v;}
#ifndef ALS_MOD
static void say(const char*f,...){char b[2048];va_list a;va_start(a,f);int n=vsnprintf(b,sizeof b,f,a);va_end(a);if(n>2047)n=2047;write(1,b,n);}
#endif
// ---- Thread-Umgebung
// Thread-Werte nur ueber diese gewoehnliche Linux-Funktion: greift eine Windows-Funktion (W) direkt auf __thread zu,
// ruft GCC __tls_get_addr, ohne rsi zu sichern. Beim ersten Zugriff je Thread geht das Register des Aufrufers verloren.
typedef struct{u64 teb_[64],tlsarr_[64];void*fls_[128];u32 lasterr_,mytid_;char hold_[1024];void*ich_;u64*meinTls_;}tsp;
__attribute__((noipa,noinline)) static tsp*faden(void){static __thread tsp t;return &t;}
#define teb (faden()->teb_)
#define tlsarr (faden()->tlsarr_)
#define fls (faden()->fls_)
#define lasterr (faden()->lasterr_)
#define mytid (faden()->mytid_)
#define meinTls (faden()->meinTls_)
static u32 *tlsidx; static u8 *tlsraw; static u64 tlslen, tlszero;
static void thread_env(void){ u8*d=calloc(1,tlslen+tlszero+64); memcpy(d,tlsraw,tlslen); tlsarr[0]=(u64)d; memset(teb,0,sizeof teb);
 teb[1]=(u64)&d; teb[2]=(u64)&d-6*1024*1024; teb[6]=(u64)teb; teb[11]=(u64)tlsarr; syscall(SYS_arch_prctl,ARCH_SET_GS,teb); }
// ---- Namen
// UTF-16 nach UTF-8 und zurueck; schneidet nur zwischen ganzen Zeichen ab. Ergebnis: 1 = alles passte
static int w2a(const u16*s,char*d,int n){int k=0;if(n<1)return 0;while(s&&*s){u32 c=*s++;if(c>>10==0x36&&*s>>10==0x37)c=0x10000+((c&1023)<<10|(*s++&1023));int l=c<128?1:c<2048?2:c<65536?3:4;if(k+l>=n){d[k]=0;return 0;}if(l==1)d[k]=c;else{static const u8 kopf[5]={0,0,0xc0,0xe0,0xf0};for(int i=l-1;i;i--,c>>=6)d[k+i]=0x80|(c&63);d[k]=kopf[l]|c;}k+=l;}d[k]=0;return 1;}
static int a2w(const char*q,u16*d,int n){const u8*s=(const u8*)q;int k=0;if(n<1)return 0;while(s&&*s){u32 c=*s++;int z=c>=0xf0?3:c>=0xe0?2:c>=0xc0?1:0;if(z){c&=0x3f>>z;while(z--&&(*s&0xc0)==0x80)c=c<<6|(*s++&63);}int l=c>0xffff?2:1;if(k+l>=n){d[k]=0;return 0;}if(l==2){c-=0x10000;d[k]=0xd800|c>>10;d[k+1]=0xdc00|(c&1023);}else d[k]=c;k+=l;}d[k]=0;return 1;}
static void lpath(const char*s,char*d){ if(s[0]&&s[1]==':')s+=2; int i=0;for(;s[i]&&i<1000;i++)d[i]=s[i]=='\\'?'/':s[i]; d[i]=0;}
static W void* HeapAlloc_(void*h,u32 f,u64 n){return calloc(1,n?n:1);} static W int HeapFree_(void*h,u32 f,void*p){free(p);return 1;}
static W void* HeapReAlloc_(void*h,u32 f,void*p,u64 n){return realloc(p,n);} static W u64 HeapSize_(void*h,u32 f,void*p){return malloc_usable_size(p);}
static W void* GetProcessHeap_(void){return (void*)1;}
static W void* VirtualAlloc_(void*a,u64 n,u32 t,u32 p){ int pr=PROT_READ|PROT_WRITE|((p&0xf0)?PROT_EXEC:0); n=(n+4095)&~4095ull;
 void*r=mmap(a,n,pr,MAP_PRIVATE|MAP_ANONYMOUS|(a?MAP_FIXED_NOREPLACE:0),-1,0); return r==MAP_FAILED?0:r;}
static W int VirtualFree_(void*a,u64 n,u32 t){return 1;}
static W int VirtualProtect_(void*a,u64 n,u32 p,u32*o){u64 s=(u64)a&~4095ull,e=((u64)a+n+4095)&~4095ull; if(o)*o=0x20; return !mprotect((void*)s,e-s,PROT_READ|(p&0xcc?PROT_WRITE:0)|(p&0xf0?PROT_EXEC:0));}
typedef struct{u64 b,ab;u32 ap,x;u64 sz;u32 st,pr,ty,y;}mbi;
static W u64 VirtualQuery_(void*a,mbi*m,u64 n){ FILE*f=fopen("/proc/self/maps","r"); char l[600]; u64 A=(u64)a&~4095ull,prev=0; memset(m,0,48);
 while(fgets(l,600,f)){u64 s,e;char p[8];sscanf(l,"%lx-%lx %4s",&s,&e,p); if(A<s){m->b=A;m->sz=s-A;m->st=0x10000;m->pr=1;break;} if(A<e){m->b=A;m->ab=s;m->sz=e-A;m->st=0x1000;m->ty=0x1000000;
  m->pr=p[2]=='x'?(p[1]=='w'?0x40:0x20):p[1]=='w'?4:p[0]=='r'?2:1;m->ap=m->pr;break;} prev=e;} fclose(f); return m->b||m->sz?48:0;}
typedef struct{W u32(*fn)(void*);void*arg;}ts;
static void* tmain(void*p){ts t=*(ts*)p;free(p);thread_env();stack_t ss={malloc(65536),0,65536};sigaltstack(&ss,0);t.fn(t.arg);return 0;}
static W void* CreateThread_(void*s,u64 st,void*fn,void*arg,u32 fl,u32*id){ts*t=malloc(sizeof*t);t->fn=fn;t->arg=arg;pthread_t h;pthread_attr_t a;pthread_attr_init(&a);pthread_attr_setstacksize(&a,8<<20);
 pthread_create(&h,&a,tmain,t);say("[lader] Thread +%lx\n",(u64)fn-(u64)base);return (void*)h;}
typedef struct{pthread_mutex_t m;pthread_cond_t c;int on,man;}ev; static ev*evs[64];static int nev;
static W void* CreateEventW_(void*s,int man,int on,void*n){ev*e=calloc(1,sizeof*e);pthread_mutex_init(&e->m,0);pthread_cond_init(&e->c,0);e->man=man;e->on=on;evs[nev++]=e;return e;}
static W int SetEvent_(ev*e){pthread_mutex_lock(&e->m);e->on=1;pthread_cond_broadcast(&e->c);pthread_mutex_unlock(&e->m);return 1;}
static W u32 WaitForSingleObject_(void*h,u32 ms){int k=0;for(int i=0;i<nev;i++)k|=evs[i]==h; if(!k){usleep(1000);return 0;} ev*e=h;struct timespec t;clock_gettime(CLOCK_REALTIME,&t);t.tv_sec+=ms==~0u?1000:ms/1000;t.tv_nsec+=ms==~0u?0:(ms%1000)*1000000l;if(t.tv_nsec>999999999){t.tv_sec++;t.tv_nsec-=1000000000;}
 pthread_mutex_lock(&e->m);int r=0;while(!e->on&&!r)r=pthread_cond_timedwait(&e->c,&e->m,&t);u32 v=e->on?0:258;if(!e->man)e->on=0;pthread_mutex_unlock(&e->m);return v;}
static W void Sleep_(u32 ms){usleep(ms*1000ull+1);}
// SRW: -1 exklusiv, >0 geteilt
static W int TryAcquireSRWLockExclusive_(int64_t*l){int64_t z=0;return __atomic_compare_exchange_n(l,&z,-1,0,5,5);}
static W void AcquireSRWLockExclusive_(int64_t*l){while(!TryAcquireSRWLockExclusive_(l))sched_yield();}
static W void ReleaseSRWLockExclusive_(int64_t*l){__atomic_store_n(l,0,5);}
static W void AcquireSRWLockShared_(int64_t*l){for(;;){int64_t v=__atomic_load_n(l,5);if(v>=0&&__atomic_compare_exchange_n(l,&v,v+1,0,5,5))return;sched_yield();}}
static W void ReleaseSRWLockShared_(int64_t*l){__atomic_sub_fetch(l,1,5);}
static W int SleepConditionVariableSRW_(void*c,int64_t*l,u32 ms,u32 f){ReleaseSRWLockExclusive_(l);usleep(1000);AcquireSRWLockExclusive_(l);return 1;}
static W void WakeAll_(void*c){}
static W int InitCS_(void**c,u32 a,u32 b){pthread_mutex_t*m=malloc(sizeof*m);if(!m){*c=0;lasterr=8;return 0;}pthread_mutexattr_t t;pthread_mutexattr_init(&t);pthread_mutexattr_settype(&t,PTHREAD_MUTEX_RECURSIVE);pthread_mutex_init(m,&t);pthread_mutexattr_destroy(&t);*c=m;return 1;}
static W void EnterCS_(void**c){if(*c)pthread_mutex_lock(*c);} static W void LeaveCS_(void**c){if(*c)pthread_mutex_unlock(*c);} static W void DelCS_(void**c){pthread_mutex_t*m=*c;if(!m)return;*c=0;if(pthread_mutex_destroy(m)){static int z;if(!z++)say("[lader] Sperre noch in Gebrauch, bleibt stehen\n");*c=m;return;}free(m);}
static u32 nfls; static W u32 FlsAlloc_(void*f){u32 i=__atomic_load_n(&nfls,5);do if(i>=128){lasterr=259;return ~0u;}while(!__atomic_compare_exchange_n(&nfls,&i,i+1,0,5,5));return i;} static W void* FlsGetValue_(u32 i){if(i>=128){lasterr=87;return 0;}return fls[i];} static W int FlsSetValue_(u32 i,void*v){if(i>=128){lasterr=87;return 0;}fls[i]=v;return 1;} static W int FlsFree_(u32 i){return 1;}
static W u32 GetLastError_(void){return lasterr;} static W void SetLastError_(u32 e){lasterr=e;}
static W void* ident(void*p){return p;}
static W u64 GetTickCount64_(void){struct timespec t;clock_gettime(CLOCK_MONOTONIC,&t);return t.tv_sec*1000ull+t.tv_nsec/1000000;}
static W int QPC_(u64*o){struct timespec t;clock_gettime(CLOCK_MONOTONIC,&t);*o=t.tv_sec*10000000ull+t.tv_nsec/100;return 1;} static W int QPF_(u64*o){*o=10000000;return 1;}
static W void FileTime_(u64*o){*o=time(0)*10000000ull+116444736000000000ull;}
static W u32 Tid_(void){return gettid();} static W u32 Pid_(void){return getpid();} static W void* CurP_(void){return (void*)-1;} static W void* CurT_(void){return (void*)-2;}
static W void SysInfo_(u32*o){memset(o,0,48);o[0]=9;o[1]=4096;*(u64*)(o+2)=0x10000;*(u64*)(o+4)=0x7ffffffeffff;*(u64*)(o+6)=0xffff;o[8]=16;o[9]=8664;o[10]=65536;}
static W int CpuFeat_(u32 f){return f==10||f==23||f==17||f==39||f==40||f==6;}
static W int one(void){return 1;} static W u64 zero(void){return 0;} 
static W u32 GetACP_(void){return 1252;} static W int CPInfo_(u32 c,u8*o){memset(o,0,20);*(u32*)o=1;o[4]='?';return 1;}
static W int MB2W_(u32 cp,u32 f,const u8*s,int n,u16*d,int m){if(n<0)n=strlen((char*)s)+1;if(!m)return n;int i=0;for(;i<n&&i<m;i++)d[i]=s[i];return i;}
static W int W2MB_(u32 cp,u32 f,const u16*s,int n,u8*d,int m,void*a,void*b){if(n<0){n=0;while(s[n++]);}if(!m)return n;int i=0;for(;i<n&&i<m;i++)d[i]=(u8)s[i];return i;}
static W int LCMap_(void*l,u32 f,const u16*s,int n,u16*d,int m,void*a,void*b,u64 c){if(n<0){n=0;while(s[n++]);}if(!m)return n;for(int i=0;i<n&&i<m;i++)d[i]=(f&0x100)&&s[i]>='A'&&s[i]<='Z'?s[i]+32:(f&0x200)&&s[i]>='a'&&s[i]<='z'?s[i]-32:s[i];return n;}
static W int StrType_(u32 t,const u16*s,int n,u16*o){if(n<0){n=0;while(s[n++]);}for(int i=0;i<n;i++){u16 c=s[i],r=0x200;if(c>='A'&&c<='Z')r|=0x101;if(c>='a'&&c<='z')r|=0x102;if(c>='0'&&c<='9')r|=4;if(c==32||(c>8&&c<14))r|=8;o[i]=r;}return 1;}
static W int cmpft(u64*a,u64*b){return *a<*b?-1:*a>*b;} static W int LCMapW_(u32 l,u32 f,const u16*s,int n,u16*d,int m){return LCMap_(0,f,s,n,d,m,0,0,0);}
static u16 cmdw[]={'g',0},envw[]={0,0}; static W void* CmdA_(void){return "g";} static W void* CmdW_(void){return cmdw;} static W void* EnvW_(void){return envw;}
static W void Startup_(u8*o){memset(o,0,104);*(u32*)o=104;}
// ---- Module
static W void* ModW_(const u16*n){char a[300];if(!n)return (void*)GAME;w2a(n,a,300);{static char g[8][64];static int gn;int i=0;while(i<gn&&strncmp(g[i],a,63))i++;if(i==gn&&gn<8){snprintf(g[gn++],64,"%s",a);say("[lader] GetModuleHandle %s\n",a);}}if(strcasestr(a,"user32"))return (void*)0x1111;if(strcasestr(a,"kernel32"))return (void*)0x2222;return 0;}
static W void* LoadW_(const u16*n){char a[300];w2a(n,a,300);say("[lader] LoadLibrary %s -> nein\n",a);lasterr=126;return 0;}
static W void* LoadExW_(const u16*n,void*f,u32 g){return LoadW_(n);}
extern __attribute__((visibility("hidden"))) char __ehdr_start,_end;
static W int ModExA_(u32 f,void*a,void**o){*o=0;if(f&4){u64 x=(u64)a;if(x>=GAME&&x<GAME+0x10000000)*o=(void*)GAME;else if(x>=FAKE&&x<FAKE+65536)*o=(void*)FAKE;
#ifdef OHNE_VISE
else if(x>=(u64)&__ehdr_start&&x<(u64)&_end)*o=(void*)0x3333;
#else
else if(x>=(u64)&__ehdr_start&&x<(u64)&_end)*o=(void*)FAKE;
#endif
else if(x>=(u64)base&&x<(u64)base+imgsize)*o=base;}return *o!=0;}
static W u32 ModFileA_(void*m,char*o,u32 n){return snprintf(o,n,"%s",m==base?plug:(u64)m==FAKE?"Z:\\spiel\\amd_fidelityfx_dx12.dll":EXE);}
static W u32 ModFileW_(void*m,u16*o,u32 n){char b[1024];ModFileA_(m,b,1024);if(!n)return 0;int g=a2w(b,o,n);if(!g){lasterr=122;return n;}u32 k=0;while(o[k])k++;return k;}
static W int EnumMod_(void*p,u64*o,u32 cb,u32*need){o[0]=GAME;if(cb>=16)o[1]=FAKE;*need=ffx_fn?16:8;return 1;}
static void* lookup(const char*n);
static W void* Proc_(void*m,const char*n){void*p=(u64)m==FAKE?(strcmp(n,"ffxDispatch")?0:ffx_fn):lookup(n);if((u64)m==FAKE&&!p)return 0;say("[lader] GetProcAddress %s %s\n",n,p?"ja":"nein");return p;}
// ---- Ressourcen
static u8* rs; static u32 rsrva;
static u8* rfind(u8*dir,const void*name){int nn=*(u16*)(dir+12),ni=*(u16*)(dir+14);for(int i=0;i<nn+ni;i++){u32 id=rd32(dir+16+8*i),of=rd32(dir+20+8*i);int hit=0;
 if(id>>31){u8*s=rs+(id&0x7fffffff);int l=*(u16*)s;if((u64)name>>16){const char*c=name;hit=strlen(c)==l;for(int k=0;k<l&&hit;k++)hit=(c[k]|32)==(s[2+2*k]|32);}}else if(!((u64)name>>16))hit=id==(u32)(u64)name;
 if(hit)return rs+(of&0x7fffffff);}return 0;}
static W void* FindRes_(void*m,const void*name,const void*type){u8*d=rfind(rs,type);if(!d)return 0;d=rfind(d,name);if(!d)return 0;return rs+(rd32(d+20)&0x7fffffff);}
static W void* LoadRes_(void*m,u8*e){return base+rd32(e);} static W u32 SizeRes_(void*m,u8*e){return rd32(e+4);}
static W int EnumRes_(void*m,const void*type,W int(*cb)(void*,const void*,char*,u64),u64 p){u8*d=rfind(rs,type);if(!d)return 0;int nn=*(u16*)(d+12);for(int i=0;i<nn;i++){u8*s=rs+(rd32(d+16+8*i)&0x7fffffff);char b[256];int l=*(u16*)s,k=0;for(;k<l;k++)b[k]=s[2+2*k];b[k]=0;if(!cb(m,type,b,p))break;}return 1;}
// ---- Dateien
static W void* CreateFileA_(const char*n,u32 acc,u32 sh,void*s,u32 disp,u32 fl,void*t){char p[1024];lpath(n,p);int f=open(p,(acc&0x40000000)?O_RDWR|O_CREAT|(disp==2?O_TRUNC:0):O_RDONLY,0644);say("[lader] Datei %s %s\n",p,f<0?"fehlt":"offen");if(f<0){lasterr=2;return (void*)-1;}return (void*)(FH+(u64)f);}
#ifdef OHNE_VISE
static void lpathW(const u16*n,char*d);
#define WPFAD(n,p) lpathW(n,p)
#else
#define WPFAD(n,p) w2a(n,p,1024)
#endif
static W void* CreateFileW_(const u16*n,u32 a,u32 b,void*c,u32 d,u32 e,void*f){char p[1024];WPFAD(n,p);return CreateFileA_(p,a,b,c,d,e,f);}
static W int ReadFile_(void*h,void*b,u32 n,u32*r,void*o){ssize_t k=read((int)((u64)h-FH),b,n);if(r)*r=k<0?0:k;return k>=0;}
static W int WriteFile_(void*h,void*b,u32 n,u32*r,void*o){ssize_t k=write((int)((u64)h-FH),b,n);if(r)*r=k<0?0:k;return k>=0;}
static W int Close_(void*h){u64 v=(u64)h;if(v>=FH&&v<FH+0x10000)close((int)(v-FH));return 1;}
static W int FSize_(void*h,u64*o){struct stat s;fstat((int)((u64)h-FH),&s);*o=s.st_size;return 1;}
static W int Seek_(void*h,int64_t d,int64_t*o,u32 w){off_t k=lseek((int)((u64)h-FH),d,w);if(o)*o=k;return k>=0;}
static W int FAttr_(const char*n,int l,u32*o){char p[1024];struct stat s;lpath(n,p);if(stat(p,&s)){lasterr=2;return 0;}memset(o,0,36);o[0]=S_ISDIR(s.st_mode)?16:32;*(u64*)(o+5)=s.st_mtime*10000000ull+s.st_mtim.tv_nsec/100+116444736000000000ull;o[8]=s.st_size;return 1;}
static W void* minus1(void){lasterr=2;return (void*)-1;} static W u32 FType_(void*h){return 1;}
static W u32 Ini_(const char*sec,const char*key,const char*def,char*out,u32 n,const char*file){char p[1024];lpath(file,p);FILE*f=fopen(p,"r");char l[1024],cur[256]="";const char*v=def?def:"";char*hold=faden()->hold_;
 if(f){while(fgets(l,1024,f)){char*s=l;while(*s==32||*s==9)s++;s[strcspn(s,"\r\n")]=0;if(*s=='['){snprintf(cur,256,"%.*s",(int)strcspn(s+1,"]"),s+1);continue;}if(*s==';'||strcasecmp(cur,sec))continue;char*e=strchr(s,'=');if(!e)continue;char*k=e;while(k>s&&(k[-1]==32))k--;*k=0;if(key&&!strcasecmp(s,key)){e++;while(*e==32)e++;snprintf(hold,1024,"%s",e);v=hold;break;}}fclose(f);}
 return snprintf(out,n,"%s",v);}
static W void Exit_(u32 c){say("[lader] ExitProcess %u\n",c);_exit(3);}
static W void Raise_(u32 c,u32 f,u32 n,u64*a){say("[lader] Ausnahme %x von +%lx\n",c,(u64)__builtin_return_address(0)-(u64)base);_exit(4);}
#ifdef VORHER
#include VORHER
#endif
#define E(n,f) {#n,(void*)f}
static struct{const char*n;void*f;}tab[]={E(HeapAlloc,HeapAlloc_),E(HeapFree,HeapFree_),E(HeapReAlloc,HeapReAlloc_),E(HeapSize,HeapSize_),E(GetProcessHeap,GetProcessHeap_),E(VirtualAlloc,VirtualAlloc_),E(VirtualFree,VirtualFree_),E(VirtualProtect,VirtualProtect_),E(VirtualQuery,VirtualQuery_),
E(CreateThread,CreateThread_),E(CreateEventW,CreateEventW_),E(SetEvent,SetEvent_),E(WaitForSingleObject,WaitForSingleObject_),E(Sleep,Sleep_),E(AcquireSRWLockExclusive,AcquireSRWLockExclusive_),E(ReleaseSRWLockExclusive,ReleaseSRWLockExclusive_),E(AcquireSRWLockShared,AcquireSRWLockShared_),E(ReleaseSRWLockShared,ReleaseSRWLockShared_),E(TryAcquireSRWLockExclusive,TryAcquireSRWLockExclusive_),E(SleepConditionVariableSRW,SleepConditionVariableSRW_),E(WakeAllConditionVariable,WakeAll_),
E(InitializeCriticalSectionEx,InitCS_),E(EnterCriticalSection,EnterCS_),E(LeaveCriticalSection,LeaveCS_),E(DeleteCriticalSection,DelCS_),E(FlsAlloc,FlsAlloc_),E(FlsGetValue,FlsGetValue_),E(FlsSetValue,FlsSetValue_),E(FlsFree,FlsFree_),E(GetLastError,GetLastError_),E(SetLastError,SetLastError_),E(EncodePointer,ident),E(DecodePointer,ident),E(LockResource,ident),
E(GetTickCount64,GetTickCount64_),E(QueryPerformanceCounter,QPC_),E(QueryPerformanceFrequency,QPF_),E(GetSystemTimeAsFileTime,FileTime_),E(GetCurrentThreadId,Tid_),E(GetCurrentProcessId,Pid_),E(GetCurrentProcess,CurP_),E(GetCurrentThread,CurT_),E(GetSystemInfo,SysInfo_),E(IsProcessorFeaturePresent,CpuFeat_),E(FlushInstructionCache,one),E(SetThreadPriority,one),E(IsDebuggerPresent,zero),E(SetUnhandledExceptionFilter,zero),E(InitializeSListHead,zero),E(InterlockedFlushSList,zero),
E(GetACP,GetACP_),E(GetOEMCP,GetACP_),E(IsValidCodePage,one),E(GetCPInfo,CPInfo_),E(MultiByteToWideChar,MB2W_),E(WideCharToMultiByte,W2MB_),E(LCMapStringEx,LCMap_),E(GetStringTypeW,StrType_),E(GetCommandLineA,CmdA_),E(GetCommandLineW,CmdW_),E(GetEnvironmentStringsW,EnvW_),E(FreeEnvironmentStringsW,one),E(GetStartupInfoW,Startup_),E(GetStdHandle,zero),E(GetFileType,FType_),E(FreeLibrary,one),
E(GetModuleHandleW,ModW_),E(LoadLibraryW,LoadW_),E(LoadLibraryExW,LoadExW_),E(GetModuleHandleExA,ModExA_),E(GetModuleHandleExW,ModExA_),E(GetModuleFileNameA,ModFileA_),E(GetModuleFileNameW,ModFileW_),E(K32EnumProcessModules,EnumMod_),E(GetProcAddress,Proc_),E(FindResourceA,FindRes_),E(LoadResource,LoadRes_),E(SizeofResource,SizeRes_),E(EnumResourceNamesA,EnumRes_),
E(CreateFileA,CreateFileA_),E(CreateFileW,CreateFileW_),E(ReadFile,ReadFile_),E(WriteFile,WriteFile_),E(CloseHandle,Close_),E(GetFileSizeEx,FSize_),E(SetFilePointerEx,Seek_),E(GetFileAttributesExA,FAttr_),E(CompareFileTime,cmpft),E(LCMapStringW,LCMapW_),E(FindFirstFileA,minus1),E(CreateToolhelp32Snapshot,minus1),E(GetPrivateProfileStringA,Ini_),E(ExitProcess,Exit_),E(TerminateProcess,Exit_),E(RaiseException,Raise_),E(RtlPcToFileHeader,zero),
#ifdef ERSATZ
ERSATZ
#endif
};
static void* lookup(const char*n){for(u32 i=0;i<sizeof tab/sizeof*tab;i++)if(!strcmp(tab[i].n,n))return tab[i].f;return 0;}
static char miss[2048][64];static u8 seen[2048];static int nmiss;
static W u64 trap(u64 i){if(!seen[i]){seen[i]=1;say("[lader] noch ohne Ersatz: %s\n",miss[i]);}return 0;}
static u8*stub;static void* mkstub(const char*n){int i=nmiss++;snprintf(miss[i],64,"%s",n);u8*s=stub+32*i;s[0]=0xb9;memcpy(s+1,&i,4);s[5]=0x48;s[6]=0xb8;void*t=trap;memcpy(s+7,&t,8);s[15]=0xff;s[16]=0xe0;return s;}

// ---- Windows-Fehlerbehandlung (__try/__except) nachgebaut
static u32 pdrva,pdn; static const int gr[16]={REG_RAX,REG_RCX,REG_RDX,REG_RBX,REG_RSP,REG_RBP,REG_RSI,REG_RDI,REG_R8,REG_R9,REG_R10,REG_R11,REG_R12,REG_R13,REG_R14,REG_R15};
typedef struct{u64 r[16];u64 x[32];u64 ip;}ctx;
static u8* rfunc(u32 rva){int lo=0,hi=pdn-1;while(lo<=hi){int m=(lo+hi)/2;u8*e=base+pdrva+12*m;if(rva<rd32(e))hi=m-1;else if(rva>=rd32(e+4))lo=m+1;else return e;}return 0;}
static u64 rq(u64 a){u64 v;memcpy(&v,(void*)a,8);return v;}
// rollt einen Rahmen ab, liefert Rahmenbasis
static u64 unroll(ctx*c,u8**scope,u32*frva){u32 rva=c->ip-(u64)base;u8*e=rfunc(rva);*scope=0;u64 fb=c->r[4];if(!e){c->ip=rq(c->r[4]);c->r[4]+=8;return fb;}
 *frva=rd32(e);u32 off=rva-rd32(e);u8*ui=base+rd32(e+8);int first=1;
 for(;;){int fl=ui[0]>>3,n=ui[2],fr=ui[3]&15,fo=ui[3]>>4;u16*cd=(u16*)(ui+4);
  if(first){if(fr&&(off>=ui[1]||1)){int set=0;for(int i=0;i<n;){int o=(cd[i]>>8)&15,co=cd[i]&255;if(o==3&&off>=co)set=1;i+=o==1?((cd[i]>>12)?3:2):o==4||o==8?2:o==5||o==9?3:1;}fb=set?c->r[fr]-16*fo:c->r[4];}
   if((fl&1)&&off>=ui[1]){u8*h=ui+4+2*((n+1)&~1);*scope=h+4;}}
  for(int i=0;i<n;){int co=cd[i]&255,o=(cd[i]>>8)&15,inf=cd[i]>>12,on=!first||off>=co,len=1;
   switch(o){case 0:if(on){c->r[inf]=rq(c->r[4]);c->r[4]+=8;}break;case 1:if(inf){len=3;if(on)c->r[4]+=rd32(cd+i+1);}else{len=2;if(on)c->r[4]+=8*cd[i+1];}break;case 2:if(on)c->r[4]+=8*inf+8;break;
   case 3:if(on)c->r[4]=c->r[fr]-16*fo;break;case 4:len=2;if(on)c->r[inf]=rq(fb+8*cd[i+1]);break;case 5:len=3;if(on)c->r[inf]=rq(fb+rd32(cd+i+1));break;
   case 8:len=2;if(on)memcpy(&c->x[2*inf],(void*)(fb+16*cd[i+1]),16);break;case 9:len=3;if(on)memcpy(&c->x[2*inf],(void*)(fb+rd32(cd+i+1)),16);break;}
   i+=len;}
  if(fl&4){ui=base+rd32(ui+4+2*((n+1)&~1)+8);first=0;continue;}break;}
 c->ip=rq(c->r[4]);c->r[4]+=8;return fb;}
static int nfang;
static void onsig(int s,siginfo_t*si,void*uc){ucontext_t*u=uc;greg_t*g=u->uc_mcontext.gregs;ctx c;for(int i=0;i<16;i++)c.r[i]=g[gr[i]];c.ip=g[REG_RIP];memcpy(c.x,u->uc_mcontext.fpregs->_xmm,256);
 u32 code=s==SIGSEGV?0xc0000005:s==SIGILL?0xc000001d:0x80000003;
 if(c.ip-(u64)base>=0x103000){/* Fehler in unserem Ersatz: hoch bis zum Plugin geht hier nicht */}
 else for(int k=0;k<40&&c.ip-(u64)base<0x103000;k++){ctx vor=c;u8*sc;u32 fr=0;u32 rva=c.ip-(u64)base-(k?1:0);ctx cc=c;u64 fb=unroll(&c,&sc,&fr);
  if(sc){u32 n=rd32(sc);if(n&&n<64)for(u32 i=0;i<n;i++){u32*e=(u32*)(sc+4+16*i);if(!(e[0]<e[1]&&e[1]<0x103000&&e[0]>=fr&&e[0]<fr+0x20000&&e[3]<0x103000))break;if(rva<e[0]||rva>=e[1]||!e[3])continue;
    int ok=1;if(e[2]!=1){struct{u32 code,fl;void*rec,*ad;u32 np,p;u64 inf[15];}er={code,0,0,(void*)g[REG_RIP],2,0,{0,(u64)si->si_addr}};static u8 cr[1232] __attribute__((aligned(16)));memset(cr,0,1232);*(u64*)(cr+0xf8)=g[REG_RIP];void*ep[2]={&er,cr};ok=((W int(*)(void*,u64))(base+e[2]))(ep,fb);}
    if(ok!=1)continue;for(int j=0;j<16;j++)g[gr[j]]=vor.r[j];memcpy(&u->uc_mcontext.fpregs->_xmm[6],&vor.x[12],160);g[REG_RAX]=code;g[REG_RIP]=(u64)base+e[3];if(nfang++<6)say("[lader] Fehler bei +%lx (Adresse %p) wie unter Windows abgefangen\n",rva,si->si_addr);return;}}}
 u64 ip=g[REG_RIP];say("[lader] SIGNAL %d bei %lx (+%lx) Adresse %p\n",s,ip,ip-(u64)base,si->si_addr);u64*sp=(u64*)g[REG_RSP];for(int i=0,k=0;i<400&&k<14;i++)if(sp[i]>(u64)base&&sp[i]<(u64)base+0x103000){say("   +%lx",sp[i]-(u64)base);k++;}say("\n");_exit(5);}
#include "grafik.h"
#ifndef ALS_MOD
#include "bildtest.h"
#endif
#if !defined(OHNE_VISE) && !defined(ALS_MOD)
// ---- VISE-Gastgeber
typedef struct{u32 size;u16 maj,min;void*ctx;void*f[9];}host;
static W void vlog(void*c,int lv,sv*m){say("  VISE| %.*s\n",(int)m->n,m->p);}
static W void(*tick)(void*,double);static void*tuser;
static W int vreg(void*c,void*fn,void*u,u64*h){tick=fn;tuser=u;*h=1;say("[lader] Tick angemeldet\n");return 0;}
static W int vcap(void*c,sv*n,int*o){static int z;if(!z++)say("[lader] Faehigkeit: %.*s\n",(int)n->n,n->p);*o=1;return 0;}
static u64 nat[2048];static int nnat;
static W int vnat(void*c,u64 h,u32*x){int i=0;for(;i<nnat;i++)if(nat[i]==h)break;if(i==nnat&&nnat<2048){nat[nnat++]=h;say("NATIV %016lx\n",h);}return 0;}
static W int vno(void){return 3;}
int main(int ac,char**av){
 setvbuf(stdout,0,_IONBF,0); snprintf(plug,512,"Z:%s",av[1]);for(char*q=plug;*q;q++)if(*q=='/')*q='\\';
 int f=open(av[1],O_RDONLY);struct stat st;fstat(f,&st);raw=mmap(0,st.st_size,PROT_READ,MAP_PRIVATE,f,0);
 int t=open(av[2],O_RDONLY);fstat(t,&st);mmap((void*)GAME,0xc000000,PROT_READ|PROT_WRITE,MAP_PRIVATE|MAP_ANONYMOUS|MAP_FIXED_NOREPLACE|MAP_NORESERVE,-1,0);
 mmap((void*)(GAME+0x1000),st.st_size,PROT_READ|PROT_EXEC,MAP_PRIVATE|MAP_FIXED,t,0);memset((void*)(GAME+0x6e05000),1,4096);
 u8*pe=raw+rd32(raw+60);int ns=*(u16*)(pe+6);u8*op=pe+24;imgsize=rd32(op+56);
 base=mmap((void*)0x180000000,imgsize,PROT_READ|PROT_WRITE|PROT_EXEC,MAP_PRIVATE|MAP_ANONYMOUS|MAP_FIXED_NOREPLACE,-1,0);memcpy(base,raw,rd32(op+60));
 u8*s=op+*(u16*)(pe+20);for(int i=0;i<ns;i++,s+=40)memcpy(base+rd32(s+12),raw+rd32(s+20),rd32(s+16));
 u8*dd=op+112;rsrva=rd32(dd+16);pdrva=rd32(dd+24);pdn=rd32(dd+28)/12;rs=base+rsrva;stub=mmap(0,65536,7,MAP_PRIVATE|MAP_ANONYMOUS,-1,0);
 for(u8*d=base+rd32(dd+8);rd32(d+12);d+=20){u64*in=(u64*)(base+(rd32(d)?rd32(d):rd32(d+16))),*out=(u64*)(base+rd32(d+16));for(;*in;in++,out++){const char*n=(char*)base+(*in&0x7fffffff)+2;void*p=lookup(n);*out=(u64)(p?p:mkstub(n));}}
 u64*tl=(u64*)(base+rd32(dd+72));tlsraw=(u8*)tl[0];tlslen=tl[1]-tl[0];tlsidx=(u32*)tl[2];tlszero=(u32)tl[4];*tlsidx=0;
 static u8 alt[262144];stack_t ss={alt,0,262144};sigaltstack(&ss,0);struct sigaction sa={0};sa.sa_sigaction=onsig;sa.sa_flags=SA_SIGINFO|SA_ONSTACK|SA_NODEFER;sigaction(SIGSEGV,&sa,0);sigaction(SIGILL,&sa,0);sigaction(SIGTRAP,&sa,0);sigaction(SIGBUS,&sa,0);
 thread_env();gfx_vt();
 int r=((W int(*)(void*,u32,void*))(base+rd32(op+16)))(base,1,0);say("[lader] DllMain -> %d\n",r);
 host h={0x58,1,10,(void*)7,{vlog,vreg,vno,vcap,vno,vno,vnat,vno,vno}};u8 info[64]={0};
 r=((W int(*)(void*,void*))(base+0xCC2D0))(&h,info);say("[lader] vise_plugin_init -> %d\n",r);if(r)return r;
 if(ac>4)test_geraet();
 int n=ac>3?atoi(av[3]):300;for(int i=0;i<n;i++){tick(tuser,0.016);usleep(16000);}
 if(ac>4)((W void(*)(double))(base+0x83540))(1e6);
 if(ac>4)test_bild(av[4],atoi(av[5]),atoi(av[6]));
 say("[lader] %d Ticks ueberstanden, %d verschiedene Spielbefehle\n",n,nnat);_exit(0);}

#endif
