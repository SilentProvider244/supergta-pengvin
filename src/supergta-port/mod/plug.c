// Laedt ein unveraendertes SuperGTA-Plugin (.asi) in PengVIns nahen Speicher. Je Plugin eine eigene Bibliothek.
#define _GNU_SOURCE
#define ALS_MOD 1
#define OHNE_VISE 1
#define VORHER "../../vironman-port/lader/super_teile.h"
#include "pengvin_mod.h"
__asm__(".symver asinf,asinf@GLIBC_2.2.5");__asm__(".symver atan2f,atan2f@GLIBC_2.2.5");__asm__(".symver remainderf,remainderf@GLIBC_2.2.5");
#include <semaphore.h>
#include <strings.h>
#include <dlfcn.h>
#include <errno.h>
#include "../../vironman-port/lader/lader.c"
#define VERST __attribute__((visibility("hidden")))
static const pengvin_host_api_t*H;static char name[64],mdir[512];static const _Atomic float*gross;static int fertig,skript;
static u64*antwort(void){return nres_;}
static void say(const char*f,...){static int n;if(strstr(f,"Pruefsummenart"))return;if(n>3000||!H)return;n++;char b[2048];int j=snprintf(b,80,"%s: ",name);va_list a;va_start(a,f);int k=vsnprintf(b+j,sizeof b-j,f,a);va_end(a);k+=j;if(k>2047)k=2047;while(k&&b[k-1]=='\n')k--;H->log(H->ctx,2,(pengvin_utf8_t){(void*)b,k});}
void*vh_suche(const char*);int vh_bind(const void*);void vh_modul(void*);W void vh_skript(void*,void*);W void vh_skript2(void*,void*);W void vh_abmelden(void*);W void vh_taste(void*);W void vh_tasteweg(void*);W int vh_textur(const char*);W int vh_ton(void);W int vh_tonort(void);void vh_warten(u32);int vh_lesen(const void*,void*,u64);
VERST void pfadlinux(const char*w,char*l){u16 b[1024];*l=0;if(a2w(w,b,1024))lpathW(b,l);}
// ---- Thread-Speicher
static void tlsruf(u32 grund);
// Endet ein Faden, gibt pthread seinen Speicher hier frei. Die Bibliothek bleibt geladen (RTLD_NODELETE), der Abbau ist also immer da.
static pthread_key_t tlsweg;static int tlswegda;static void tlsfrei(void*p){u64*a=p;meinTls=0;free((void*)a[0]);free(a);}
__attribute__((constructor)) static void tlsstart(void){tlswegda=!pthread_key_create(&tlsweg,tlsfrei);}
__attribute__((used,visibility("hidden"))) W u64*tls_holen(void){if(!meinTls){u8*d=calloc(1,tlslen+tlszero+64);u64*a=calloc(64,8);if(!d||!a)abort();memcpy(d,tlsraw,tlslen);a[0]=(u64)d;meinTls=a;if(tlswegda)pthread_setspecific(tlsweg,a);if(fertig)tlsruf(2);}return meinTls;}
#define TLSSTUB(name,vor) __asm__(".text\n.hidden " #name "\n.globl " #name "\n" #name ":\npushfq\npush %rax\npush %rcx\npush %rdx\npush %r8\npush %r9\npush %r10\npush %r11\npush %rbp\nmov %rsp,%rbp\nsub $144,%rsp\nand $-16,%rsp\n" \
 "movups %xmm0,32(%rsp)\nmovups %xmm1,48(%rsp)\nmovups %xmm2,64(%rsp)\nmovups %xmm3,80(%rsp)\nmovups %xmm4,96(%rsp)\nmovups %xmm5,112(%rsp)\ncall tls_holen\n" \
 "movups 32(%rsp),%xmm0\nmovups 48(%rsp),%xmm1\nmovups 64(%rsp),%xmm2\nmovups 80(%rsp),%xmm3\nmovups 96(%rsp),%xmm4\nmovups 112(%rsp),%xmm5\n" \
 "mov %rbp,%rsp\n" vor "pop %rbp\npop %r11\npop %r10\npop %r9\npop %r8\npop %rdx\npop %rcx\npop %rax\npopfq\nret\n");extern char name[];
