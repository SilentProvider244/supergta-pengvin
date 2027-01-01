// SuperGTA unter PengVIn: meldet Dateien und die vier Plugins bei VISE an.
#define _GNU_SOURCE
#include "pengvin_mod.h"
#include <dlfcn.h>
#include <fcntl.h>
#include <stdarg.h>
#include <stdio.h>
#include <string.h>
#include <unistd.h>
#include <asm/prctl.h>
#include <sys/syscall.h>
#include <stdlib.h>
#include <time.h>
#include <sys/stat.h>
static const pengvin_host_api_t*H;static char mdir[512],paket[600],marke[600];static _Atomic float gross[2];static _Atomic int stand;static int bereit,nach;
typedef struct{int(*bind)(const void*);void(*an)(void*);void(*aus)(void*);}zugang;static zugang z[4];
static const char*pl[4]={"superman_fov","superman_gore","superman_guard","superman_view"};
static void say(const char*f,...){char b[700];va_list a;va_start(a,f);int k=vsnprintf(b,sizeof b,f,a);va_end(a);if(k>699)k=699;H->log(H->ctx,2,(pengvin_utf8_t){(void*)b,k});}
static void hinweis(const char*t){say("%s",t);H->toast(H->ctx,(pengvin_utf8_t){(void*)t,strlen(t)},12000);}
static void emit(const char*t,const char*p){H->events.emit(H->events.ctx,(pengvin_utf8_t){(void*)t,strlen(t)},(pengvin_utf8_t){(void*)p,strlen(p)},1);}
static void setze(int an){if(an){int f=open(marke,O_WRONLY|O_CREAT|O_CLOEXEC,0644);if(f>=0)close(f);}else unlink(marke);}
static void kersatz_melden(void);
static void dateien(uintptr_t u,pengvin_utf8_t n,pengvin_utf8_t p){kersatz_melden();char b[700];snprintf(b,700,"{\"dir\":\"%s/mods\"}",mdir);emit("vise:register_vfs",b);}
static int paketneu;static int tdeutsch(void);
static void starten(void){stand=-1;if(!access(marke,F_OK)){setze(0);hinweis(tdeutsch()?"SuperGTA bleibt dieses Mal aus: Das Spiel wurde zuletzt unerwartet beendet. Nach dem naechsten Neustart geht es wieder.":"SuperGTA stays off this time: the game closed unexpectedly before. It works again after the next restart.");return;}
 if(paketneu){hinweis(paketneu>0?tdeutsch()?"SuperGTA ist eingerichtet. Bitte das Spiel einmal neu starten, bis dahin bleibt es aus.":"SuperGTA is set up. Please restart the game once. Until then it stays off.":"SuperGTA could not copy its script package into VISE's packages folder.");return;}setze(1);int k=0;
 for(int i=0;i<4;i++){char p[700];snprintf(p,700,"%s/plug/%s.so",mdir,pl[i]);void*l=dlopen(p,RTLD_NOW|RTLD_LOCAL|RTLD_NODELETE);int(*f)(const void*,const char*,const char*,const _Atomic float*,zugang*)=l?dlsym(l,"supergta_plug"):0;if(!f){say("%s: %s",pl[i],dlerror());continue;}f(H,pl[i],mdir,gross,&z[i]);
  char b[900];snprintf(b,900,"{\"name\":\"%s\",\"dir\":\"%s/packages/superman/plugins\",\"vicehook_bind\":\"0x%lx\",\"vicehook_attach\":\"0x%lx\",\"vicehook_detach\":\"0x%lx\",\"vicehook_on_load\":\"0x0\"}",pl[i],mdir,(long)z[i].bind,(long)z[i].an,(long)z[i].aus);emit("vise:register_plugin",b);k++;}
 say("%d von 4 Plugins angemeldet",k);stand=k==4;}
#define TSTIL 1
#include "../../gemeinsam/tasten.h"
#include "anleitung.h"
#include "knoepfe.h"
#include "../../gemeinsam/polizei.h"
#include "../../gemeinsam/behalten.h"
#include "paket.h"
static void takt(uintptr_t u,uint32_t f,double dt,bool da){static double tb;if(jetztS()>tb){tb=jetztS()+1;behalten_merken();}if(da)polizei_takt(stand>0&&kraefte()==1);anleitung_takt(da);if(stand>0){if(da)knoepfe_takt();if(++nach==1800)setze(0);return;}if(stand<0||!da||++bereit<120)return;unsigned long gs=0;syscall(SYS_arch_prctl,ARCH_GET_GS,&gs);if(!gs){static int m;if(!m++)say("Takt ohne Windows-Umgebung");return;}starten();}
static void bild(uintptr_t u,const pengvin_overlay_t*o){if(o){gross[0]=o->width;gross[1]=o->height;anleitung_zeichnen(o);}}
static void zu(uintptr_t u){if(stand>0)setze(0);ruhen();}
__attribute__((visibility("default"))) bool pengvin_mod_entry(const pengvin_host_api_t*h,pengvin_mod_callbacks_t*c){if(!h||h->abi_version!=PENGVIN_MOD_ABI_VERSION||h->size<offsetof(pengvin_host_api_t,line)||h->title_base!=0x140000000ull)return false;static pengvin_host_api_t kop;memcpy(&kop,h,h->size<sizeof kop?h->size:sizeof kop);H=&kop;
 snprintf(mdir,512,"%.*s",(int)h->mod_dir.len,(char*)h->mod_dir.data);snprintf(marke,600,"%.*s/startet",(int)h->data_dir.len,(char*)h->data_dir.data);snprintf(paket,600,"%.*s/../vise/packages/superman/vise.mod.json",(int)h->data_dir.len,(char*)h->data_dir.data);
 Dl_info di;if(dladdr((void*)takt,&di))dlopen(di.dli_fname,RTLD_NOW|RTLD_NODELETE);c->size=sizeof*c;c->tick=takt;c->overlay=bild;c->shutdown=zu;c->on_gamepad=knoepfe_pad;static const char r[]="vise:ready";H->events.subscribe(H->events.ctx,(pengvin_utf8_t){(void*)r,sizeof r-1},dateien,0);dateien(0,(pengvin_utf8_t){0},(pengvin_utf8_t){0});einrichten();polizei_melden("Police react to your powers","Polizei reagiert auf deine Kraefte","Crimes with your powers can bring you a wanted level. Off: no wanted level while the powers are on.","Taten mit deinen Kraeften bringen Fahndungssterne. Aus: keine Sterne, solange die Kraefte an sind.");anleitung_melden();return true;}
