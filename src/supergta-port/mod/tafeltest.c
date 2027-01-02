// Prueft die Kraefte-Erkennung mit umgelegter Taste und laesst Takt, Bild und Eingabe gleichzeitig laufen (mit -fsanitize=thread bauen)
#define _GNU_SOURCE
#include <pthread.h>
#include <stdatomic.h>
#include "supergta.c"
static int gut=1;static void soll(const char*w,int ok){printf("%s %s\n",ok?"ok  ":"FEHL",w);gut&=ok;}
static char dd[64],datei[200];static void schreib(const char*t){static int n;int f=open(datei,O_CREAT|O_TRUNC|O_WRONLY,0644);write(f,t,strlen(t));struct timespec z[2]={{1000+ ++n,0},{1000+n,0}};futimens(f,z);close(f);}
static void tlog(uintptr_t c,pengvin_log_level_t l,pengvin_utf8_t m){}
uint32_t spr;static uint64_t nres(pengvin_utf8_t n){return n.len;}static bool ninv(uint64_t h,const uint64_t*a,size_t n,uint64_t*r,size_t c){static unsigned z;for(size_t i=0;i<c;i++)r[i]=0;if(h==strlen("LOCALIZATION::GET_CURRENT_LANGUAGE"))r[0]=spr;if(h==21){r[0]=1;r[1]=2;}if(h==24)r[0]=++z/50&1;return 1;}
static bool kd(uint8_t v){return v==0x45;}static void bk(uintptr_t c,uint8_t v){}
static bool mess(uintptr_t c,pengvin_utf8_t t,float s,float*w,float*h){*w=t.len*8;*h=16;return 1;}
static int halb;static void txt(uintptr_t c,float x,float y,pengvin_utf8_t t,float s,float r,float g,float b,float a,float q){static __thread char v[3000];if(t.len>200)halb++;}
static void rct(uintptr_t c,float x,float y,float w,float h,float r,float g,float b,float a,float q){}
static _Atomic int aus;static pengvin_mod_callbacks_t cb;
static void* fbild(void*p){pengvin_overlay_t o={0};o.width=2560;o.height=1440;*(void**)&o.text=txt;*(void**)&o.measure=mess;*(void**)&o.rect=rct;while(!aus)bild(0,&o);return 0;}
static void* fein(void*p){pengvin_pad_t x={0};while(!aus){knoepfe_pad(0,0,1,&x);kersatz(0x46);hknopf(0,0);}return 0;}
int main(void){static pengvin_host_api_t h;h.log=tlog;*(void**)&h.natives.resolve=nres;*(void**)&h.natives.invoke=ninv;*(void**)&h.input.is_key_down=kd;*(void**)&h.input_ext.block_key=bk;H=&h;strcpy(dd,"/tmp/tafeltest.XXXXXX");mkdtemp(dd);char p[200];
 snprintf(p,200,"%s/vise",dd);mkdir(p,0755);strcat(p,"/scripts");mkdir(p,0755);strcat(p,"/.data");mkdir(p,0755);snprintf(datei,200,"%s/superman.json",p);snprintf(p,200,"%s/supergta",dd);mkdir(p,0755);snprintf(tdat,640,"%s",p);snprintf(tini,640,"%s/e.ini",p);
 {int f=open(tini,O_CREAT|O_WRONLY,0644);static const char*t="[KEYS]\nkey_powers = J\nkey_fly = Space\n[CONTROLLER]\npad_punch = X\n";write(f,t,strlen(t));close(f);}strcpy(tkeys,"KEYS");strcpy(tpads,"CONTROLLER");
 {extern uint32_t spr;spr=0x64CB58DA;soll("Spiel auf Deutsch (de)",hdeutsch()==1&&tdeutsch()==1);anleitung_bauen(1);soll("Tafel auf Deutsch",!strcmp(hT.z[0].a,"Kraefte an / aus")&&hT.n==13);spr=0x2FCD635A;soll("de-de",hdeutsch()==1);spr=0x08659ED8;soll("Spiel auf Englisch",hdeutsch()==0&&tdeutsch()==0);
  static const struct{uint32_t s,w;}t[]={{0x08659ED8,0x409},{0x64CB58DA,0x407},{0xAA176149,0x40c},{0xC15B10C4,0x40a},{0xA39448F0,0x80a},{0x6FCDF60B,0x416},{0x137FA7AC,0x804},{0xC74B7D3D,0x404},{0x12345678,0x409},{0,0x409}};int g=1;for(int i=0;i<TN(t);i++){spr=t[i].s;sprache_merken();if((uint32_t)gross[3]!=t[i].w){g=0;printf("  %08x: %x statt %x\n",t[i].s,(uint32_t)gross[3],t[i].w);}}soll("Menuesprache auf Automatisch folgt dem Spiel",g);}
 {static const struct{uint8_t v,m;const char*n;}t[]={{'P',0,"P"},{0x65,0,"Num 5"},{0x25,0,"Left"},{0xba,0,";"},{0xa5,0,"Right Alt"},{0x13,0,"key 19"},{0xa2,1,"Left Ctrl"},{0x70,0,"F1"},{'P',1,0},{0,0,0}};int g=1;for(int i=0;i<TN(t);i++){char b[48]="";pengvin_key_chord_t k={0};k.vk=t[i].v;k.modifiers=t[i].m;int r=ttaste(k,b,48);if(r!=!!t[i].n||r&&strcmp(b,t[i].n)){g=0;printf("  %x+%d: %d %s\n",t[i].v,t[i].m,r,b);}}soll("Tasten aus PengVIns Menue heissen wie in der Mod",g);}
 schreib("{\"cfg\":{\"army\":true,\"powers\":true}}");soll("Standardtaste, an",kraefte()==1);schreib("{\"cfg\":{\"powers\":false}}");soll("Standardtaste, aus",kraefte()==0);
 schreib("{\"binds\":{\"menu\":117,\"powers\":74},\"cfg\":{\"army\":true,\"powers\":true,\"volume\":0.85},\"pad_binds\":{\"powers\":45}}");soll("Taste umgelegt, an",kraefte()==1);
 schreib("{\"binds\":{\"powers\":74},\"cfg\":{\"powers\":false},\"pad_binds\":{\"powers\":45}}");soll("Taste umgelegt, aus",kraefte()==0);
 schreib("{ \"pad_binds\" : { \"powers\" : 45 } , \"probe cfg\":\"powers\",\"x\":[{\"powers\":true},\"cfg\"], \"cfg\" : { \"a\":{\"powers\":false},\"text\":\"\\\"powers\\\":false\", \"powers\" : true } }");soll("andere Reihenfolge, Leerzeichen, Fallen",kraefte()==1);
 schreib("{\"binds\":{\"powers\":74},\"cf");soll("halb geschrieben: alter Wert bleibt",kraefte()==1);
 {int na=TN(ta),nw=TN(tw),n=2*(na-1)+nw,ok=1;char q[300];snprintf(q,300,"%s/tasten",tdat);FILE*f=fopen(q,"w");for(int i=0;i<n;i++)fprintf(f,"W%d\n",i);fclose(f);tabgleich(ta,na,tw,nw,0);for(int i=0;i<2*na-2;i++){char e[9];snprintf(e,9,"W%d",i);ok&=!strcmp(tstand[i],e);}ok&=!*tstand[2*na-2]&&!*tstand[2*na-1];for(int i=0;i<nw;i++){char e[9];snprintf(e,9,"W%d",2*na-2+i);ok&=!strcmp(tstand[2*na+i],e);}soll("gespeicherte Tasten von 1.3.2 bleiben richtig zugeordnet",ok);unlink(q);}
 stand=1;pthread_t a,b,c;pthread_create(&a,0,fbild,0);pthread_create(&b,0,fein,0);pthread_create(&c,0,fbild,0);for(int i=0;i<3000;i++){if(i%3==0)schreib(i%2?"{\"binds\":{\"powers\":74},\"cfg\":{\"powers\":true}}":"{\"binds\":{\"powers\":74},\"cfg\":{\"powers\":false}}");takt(0,i,0.016,1);}aus=1;pthread_join(a,0);pthread_join(b,0);pthread_join(c,0);soll("Takt, Bild und Eingabe gleichzeitig",!halb);
 snprintf(p,200,"rm -r '%s'",dd);system(p);puts(gut?"alles bestanden":"NICHT BESTANDEN");return !gut;}