TLSSTUB(tls_rax,"mov %rax,56(%rsp)\n") TLSSTUB(tls_rcx,"mov %rax,48(%rsp)\n") TLSSTUB(tls_rdx,"mov %rax,40(%rsp)\n") TLSSTUB(tls_r8,"mov %rax,32(%rsp)\n") TLSSTUB(tls_r9,"mov %rax,24(%rsp)\n") TLSSTUB(tls_r10,"mov %rax,16(%rsp)\n") TLSSTUB(tls_r11,"mov %rax,8(%rsp)\n")
TLSSTUB(tls_rbx,"mov %rax,%rbx\n") TLSSTUB(tls_rsi,"mov %rax,%rsi\n") TLSSTUB(tls_rdi,"mov %rax,%rdi\n") TLSSTUB(tls_r12,"mov %rax,%r12\n") TLSSTUB(tls_r13,"mov %rax,%r13\n") TLSSTUB(tls_r14,"mov %rax,%r14\n") TLSSTUB(tls_r15,"mov %rax,%r15\n")
// ---- Windows-Funktionen, die PengVIn selbst hat
static W void*(*pvLoad)(const u16*,void*,u32);static W void*(*pvProc)(void*,const char*);static void*pvKern,*pvNt;
static void* spielimport(const char*n){u8*b=(u8*)GAME,*pe=b+rd32(b+60);u8*d=b+rd32(pe+24+112+8);for(;rd32(d+12);d+=20){u32 i=rd32(d)?rd32(d):rd32(d+16);u64*in=(u64*)(b+i),*out=(u64*)(b+rd32(d+16));for(;*in;in++,out++)if(!(*in>>63)&&!strcmp((char*)b+*in+2,n))return (void*)*out;}return 0;}
static const char*vonPv[]={"RtlUnwindEx","RtlUnwind","RtlVirtualUnwind","RtlLookupFunctionEntry","RtlCaptureContext","RtlRestoreContext","RtlPcToFileHeader","RaiseException","CreateThread","CreateEventW","SetEvent","WaitForSingleObject","GetCurrentThreadId","GetCurrentProcess","GetCurrentProcessId",0};
static W int(*pvClose)(void*);static W int closeM(void*h){u64 v=(u64)h;if(v>=FH&&v<FH+0x10000)return Close_(h);return pvClose?pvClose(h):1;}
// superman_fov baut Strahl, Glut und Zielmarken als Leuchtobjekte in die Welt. Unter PengVIn erscheinen sie schwarz. Bekommt es keine Objekte, zeichnet
// das Skript der Mod dasselbe selbst aufs Bild: das ist der Weg, den die Mod fuer fehlende Modelle vorsieht. gross[2] = 1 laesst die Objekte zu.
static W int(*spawnO)(u64,const float*,u64*);static W int spawnM(u64 h,const float*wo,u64*aus){static int z;int ja=gross&&gross[2]>0;if(z!=1+ja){z=1+ja;say(ja?"Leuchtobjekte an":"Leuchtobjekte aus, das Skript zeichnet den Strahl");}return ja?spawnO(h,wo,aus):0;}
static W void* procM(void*m,const char*n){void*p=(u64)n<65536?0:vh_suche(n);if(p&&!strcmp(n,"spawnObject")&&!strcmp(name,"superman_fov")){spawnO=p;return spawnM;}if(p&&!strcmp(n,"memRead")){extern W int memM(void*,void*,u64);p=memM;}if(!p&&(u64)n>65535)p=lookup(n);if(!p)say("GetProcAddress %.60s: nein",(u64)n>65535?n:"#");return p;}
static W int vprotM(void*a,u64 n,u32 p,u32*o){u64 x=(u64)a;if(o)*o=0x40;static W int(*vp)(void*,u64,u32,u32*);if(x>=(u64)base&&x<(u64)base+imgsize)return 1;if(!vp)vp=pvProc(pvKern,"VirtualProtect");int r=vp?vp(a,n,p,o):0;if(!r)say("Speicherschutz bei +%lx abgelehnt",x-GAME);return r;}
static int imcode(u64 a,u64 n){return a>=GAME+0x1000&&a+n<=GAME+0x5f41000;}
// ---- Kameraplatz: PengVIn (Einstellung Sichtfeld) sitzt schon drin. SuperGTA davor, PengVIn dahinter.
#define PLATZ (GAME+0x65b61b0)
#define KAMERA (GAME+0xfbcc20)
static u64 pvkam;
static void platzsetzen(u64 v){u32 alt=0;if(vprotM((void*)PLATZ,8,4,&alt)){__atomic_store_n((u64*)PLATZ,v,5);vprotM((void*)PLATZ,8,alt,&alt);}}
// Wo das Plugin die urspruengliche Kamerafunktion ablegt, wechselt je Fassung. Es schreibt sie beim Start in .data, vor dem Blick auf den Platz.
static u64*kameraort(void){u8*pe=base+rd32(base+60),*s=pe+24+*(u16*)(pe+20);u64*o=0;int z=0;for(int i=0;i<*(u16*)(pe+6);i++,s+=40)if(!memcmp(s,".data\0\0",8)){u64*p=(u64*)(base+rd32(s+12));for(u32 k=0;k<rd32(s+8)/8;k++)if(p[k]==KAMERA){o=p+k;z++;}}if(z==1)return o;say("Kameraplatz: Zeiger im Plugin %d-mal gefunden, Sichtfeld und Kleidung bleiben aus",z);return 0;}
static void kamera(void){u64 v=__atomic_load_n((u64*)PLATZ,5);if(v==KAMERA||pvkam||strcmp(name,"superman_fov"))return;static int kaputt;u64*orig=kaputt?0:kameraort();if(!orig){kaputt=1;return;}pvkam=v;platzsetzen(KAMERA);*orig=v;say("Kameraplatz mit PengVIn geteilt");}
static int lesen(void*a,void*b,u64 n){u64 x=(u64)a;if(x==PLATZ&&n==8)kamera();if(imcode(x,n)&&n<=256&&H->detours_more.original_bytes(H->detours_more.ctx,x,b,n))return 1;return vh_lesen(a,b,n);}
VERST W int memM(void*a,void*b,u64 n){return lesen(a,b,n);}
static W int rpmM(void*h,void*a,void*b,u64 n,u64*g){int r=lesen(a,b,n);if(g)*g=r?n:0;return r;}
static W int wpmM(void*h,void*a,void*b,u64 n,u64*g){u64 x=(u64)a;int r=1;if(imcode(x,n)){pengvin_code_patch_t p={sizeof p,(u32)n,x,0,b,0};r=!H->code.patch_paused(H->code.ctx,&p,1,200);say("schreibt %lu Byte Spielcode bei +%lx: %d",n,x-GAME,r);}else memcpy(a,b,n);if(g)*g=r?n:0;return r;}
// ---- Rest
// PengVIn kennt Shift, Strg und Alt nur als linke und rechte Taste
static W int keyM(int vk){vk&=255;if(vk>=0x10&&vk<=0x12&&(H->input.is_key_down(0xa0+2*(vk-0x10))||H->input.is_key_down(0xa1+2*(vk-0x10))))return 0x8000;return H->input.is_key_down(vk)?0x8000:0;}
static W void* fgM(void){return H->input.window_focused()?(void*)0x5555:0;}
static u32 pid(void){static W u32(*id)(void);if(!id)id=pvProc(pvKern,"GetCurrentProcessId");return id?id():getpid();}
static W u32 wtpM(void*w,u32*p){if(p)*p=pid();return 1;}
static W int rectM(void*w,int*r){r[0]=r[1]=0;r[2]=gross&&gross[0]>1?(int)gross[0]:1920;r[3]=gross&&gross[1]>1?(int)gross[1]:1080;return 1;}
static W int enumwM(W int(*f)(void*,u64),u64 p){f((void*)0x5555,p);return 1;}
#include "../../gemeinsam/seh.h"
static void* pvhol(const char*n){void*p=spielimport(n);if(!p)p=pvProc(pvKern,n);return p?p:pvProc(pvNt,n);}
VERST int vh_seh(int n){if(n&&base)seh_start(pvhol);return seh_rein(n);}
// Windows-Fehlerbehandlung fuer Plugins, die sie aus der C-Laufzeit holen
typedef struct{u64 ip,ib;u8*fe;u64 fr,ziel;void*cx,*lh;u8*hd;void*hist;u32 si;}dspc;static W void(*pvUnwindEx)(void*,void*,void*,void*,void*,void*);
static W int cspec(u32*rec,u64 fr,void*cx,dspc*d){u32*t=(u32*)d->hd,n=t[0],pc=d->ip-d->ib;int ab=!!(rec[1]&0x66);u32 zi=d->ziel-d->ib;for(u32 i=d->si;i<n;i++){u32*e=t+1+4*i;if(pc<e[0]||pc>=e[1])continue;
 if(ab){if((rec[1]&0x20)&&zi>=e[0]&&zi<e[1]&&e[3])return 1;if(e[3]){if((rec[1]&0x20)&&e[3]==zi)return 1;continue;}d->si=i+1;((W void(*)(int,u64))(d->ib+e[2]))(1,fr);}
 else{if(!e[3])continue;int r=1;if(e[2]!=1){void*ep[2]={rec,cx};r=((W int(*)(void*,u64))(d->ib+e[2]))(ep,fr);}if(r<0)return 0;if(r>0){((W void(*)(void*,void*,void*,void*,void*,void*))seh_unwindex)((void*)fr,(void*)(d->ib+e[3]),rec,(void*)(u64)rec[0],d->cx,d->hist);}}}return 1;}
