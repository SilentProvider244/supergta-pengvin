// Prueft den Lader ausserhalb des Spiels: Dateisuche, lange und nicht englische Pfade, Sperren, Faden-Speicher, Plaetze, Kamerazeiger
#include PLUG
#include <malloc.h>
#include <locale.h>
#include <wchar.h>
#include <uchar.h>
#define ORT 0x4e8e0 // irgendeine freie Stelle in .data genuegt
static int gut=1;static void soll(const char*w,int ok){printf("%s %s\n",ok?"ok  ":"FEHL",w);gut&=ok;}
static void tlog(uintptr_t c,pengvin_log_level_t l,pengvin_utf8_t m){}
static int fdn(void){int n=0;DIR*d=opendir("/proc/self/fd");while(readdir(d))n++;closedir(d);return n;}
static int geholt;static W int spawnecht(u64 h,const float*w,u64*a){geholt++;a[0]=h;return 1;}void*vh_suche(const char*n){return !strcmp(n,"spawnObject")?(void*)spawnecht:0;} int vh_bind(const void*h){return 0;} void vh_modul(void*m){} W void vh_skript(void*a,void*b){} W void vh_skript2(void*a,void*b){} W void vh_abmelden(void*a){} W void vh_taste(void*a){} W void vh_tasteweg(void*a){} W int vh_textur(const char*a){return 0;} W int vh_ton(void){return 0;} W int vh_tonort(void){return 0;} void vh_warten(u32 m){} int vh_lesen(const void*a,void*b,u64 n){return 0;}
// wie Windows-Text: UTF-8 zu UTF-16, unabhaengig vom Lader
static void breit(const char*q,u16*d){mbstate_t s={0};char32_t c;size_t r;while(*q&&(r=mbrtoc32(&c,q,9,&s))&&r<9){q+=r;if(c>0xffff){c-=0x10000;*d++=0xd800|c>>10;*d++=0xdc00|(c&1023);}else*d++=c;}*d=0;}
static void* kurz(void*p){u64*t=tls_holen();((u8*)t[0])[3]=7;return 0;}
static u32 nr[400];static void* platz(void*p){nr[(long)p]=FlsAlloc_(0);return 0;}
int main(void){setlocale(LC_ALL,"C.UTF-8");static pengvin_host_api_t h;h.log=tlog;H=&h;char d[]="/tmp/ladertest.XXXXXX",p[2600],q[3000];mkdtemp(d);static u16 w[3000];static u32 o[200];
 snprintf(p,2600,"%s/gibtsnicht*.asi",d);breit(p,w);int v=fdn();for(int i=0;i<500;i++)if(FFirstW_(w,o)!=(void*)-1)gut=0;soll("erfolglose Suche laesst keine Ordner offen",fdn()==v);
 snprintf(p,2600,"%s/J\xc3\xb6rg \xe2\x82\xac \xf0\x9f\x8e\xae",d);mkdir(p,0755);snprintf(q,3000,"%s/Daten.INI",p);close(open(q,O_CREAT|O_WRONLY,0644));
 char kl[3000],z[1024];snprintf(kl,3000,"%s/daten.ini",p);breit(kl,w);lpathW(w,z);soll("Pfad mit oe, Euro und Spielsymbol, andere Schreibweise",!strcmp(z,q));pfadlinux(q,z);soll("derselbe Pfad aus UTF-8",!strcmp(z,q));
 snprintf(kl,3000,"%s/*",d);breit(kl,w);void*f=FFirstW_(w,o);int da=0;while(f!=(void*)-1){u16 e[300];breit(strrchr(p,'/')+1,e);if(!memcmp(o+11,e,2*wcslen_(e)+2))da=1;if(!FNextW_(f,o))break;}if(f!=(void*)-1)FClose_(f);soll("Suche liefert den Namen richtig zurueck",da);
 int i=snprintf(kl,3000,"%s",d);while(i<2400)i+=snprintf(kl+i,3000-i,"/langerordner");struct{char a[1024],wache[4096];}g;memset(&g,0x5a,sizeof g);breit(kl,w);lpathW(w,g.a);int hl=1;for(int k=0;k<4096;k++)hl&=g.wache[k]==0x5a;soll("zu langer Pfad: kein Ueberlauf, leerer Pfad",hl&&!*g.a);
 i=snprintf(kl,3000,"%s",d);while(i<996)kl[i]=i%40?'a':'/',i++;kl[i]=0;breit(kl,w);memset(&g,0x5a,sizeof g);lpathW(w,g.a);hl=1;for(int k=0;k<4096;k++)hl&=g.wache[k]==0x5a;soll("Pfad knapp unter der Grenze bleibt ganz",hl&&!strcmp(g.a,kl));
 {void*c=0;InitCS_(&c,0,0);EnterCS_(&c);EnterCS_(&c);LeaveCS_(&c);LeaveCS_(&c);DelCS_(&c);soll("Sperre geloescht und Zeiger geleert",!c);DelCS_(&c);EnterCS_(&c);LeaveCS_(&c);size_t a=mallinfo2().uordblks;for(int k=0;k<20000;k++){InitCS_(&c,0,0);DelCS_(&c);}soll("20000 Sperren lassen keinen Speicher liegen",mallinfo2().uordblks<a+4096);}
 {static u8 mu[256]={1,2,3,4};tlsraw=mu;tlslen=256;tlszero=65536;pthread_t t;for(int k=0;k<20;k++){pthread_create(&t,0,kurz,0);pthread_join(t,0);}size_t a=0,b=0;struct mallinfo2 m=mallinfo2();a=m.uordblks+m.hblkhd;for(int k=0;k<300;k++){pthread_create(&t,0,kurz,0);pthread_join(t,0);}m=mallinfo2();b=m.uordblks+m.hblkhd;soll("300 beendete Faeden geben ihren Speicher frei",b<a+300000);}
 {pthread_t t[400];for(long k=0;k<400;k++)pthread_create(t+k,0,platz,(void*)k);for(int k=0;k<400;k++)pthread_join(t[k],0);int ja=0,dop=0;static int n[128];for(int k=0;k<400;k++)if(nr[k]!=~0u){ja++;if(nr[k]>127||n[nr[k]]++)dop=1;}soll("400 Anfragen: 128 Plaetze, jeder einmal, der Rest abgelehnt",ja==128&&!dop);soll("Platz 128 wird nicht beschrieben",!FlsSetValue_(128,(void*)1)&&!FlsGetValue_(~0u)&&FlsSetValue_(127,(void*)5)&&FlsGetValue_(127)==(void*)5);}
#ifndef ALT
 {static _Atomic float g[4];u64 a[2]={0};float w[4]={0};gross=g;strcpy(name,"superman_view");soll("andere Plugins bekommen spawnObject unveraendert",procM(0,"spawnObject")==(void*)spawnecht);strcpy(name,"superman_fov");W int(*f)(u64,const float*,u64*)=procM(0,"spawnObject");soll("superman_fov: kein Leuchtobjekt, das Skript zeichnet",f!=spawnecht&&!f(7,w,a)&&!geholt&&!a[0]);g[2]=1;soll("Schalter an: Objekt wie im Original",f(7,w,a)==1&&geholt==1&&a[0]==7);g[2]=0;soll("Schalter wieder aus",!f(7,w,a)&&geholt==1);}
 {const char*a=getenv("ASI");int fd=open(a?a:"dist-141/supergta/packages/superman/plugins/superman_fov.asi",O_RDONLY);struct stat s;soll("superman_fov.asi zum Pruefen da (ASI= oder dist-141)",fd>=0);if(fd>=0&&!fstat(fd,&s)){u8*r=mmap(0,s.st_size,PROT_READ,MAP_PRIVATE,fd,0),*pe=r+rd32(r+60),*sh=pe+24+*(u16*)(pe+20);base=calloc(1,rd32(pe+80)+4096);memcpy(base,r,rd32(pe+84));for(int k=0;k<*(u16*)(pe+6);k++,sh+=40)memcpy(base+rd32(sh+12),r+rd32(sh+20),rd32(sh+16));
   soll("Kamerazeiger noch nicht geschrieben: nichts gefunden",!kameraort());*(u64*)(base+ORT)=KAMERA;soll("Kamerazeiger gefunden",kameraort()==(u64*)(base+ORT));*(u64*)(base+(ORT+32))=KAMERA;soll("zweimal derselbe Wert: lieber nichts anfassen",!kameraort());}}
#endif
 snprintf(q,3000,"rm -r '%s'",d);system(q);puts(gut?"alles bestanden":"NICHT BESTANDEN");return !gut;}
