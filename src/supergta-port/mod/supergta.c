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
static const pengvin_host_api_t*H;static char mdir[512],paket[600],marke[600];static _Atomic float gross[4]; // Breite, Hoehe, Leuchtobjekte an, Sprache als Windows-Nummer
static _Atomic int stand;static int bereit,nach;
typedef struct{int(*bind)(const void*);void(*an)(void*);void(*aus)(void*);}zugang;static zugang z[4];
static const char*pl[4]={"superman_fov","superman_gore","superman_guard","superman_view"};
static void say(const char*f,...){char b[700];va_list a;va_start(a,f);int k=vsnprintf(b,sizeof b,f,a);va_end(a);if(k>699)k=699;H->log(H->ctx,2,(pengvin_utf8_t){(void*)b,k});}
// PengVIn zeigt je Hinweis nur eine Zeile und schneidet sie ab, deshalb wird jede Zeile von t ein eigener. Hoechstens 44 Zeichen je Zeile, keine Umlaute
static void hinweis(const char*t){while(*t){int l=strcspn(t,"\n");say("%.*s",l,t);H->toast(H->ctx,(pengvin_utf8_t){(void*)t,l},12000);t+=l+(t[l]!=0);}}
static void emit(const char*t,const char*p){H->events.emit(H->events.ctx,(pengvin_utf8_t){(void*)t,strlen(t)},(pengvin_utf8_t){(void*)p,strlen(p)},1);}
static void setze(int an){if(an){int f=open(marke,O_WRONLY|O_CREAT|O_CLOEXEC,0644);if(f>=0)close(f);}else unlink(marke);}
static void kersatz_melden(void);
static void dateien(uintptr_t u,pengvin_utf8_t n,pengvin_utf8_t p){kersatz_melden();char b[700];snprintf(b,700,"{\"dir\":\"%s/mods\"}",mdir);emit("vise:register_vfs",b);}
static int paketneu;static int tdeutsch(void);static void sprache_merken(void);
static void starten(void){stand=-1;if(!access(marke,F_OK)){setze(0);hinweis(tdeutsch()?"SuperGTA bleibt dieses Mal aus.\nDas Spiel wurde unerwartet beendet.\nNach dem naechsten Neustart geht es wieder.":"SuperGTA stays off this time.\nThe game closed unexpectedly before.\nIt works again after the next restart.");return;}
 if(paketneu){hinweis(paketneu>0?tdeutsch()?"SuperGTA ist eingerichtet.\nBitte das Spiel einmal neu starten.":"SuperGTA is set up.\nPlease restart the game once.":"SuperGTA could not copy its script package.\nPlease check VISE's packages folder.");return;}sprache_merken();setze(1);int k=0;
 for(int i=0;i<4;i++){char p[700];snprintf(p,700,"%s/plug/%s.so",mdir,pl[i]);void*l=dlopen(p,RTLD_NOW|RTLD_LOCAL|RTLD_NODELETE);int(*f)(const void*,const char*,const char*,const _Atomic float*,zugang*)=l?dlsym(l,"supergta_plug"):0;if(!f){say("%s: %s",pl[i],dlerror());continue;}f(H,pl[i],mdir,gross,&z[i]);k++;}
 // Fehlt ein Plugin, wird keins angemeldet: halb laeuft die Mod nicht, und das Spiel ist dabei auch nicht abgestuerzt
 if(k<4){setze(0);hinweis(tdeutsch()?"SuperGTA ist nicht vollstaendig.\nBitte die Mod neu installieren.":"SuperGTA is incomplete.\nPlease install the mod again.");say("%d von 4 Plugins geladen, die Mod bleibt aus",k);return;}
 for(int i=0;i<4;i++){char b[900];snprintf(b,900,"{\"name\":\"%s\",\"dir\":\"%s/packages/superman/plugins\",\"vicehook_bind\":\"0x%lx\",\"vicehook_attach\":\"0x%lx\",\"vicehook_detach\":\"0x%lx\",\"vicehook_on_load\":\"0x0\"}",pl[i],mdir,(long)z[i].bind,(long)z[i].an,(long)z[i].aus);emit("vise:register_plugin",b);}
 say("%d von 4 Plugins angemeldet",k);stand=1;}