static W int zeiten(void*p,u64*a,u64*b,u64*c,u64*d){struct timespec t;clock_gettime(CLOCK_PROCESS_CPUTIME_ID,&t);FileTime_(a);*b=0;*c=0;*d=t.tv_sec*10000000ull+t.tv_nsec/100;return 1;}
static W void endeM(void){static int z;if(!z++)say("Plugin hat sich beendet, es ruht jetzt (+%lx)",(u64)__builtin_return_address(0)-(u64)base);for(;;)if(skript)vh_warten(60000);else pause();}
static W void* cfile(const u16*n,u32 acc,u32 sh,void*s,u32 disp,u32 fl,void*t){char p[1024];lpathW(n,p);int w=!!(acc&0x50000006);int o=w?(acc&0x80000001?O_RDWR:O_WRONLY):O_RDONLY;if(!(acc&0x40000002)&&(acc&4))o|=O_APPEND;if(disp==1)o|=O_CREAT|O_EXCL;if(disp==2)o|=O_CREAT|O_TRUNC;if(disp==4)o|=O_CREAT;if(disp==5)o|=O_TRUNC;int f=open(p,o|O_CLOEXEC,0644);if(f<0){int e=errno;say("Datei %s: %s",p,strerror(e));errno=e;lasterr=errno==EEXIST?80:errno==EACCES?5:2;return (void*)-1;}return (void*)(FH+(u64)f);}
// "Automatisch" im Menue der Mod fragt Windows nach der Sprache. Hier gilt die des Spiels, supergta.c legt sie in gross[3]; sonst Englisch
static W u32 langM(void){u32 l=gross?(u32)gross[3]:0;return l?l:0x409;}
static W int eofM(void*h){int f=(int)((u64)h-FH);return !ftruncate(f,lseek(f,0,1));}
static W int mkdM(const u16*n,void*s){char p[1024];lpathW(n,p);if(!mkdir(p,0755))return 1;lasterr=errno==EEXIST?183:3;return 0;}
static W void* ffxM(const u16*n,int l,u32*o,int a,void*b,u32 f){return FFirstW_(n,o);}
static W int cmpo(const u16*a,int n,const u16*b,int m,int ig){if(n<0)n=wcslen_(a);if(m<0)m=wcslen_(b);for(int i=0;i<n&&i<m;i++){int d=(ig?wl(a[i]):a[i])-(ig?wl(b[i]):b[i]);if(d)return d<0?1:3;}return n<m?1:n>m?3:2;}
static W int cmps(u32 l,u32 f,const u16*a,int n,const u16*b,int m){return cmpo(a,n,b,m,f&1);}
static W int mb2w(u32 cp,u32 f,const u8*s,int n,u16*d,int m){if(cp&&cp!=65001&&cp!=1252)return MB2W_(cp,f,s,n,d,m);if(n<0)n=strlen((char*)s)+1;int k=0;for(int i=0;i<n;){u32 c=s[i++];int z=c>=0xf0?3:c>=0xe0?2:c>=0xc0?1:0;if(z){c&=0x3f>>z;while(z--&&i<n)c=c<<6|(s[i++]&63);}int l=c>0xffff?2:1;if(m){if(k+l>m){lasterr=122;return 0;}if(l==2){c-=0x10000;d[k]=0xd800|c>>10;d[k+1]=0xdc00|(c&1023);}else d[k]=c;}k+=l;}return k;}
static W int w2mb(u32 cp,u32 f,const u16*s,int n,u8*d,int m,void*x,void*y){if(cp&&cp!=65001&&cp!=1252)return W2MB_(cp,f,s,n,d,m,x,y);if(n<0)n=wcslen_(s)+1;int k=0;for(int i=0;i<n;){u32 c=s[i++];if(c>>10==0x36&&i<n)c=0x10000+((c&1023)<<10|(s[i++]&1023));u8 t[4];int l;if(c<128){t[0]=c;l=1;}else if(c<2048){t[0]=0xc0|c>>6;t[1]=0x80|(c&63);l=2;}else if(c<65536){t[0]=0xe0|c>>12;t[1]=0x80|(c>>6&63);t[2]=0x80|(c&63);l=3;}else{t[0]=0xf0|c>>18;t[1]=0x80|(c>>12&63);t[2]=0x80|(c>>6&63);t[3]=0x80|(c&63);l=4;}if(m){if(k+l>m){lasterr=122;return 0;}memcpy(d+k,t,l);}k+=l;}return k;}
static W int fwr(const void*p,u64 a,u64 n,void*f){say("%.*s",(int)(a*n),(char*)p);return n;} static W int fpc(int c,void*f){return c;} static W int vfpr(u64 o,void*fl,const char*f,void*l,u64*a){char b[1500];int k=wfmt(b,1500,f,a);say("%s",b);return k;}
static struct{const char*n;void*f;}eigen[]={{"CloseHandle",closeM},{"GetProcAddress",procM},{"VirtualProtect",vprotM},{"ReadProcessMemory",rpmM},{"WriteProcessMemory",wpmM},{"GetAsyncKeyState",keyM},{"GetForegroundWindow",fgM},{"GetWindowThreadProcessId",wtpM},{"GetClientRect",rectM},{"EnumWindows",enumwM},{"IsWindowVisible",one},{"GetWindow",zero},
 {"ExitProcess",endeM},{"TerminateProcess",endeM},{"abort",endeM},{"_exit",endeM},{"CreateFileW",cfile},{"SetEndOfFile",eofM},{"FlushFileBuffers",one},{"CreateDirectoryW",mkdM},{"FindFirstFileExW",ffxM},{"CompareStringOrdinal",cmpo},{"CompareStringW",cmps},{"MultiByteToWideChar",mb2w},{"WideCharToMultiByte",w2mb},{"InitializeCriticalSectionAndSpinCount",InitCS_},{"TlsAlloc",FlsAlloc_},{"TlsSetValue",FlsSetValue_},{"TlsFree",FlsFree_},{"GetUserDefaultLCID",langM},{"GetUserDefaultUILanguage",langM},{"IsValidLocale",one},{"CreateProcessW",nein},{"__C_specific_handler",cspec},{"GetProcessTimes",zeiten},
 {"fwrite",fwr},{"fputc",fpc},{"__stdio_common_vfprintf",vfpr},{"memRead",memM},{"scriptRegister",vh_skript},{"scriptRegisterAdditionalThread",vh_skript2},{"scriptUnregister",vh_abmelden},{"keyboardHandlerRegister",vh_taste},{"keyboardHandlerUnregister",vh_tasteweg},{"createTexture",vh_textur},{"audioPlay",vh_ton},{"audioPlayAt",vh_tonort}};
