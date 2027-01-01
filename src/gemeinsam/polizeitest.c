// Spielt die Fahndung nach: Obergrenze und Sterne wie im Spiel, dazu eine zweite Mod mit "Never Wanted"
#define _GNU_SOURCE
#include "../supergta-port/mod/pengvin_mod.h"
#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#include <fcntl.h>
#include <unistd.h>
#include <time.h>
#include <stdarg.h>
#include <sys/stat.h>
static const pengvin_host_api_t*H;static char mdir[512];static void say(const char*f,...){}
#define TSTIL 0
#include "tasten.h"
#include "polizei.h"
static int kappe=5,sterne,faden=1,schalter=1,raeumt,setzt,falsch;
static bool ost(void){return faden;}
static uint64_t res(pengvin_utf8_t n){static const char*k[]={"PLAYER::PLAYER_PED_ID","PLAYER::GET_MAX_WANTED_LEVEL","PLAYER::SET_MAX_WANTED_LEVEL","PLAYER::GET_PLAYER_WANTED_LEVEL","PLAYER::CLEAR_PLAYER_WANTED_LEVEL"};for(int i=0;i<5;i++)if(n.len==strlen(k[i])&&!memcmp(n.data,k[i],n.len))return i+1;return 0;}
static bool inv(uint64_t h,const uint64_t*a,uint32_t n,uint64_t*r,uint32_t c){if(!faden)falsch++;switch(h){case 1:r[0]=0x77;r[1]=0x88;return n==0;case 2:r[0]=kappe;return n==0;case 3:setzt++;kappe=a[0];if(n!=1)falsch++;return 1;case 4:if(n!=2||a[0]!=0x77||a[1]!=0x88)falsch++;r[0]=sterne;return 1;case 5:if(n!=2||a[0]!=0x77||a[1]!=0x88)falsch++;raeumt++;sterne=0;return 1;}falsch++;return 0;}
static pengvin_config_id_t rb(uintptr_t c,pengvin_utf8_t i,pengvin_utf8_t l,pengvin_utf8_t d,bool an,void*f,uintptr_t u){if(!an)falsch++;return 1;}static bool gb(uintptr_t c,pengvin_config_id_t i){return schalter;}
static void tat(int n){if(n>kappe)n=kappe;if(n>sterne)sterne=n;}
static int gut=1;static void soll(const char*w,int ok){printf("%s %s\n",ok?"ok  ":"FEHL",w);gut&=ok;}
int main(void){static pengvin_host_api_t h;h.data_dir=TU("/tmp");*(void**)&h.natives.resolve=res;*(void**)&h.natives.invoke=inv;*(void**)&h.natives.on_script_thread=ost;*(void**)&h.config.register_bool=rb;*(void**)&h.config.get_bool=gb;H=&h;polizei_melden("a","b","c","d");
 for(int i=0;i<9;i++){tat(3);polizei_takt(1);}soll("Standard an: Sterne bleiben, nichts angefasst",sterne==3&&kappe==5&&!setzt&&!raeumt);
 schalter=0;polizei_takt(0);soll("aus, aber Anzug aus: Sterne bleiben",sterne==3&&!setzt);
 for(int i=0;i<9;i++){polizei_takt(1);tat(4);}soll("aus im Anzug: keine Sterne, auch nach Taten",sterne==0&&kappe==0);
 kappe=6;tat(6);polizei_takt(1);soll("andere Mod hebt die Grenze: wieder 0",sterne==0&&kappe==0);
 faden=0;polizei_takt(0);soll("falscher Faden: nichts gerufen",!falsch&&kappe==0);faden=1;
 polizei_takt(0);tat(2);soll("Anzug aus: Grenze zurueck auf 6, Sterne gehen wieder",kappe==6&&sterne==2);
 polizei_takt(1);schalter=1;polizei_takt(1);tat(3);soll("Schalter wieder an: Sterne im Anzug",kappe==6&&sterne==3);
 schalter=0;kappe=0;sterne=0;polizei_takt(1);polizei_takt(1);polizei_takt(0);soll("Never Wanted einer anderen Mod bleibt stehen",kappe==0);
 kappe=4;polizei_takt(1);polizei_takt(0);soll("eigene Grenze 4 kommt zurueck",kappe==4);soll("Spielbefehle richtig gerufen",!falsch);puts(gut?"ALLES BESTANDEN":"FEHLER");return !gut;}