#define TSTIL 1
// Im Einstellungsmenue gewaehlt, aber die Mod kann es nicht (Strg/Alt/Umschalt dazu, drei Knoepfe, keine Taste): einmal sagen, die alte Taste gilt weiter
static void tnein(int i,int knopf,uint32_t w){static uint32_t war[16][2];if(i>15||war[i][knopf]==w+1)return;war[i][knopf]=w+1;say("Einstellungsmenue: Aktion %d, %s %x kann die Mod nicht, die alte Belegung gilt",i,knopf?"Knoepfe":"Taste",w);if(stand<=0)return;hinweis(tdeutsch()?knopf?"SuperGTA: Diese Knoepfe gehen hier nicht.\nBitte einen oder zwei Knoepfe waehlen.":"SuperGTA: Diese Taste geht hier nicht.\nBitte eine einzelne Taste waehlen.":knopf?"SuperGTA cannot use these buttons.\nPlease pick one or two buttons.":"SuperGTA cannot use this key.\nPlease pick a single key.");}
#define TNEIN tnein
#include "../../gemeinsam/tasten.h"
#include "anleitung.h"
#include "knoepfe.h"
#include "../../gemeinsam/polizei.h"
#include "../../gemeinsam/behalten.h"
#include "paket.h"
static pengvin_config_id_t scfg;static int sda;
static void strahl_melden(void){int de=tdeutsch();if(!H->config.register_bool)return;scfg=H->config.register_bool(H->config.ctx,TU("laser_objects"),TU(de?"Laser als Leuchtobjekt":"Laser as a glowing object"),TU(de?"Der Strahl steht als Objekt in der Welt statt gezeichnet zu werden. Kann schwarz aussehen.":"The beam is an object in the world instead of being drawn. It can look black."),false,0,0);sda=1;}
static void strahl_takt(void){gross[2]=sda&&H->config.get_bool(H->config.ctx,scfg)?1:0;}
static void takt(uintptr_t u,uint32_t f,double dt,bool da){static double tb;if(jetztS()>tb){tb=jetztS()+1;behalten_merken();}strahl_takt();if(da)polizei_takt(stand>0&&kraefte()==1);anleitung_takt(da);if(stand>0){if(da)knoepfe_takt();if(++nach==1800)setze(0);return;}if(stand<0||!da||++bereit<120)return;unsigned long gs=0;syscall(SYS_arch_prctl,ARCH_GET_GS,&gs);if(!gs){static int m;if(!m++)say("Takt ohne Windows-Umgebung");return;}starten();}
static void bild(uintptr_t u,const pengvin_overlay_t*o){if(o){gross[0]=o->width;gross[1]=o->height;anleitung_zeichnen(o);}}
static void zu(uintptr_t u){if(stand>0)setze(0);ruhen();}
__attribute__((visibility("default"))) bool pengvin_mod_entry(const pengvin_host_api_t*h,pengvin_mod_callbacks_t*c){if(!h||h->abi_version!=PENGVIN_MOD_ABI_VERSION||h->size<offsetof(pengvin_host_api_t,line)||h->title_base!=0x140000000ull)return false;static pengvin_host_api_t kop;memcpy(&kop,h,h->size<sizeof kop?h->size:sizeof kop);H=&kop;
 snprintf(mdir,512,"%.*s",(int)h->mod_dir.len,(char*)h->mod_dir.data);snprintf(marke,600,"%.*s/startet",(int)h->data_dir.len,(char*)h->data_dir.data);snprintf(paket,600,"%.*s/../vise/packages/superman/vise.mod.json",(int)h->data_dir.len,(char*)h->data_dir.data);
 Dl_info di;if(dladdr((void*)takt,&di))dlopen(di.dli_fname,RTLD_NOW|RTLD_NODELETE);c->size=sizeof*c;c->tick=takt;c->overlay=bild;c->shutdown=zu;c->on_gamepad=knoepfe_pad;static const char r[]="vise:ready";H->events.subscribe(H->events.ctx,(pengvin_utf8_t){(void*)r,sizeof r-1},dateien,0);dateien(0,(pengvin_utf8_t){0},(pengvin_utf8_t){0});einrichten();polizei_melden("Police react to your powers","Polizei reagiert auf deine Kraefte","Crimes with your powers can bring you a wanted level. Off: no wanted level while the powers are on.","Taten mit deinen Kraeften bringen Fahndungssterne. Aus: keine Sterne, solange die Kraefte an sind.");anleitung_melden();strahl_melden();return true;}