static void* import(const char*n){for(u32 i=0;i<sizeof eigen/sizeof*eigen;i++)if(!strcmp(eigen[i].n,n))return eigen[i].f;void*p=vh_suche(n);if(p)return p;for(int i=0;vonPv[i];i++)if(!strcmp(vonPv[i],n)){p=spielimport(n);if(!p)p=pvProc(pvKern,n);if(!p)p=pvProc(pvNt,n);if(!p)say("PengVIn hat %s nicht",n);if(p&&!strcmp(n,"RtlUnwindEx")){seh_pvunwind=p;return seh_unwindex;}if(p)return p;}return lookup(n);}
static void tlsruf(u32 grund){u8*dd=raw+rd32(raw+60)+24+112;if(!rd32(dd+72))return;u64*tl=(u64*)(base+rd32(dd+72));u64*cb=(u64*)tl[3];if(cb)for(;*cb;cb++)((W void(*)(void*,u32,void*))*cb)(base,grund,0);}
static int laden(void){FAKE=1;
 pvLoad=spielimport("LoadLibraryExW");pvProc=spielimport("GetProcAddress");if(!pvLoad||!pvProc){say("Spiel ohne LoadLibraryExW/GetProcAddress");return 0;}
 static const u16 k32[]={'k','e','r','n','e','l','3','2','.','d','l','l',0};static const u16 ntd[]={'n','t','d','l','l','.','d','l','l',0};pvKern=pvLoad(k32,0,0);pvNt=pvLoad(ntd,0,0);pvClose=pvProc(pvKern,"CloseHandle");pvUnwindEx=spielimport("RtlUnwindEx");if(!pvUnwindEx)pvUnwindEx=pvProc(pvKern,"RtlUnwindEx");
 char p[700];snprintf(p,700,"%s/packages/superman/plugins/%s.asi",mdir,name);snprintf(plug,512,"Z:%s",p);snprintf(EXE_,600,"Z:%s/gta6.exe",mdir);for(char*q=plug;*q;q++)if(*q=='/')*q='\\';for(char*q=EXE_;*q;q++)if(*q=='/')*q='\\';
 int f=open(p,O_RDONLY|O_CLOEXEC);struct stat st;if(f<0||fstat(f,&st)||st.st_size<4096){say("Plugin fehlt");return 0;}raw=mmap(0,st.st_size,PROT_READ,MAP_PRIVATE,f,0);close(f);if(raw==MAP_FAILED)return 0;
 u8*pe=raw+rd32(raw+60);int ns=*(u16*)(pe+6);u8*op=pe+24;imgsize=(rd32(op+56)+4095)&~4095u;base=(u8*)H->code.near_alloc(H->code.ctx,imgsize+4096,0x40);if(!base){say("kein naher Speicher");return 0;}
 memcpy(base,raw,rd32(op+60));u8*s=op+*(u16*)(pe+20),*ta=0;u32 tn=0;for(int i=0;i<ns;i++,s+=40){memcpy(base+rd32(s+12),raw+rd32(s+20),rd32(s+16)<rd32(s+8)?rd32(s+16):rd32(s+8));if(!memcmp(s,".text",6)){ta=base+rd32(s+12);tn=rd32(s+8);}}
 u8*dd=op+112;int64_t um=(int64_t)((u64)base-rq((u64)op+24));
 for(u8*r=base+rd32(dd+40),*e=r+rd32(dd+44);r<e&&rd32(r+4);r+=rd32(r+4))for(u32 i=8;i<rd32(r+4);i+=2){u16 w=*(u16*)(r+i);if(w>>12==10)*(u64*)(base+rd32(r)+(w&4095))+=um;else if(w>>12){say("unbekannte Verschiebung %d",w>>12);return 0;}}
 rsrva=rd32(dd+16);pdrva=rd32(dd+24);pdn=rd32(dd+28)/12;rs=base+rsrva;stub=mmap(0,65536,7,MAP_PRIVATE|MAP_ANONYMOUS,-1,0);
 for(u8*d=base+rd32(dd+8);rd32(d+12);d+=20){u64*in=(u64*)(base+(rd32(d)?rd32(d):rd32(d+16))),*out=(u64*)(base+rd32(d+16));for(;*in;in++,out++){const char*n=(char*)base+(*in&0x7fffffff)+2;void*q=import(n);*out=(u64)(q?q:mkstub(n));}}
 u64*tl=(u64*)(base+rd32(dd+72));tlsraw=(u8*)tl[0];tlslen=tl[1]-tl[0];tlsidx=(u32*)tl[2];tlszero=(u32)tl[4];*tlsidx=0;
 u8*spr=base+imgsize;void*z[16]={tls_rax,tls_rcx,tls_rdx,tls_rbx,0,0,tls_rsi,tls_rdi,tls_r8,tls_r9,tls_r10,tls_r11,tls_r12,tls_r13,tls_r14,tls_r15};for(int i=0;i<16;i++)if(z[i]){u8*t=spr+16*i;t[0]=0xff;t[1]=0x25;memset(t+2,0,4);memcpy(t+6,&z[i],8);}
 int nt=0;for(u8*c=ta,*e=ta+tn-9;c<e;c++)if(c[0]==0x65&&(c[1]==0x48||c[1]==0x4c)&&c[2]==0x8b&&(c[3]&0xc7)==4&&c[4]==0x25&&rd32(c+5)==0x58){int g=(c[3]>>3&7)|(c[1]&4?8:0);if(!z[g]){say("Thread-Zugriff ueber Register %d unbekannt",g);return 0;}int d=(int)(spr+16*g-(c+5));c[0]=0xe8;memcpy(c+1,&d,4);static const u8 nop[4]={0x0f,0x1f,0x40,0};memcpy(c+5,nop,4);nt++;}
 if(!H->code.add_function_table(H->code.ctx,base+pdrva,pdn,(u64)base)){say("Fehlerbehandlung nicht angenommen");return 0;}
 say("geladen bei %p, %d Thread-Zugriffe",base,nt);return 1;}
static void einschalten(void*m){static int z;if(z++){say("ein zweites Laden geht nicht, bitte das Spiel neu starten");return;}vh_modul(m);u64 gs=0;syscall(SYS_arch_prctl,ARCH_GET_GS,&gs);if(!gs){say("ohne Windows-Umgebung, bleibt aus");return;}if(!laden())return;tlsruf(1);int r=((W int(*)(void*,u32,void*))(base+rd32(raw+rd32(raw+60)+24+16)))(base,1,0);say("DllMain %d",r);fertig=r;skript=1;}
static void schluss(void*m){if(!fertig)return;fertig=0;((W int(*)(void*,u32,void*))(base+rd32(raw+rd32(raw+60)+24+16)))(base,0,0);if(pvkam&&(*(u64*)PLATZ==KAMERA||*(u64*)PLATZ-(u64)base<imgsize))platzsetzen(pvkam);}
typedef struct{int(*bind)(const void*);void(*an)(void*);void(*aus)(void*);}zugang;
__attribute__((visibility("default"))) int supergta_plug(const void*h,const char*n,const char*d,const _Atomic float*g,zugang*z){H=h;snprintf(name,64,"%s",n);snprintf(mdir,512,"%s",d);gross=g;z->bind=vh_bind;z->an=einschalten;z->aus=schluss;return 1;}
