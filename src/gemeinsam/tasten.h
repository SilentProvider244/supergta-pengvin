// Tasten unter Einstellungen > PengVIn > Mods aendern. Schreibt die Wahl in die INI der portierten Mod.
// Braucht vorher: H, mdir, say(). TSTIL 0 = VIronMan-Namen, 1 = SuperGTA-Namen.
#include <strings.h>
#include <sys/stat.h>
typedef struct{const char*id,*en,*de,*kn,*pn;uint8_t vk;uint32_t pad;int nimm;pengvin_action_id_t a;}taktion;
typedef struct{const char*id,*en,*de,*kn;int pad;const char*st;pengvin_config_id_t c;int da;}twahl;
#define TMAX 420
static const char*tok[TMAX],*top[TMAX];static int tokn,topn;static char tmem[24000];static int tmemn;static char tdat[640],tini[640],tkeys[40],tpads[40];
static const char*tmerk(const char*s){int l=strlen(s)+1;if(tmemn+l>(int)sizeof tmem)return s;char*r=tmem+tmemn;memcpy(r,s,l);tmemn+=l;return r;}
#if TSTIL
static const struct{uint32_t b;const char*n;}tpn[]={{1<<11,"RB"},{1<<10,"LB"},{1<<12,"LS"},{1<<13,"RS"},{1<<1,"View"},{1<<2,"A"},{1<<3,"B"},{1<<4,"X"},{1<<5,"Y"},{1<<6,"D-pad up"},{1<<7,"D-pad down"},{1<<8,"D-pad left"},{1<<9,"D-pad right"},{0,"LT"},{0,"RT"}};
static const struct{uint8_t v;const char*n;}tkn[]={{0x20,"Space"},{0xa0,"Left Shift"},{0xa1,"Right Shift"},{0xa2,"Left Ctrl"},{0xa3,"Right Ctrl"},{0xa4,"Left Alt"},{9,"Tab"},{8,"Backspace"},{13,"Enter"},{0x14,"Caps Lock"},{0x21,"Page Up"},{0x22,"Page Down"},{0x23,"End"},{0x24,"Home"},{0x2d,"Insert"},{0x2e,"Delete"},{0,"Left click"},{0,"Right click"},{0,"Middle click"},{0,"Mouse side 1"},{0,"Mouse side 2"}};
#define TPLUS " + "
#define TNIX "none"
#else
static const struct{uint32_t b;const char*n;}tpn[]={{1<<10,"LB"},{1<<11,"RB"},{1<<12,"L3"},{1<<13,"R3"},{1<<1,"View"},{1<<0,"Menu"},{1<<2,"A"},{1<<3,"B"},{1<<4,"X"},{1<<5,"Y"},{1<<6,"DPadUp"},{1<<7,"DPadDown"},{1<<8,"DPadLeft"},{1<<9,"DPadRight"},{0,"LT"},{0,"RT"}};
static const struct{uint8_t v;const char*n;}tkn[]={{0x20,"Space"},{0xa0,"Shift"},{0xa2,"Ctrl"},{0xa4,"Alt"},{9,"Tab"},{0,"LeftMouse"},{0,"RightMouse"},{0,"MiddleMouse"},{0,"Mouse4"},{0,"Mouse5"}};
#define TPLUS "+"
#define TNIX "None"
#endif
#define TN(x) ((int)(sizeof x/sizeof*x))
static void tlisten(void){char b[64];for(int i=0;i<TN(tkn);i++)tok[tokn++]=tkn[i].n;for(char c='A';c<='Z';c++){b[0]=c;b[1]=0;tok[tokn++]=tmerk(b);}for(char c='0';c<='9';c++){b[0]=c;b[1]=0;tok[tokn++]=tmerk(b);}for(int i=1;i<13;i++){snprintf(b,64,"F%d",i);tok[tokn++]=tmerk(b);}
 top[topn++]=TNIX;
#if !TSTIL
 tok[tokn++]=TNIX;top[topn++]="Auto";
#endif
 for(int i=0;i<TN(tpn);i++)top[topn++]=tpn[i].n;for(int h=0;h<4;h++)for(int i=0;i<TN(tpn);i++)if(i!=h){snprintf(b,64,"%s" TPLUS "%s",tpn[h].n,tpn[i].n);top[topn++]=tmerk(b);}}
static int ttaste(pengvin_key_chord_t k,char*o,int c){if(!k.vk){if(TSTIL)return 0;snprintf(o,c,TNIX);return 1;}if(k.modifiers&&!(k.vk>=0xa0&&k.vk<=0xa5))return 0;if(k.vk>='A'&&k.vk<='Z'||k.vk>='0'&&k.vk<='9'){snprintf(o,c,"%c",k.vk);return 1;}if(k.vk>=0x70&&k.vk<=0x7b){snprintf(o,c,"F%d",k.vk-0x6f);return 1;}for(int i=0;i<TN(tkn);i++)if(tkn[i].v==k.vk){snprintf(o,c,"%s",tkn[i].n);return 1;}
#if TSTIL /* Namen aus menudef.luau der Mod; alle uebrigen Tasten nimmt sie als "key NUMMER" an */
 static const struct{uint8_t v;const char*n;}m[]={{0x25,"Left"},{0x26,"Up"},{0x27,"Right"},{0x28,"Down"},{0xa5,"Right Alt"},{0xba,";"},{0xbb,"="},{0xbc,","},{0xbd,"-"},{0xbe,"."},{0xbf,"/"},{0xc0,"`"},{0xdb,"["},{0xdc,"\\"},{0xdd,"]"},{0xde,"'"}};for(int i=0;i<TN(m);i++)if(m[i].v==k.vk){snprintf(o,c,"%s",m[i].n);return 1;}
 if(k.vk>=0x60&&k.vk<=0x69){snprintf(o,c,"Num %d",k.vk-0x60);return 1;}if(k.vk>6&&k.vk<255){snprintf(o,c,"key %d",k.vk);return 1;}
#endif
 return 0;}
static int tknopf(uint32_t p,char*o,int c){if(!p){snprintf(o,c,TNIX);return 1;}int n=0;*o=0;for(int i=0;i<TN(tpn);i++)if(tpn[i].b&p){int l=strlen(o);snprintf(o+l,c-l,"%s%s",l?TPLUS:"",tpn[i].n);n++;p&=~tpn[i].b;}return !p&&n<3;}
// Einen Wert lesen oder ersetzen, alles andere bleibt Byte fuer Byte
static int tdatei(const char*p,char*b,int c){int f=open(p,O_RDONLY|O_CLOEXEC);if(f<0)return -1;int n=0,r;while(n<c-1&&(r=read(f,b+n,c-1-n))>0)n+=r;close(f);b[n]=0;return n;}
static char*tfinde(char*b,const char*sek,const char*n,int*len){int in=0,l=strlen(n),sl=strlen(sek);for(char*z=b;*z;){char*e=strchr(z,'\n');if(!e)e=z+strlen(z);if(*z=='[')in=!strncmp(z+1,sek,sl)&&z[1+sl]==']';else if(in&&!strncasecmp(z,n,l)){char*q=z+l;while(*q==' ')q++;if(*q=='='){q++;while(*q==' ')q++;char*x=e;while(x>q&&(x[-1]=='\r'||x[-1]==' '))x--;*len=x-q;return q;}}z=*e?e+1:e;}return 0;}
static int tlies(const char*sek,const char*n,char*o,int c){static char b[40000];if(tdatei(tini,b,sizeof b)<0)return 0;int l;char*q=tfinde(b,sek,n,&l);if(!q)return 0;snprintf(o,c,"%.*s",l,q);return 1;}
static int tsetz(const char*sek,const char*n,const char*w){static char b[40000];int g=tdatei(tini,b,sizeof b),l;if(g<0||g>39000)return -1;char*q=tfinde(b,sek,n,&l);if(!q)return -1;if(l==(int)strlen(w)&&!memcmp(q,w,l))return 0;char p[660];snprintf(p,660,"%s.neu",tini);int f=open(p,O_WRONLY|O_CREAT|O_TRUNC|O_CLOEXEC,0644);if(f<0)return -1;int a=q-b,r=g-a-l;int ok=write(f,b,a)==a&&write(f,w,strlen(w))==(long)strlen(w)&&write(f,q+l,r)==r;close(f);if(!ok||rename(p,tini)){unlink(p);return -1;}return 1;}
// Beim Start melden. Deutsch, sobald ein frueherer Start das Spiel auf Deutsch gesehen hat.
static int tdeutsch(void){char p[660],b[8];snprintf(p,660,"%s/sprache",tdat);return tdatei(p,b,8)>0&&b[0]=='d';}
static void tsprache(int de){char p[660];snprintf(p,660,"%s/sprache",tdat);if(tdeutsch()==de)return;int f=open(p,O_WRONLY|O_CREAT|O_TRUNC|O_CLOEXEC,0644);if(f>=0){write(f,de?"d":"e",1);close(f);}}
#define TU(t) ((pengvin_utf8_t){(void*)(t),strlen(t)})
static void tmelden(const char*ini,const char*sk,const char*sp,taktion*a,int na,twahl*w,int nw){snprintf(tini,640,"%s",ini);snprintf(tkeys,40,"%s",sk);snprintf(tpads,40,"%s",sp);snprintf(tdat,640,"%.*s",(int)H->data_dir.len,(char*)H->data_dir.data);int de=tdeutsch();tlisten();static pengvin_utf8_t ko[TMAX],po[TMAX];for(int i=0;i<tokn;i++)ko[i]=TU(tok[i]);for(int i=0;i<topn;i++)po[i]=TU(top[i]);
 int g=0;for(int i=0;i<na;i++){pengvin_action_desc_t d={sizeof d};d.id=TU(a[i].id);d.label=TU(de?a[i].de:a[i].en);d.description=TU("");d.default_key.vk=a[i].vk;d.default_pad.buttons=a[i].pad;d.consume=a[i].nimm;if(H->actions.register_action)a[i].a=H->actions.register_action(H->actions.ctx,&d);g+=a[i].a!=0;}
 for(int i=0;i<nw;i++){const char**l=w[i].pad?top:tok;int n=w[i].pad?topn:tokn,s=-1;for(int k=0;k<n;k++)if(!strcmp(l[k],w[i].st))s=k;if(s<0){say("Tastenliste kennt %s nicht",w[i].st);continue;}if(H->config.register_choice){w[i].c=H->config.register_choice(H->config.ctx,TU(w[i].id),TU(de?w[i].de:w[i].en),TU(""),w[i].pad?po:ko,n,s,0,0);w[i].da=1;g++;}}
 say("Tasten im Einstellungsmenue: %d von %d",g,na+nw);}
// Merkt sich je Taste, was zuletzt aus dem PengVIn-Menue kam: nur Aenderungen dort werden uebertragen, Aenderungen in der Mod bleiben
static char tstand[64][48];static int tstandda;
static void teins(int i,const char*sek,const char*n,const char*w,int immer,int*neu){if(i>63||!n)return;char ist[64];if(!strcmp(tstand[i],w)&&!immer)return;if(!*tstand[i]&&!immer){snprintf(tstand[i],48,"%s",w);*neu=1;return;}if(!tlies(sek,n,ist,64))return;if(strcmp(ist,w)){int r=tsetz(sek,n,w);if(r<0){static int m;if(!m++)say("Einstellungen nicht schreibbar: %s",tini);return;}say("Taste %s: %s statt %s",n,w,ist);}if(strcmp(tstand[i],w)){snprintf(tstand[i],48,"%s",w);*neu=1;}}
// Andersherum: hat die Mod selbst eine Taste geaendert (eigenes Menue, Datei von Hand), zeigt PengVIns Menue den neuen Wert.
// Nur wenn dort seit dem letzten Abgleich nichts geaendert wurde, sonst gilt PengVIn.
static void tzurueck(twahl*w,int nw,int ab,int*neu){static struct timespec alt;struct stat s;if(!H->config.set_choice||!H->config.get_choice||stat(tini,&s)||s.st_mtim.tv_sec==alt.tv_sec&&s.st_mtim.tv_nsec==alt.tv_nsec)return;alt=s.st_mtim;
 for(int i=0;i<nw&&ab+i<64;i++){if(!w[i].da)continue;const char**l=w[i].pad?top:tok;int n=w[i].pad?topn:tokn;uint32_t x=H->config.get_choice(H->config.ctx,w[i].c);char b[64];if(x>=(uint32_t)n||strcmp(l[x],tstand[ab+i])||!tlies(w[i].pad?tpads:tkeys,w[i].kn,b,64)||!strcmp(b,l[x]))continue;
  for(int k=0;k<n;k++)if(!strcmp(l[k],b)){if(H->config.set_choice(H->config.ctx,w[i].c,k)){snprintf(tstand[ab+i],48,"%s",b);*neu=1;say("Einstellungsmenue: %s ist jetzt %s",w[i].kn,b);}break;}}}
static int tabgleich(taktion*a,int na,twahl*w,int nw,int immer){char p[660],b[48];snprintf(p,660,"%s/tasten",tdat);struct stat st;if(stat(tini,&st))return 0;if(!tstandda){tstandda=1;static char d[4000];if(tdatei(p,d,4000)>0){int i=0;for(char*z=d;*z&&i<64;i++){char*e=strchr(z,'\n');if(!e)break;*e=0;snprintf(tstand[i],48,"%s",z);z=e+1;}
  // Eine Aktion kam hinten dazu: die Auswahllisten stehen in der alten Datei zwei Zeilen weiter vorn. Leer heisst: noch nie abgeglichen
#ifndef TNURWAHL /* Mods, bei denen nur Auswahllisten dazukamen: gleiche Zeilenzahl, aber nichts verschieben */
  if(na>1&&i==2*(na-1)+nw&&i+2<=64){memmove(tstand+2*na,tstand+2*na-2,nw*sizeof*tstand);memset(tstand+2*na-2,0,2*sizeof*tstand);}
#endif
 }}
 int k=0,neu=0;if(!immer)tzurueck(w,nw,2*na,&neu);for(int i=0;i<na;i++){pengvin_key_chord_t kc={0};pengvin_pad_chord_t pc={0};int da=a[i].a&&H->actions_ext.get_binding&&H->actions_ext.get_binding(H->actions_ext.ctx,a[i].a,&kc,&pc);if(da&&ttaste(kc,b,48))teins(k,tkeys,a[i].kn,b,immer,&neu);
#ifdef TNEIN /* Taste im Menue gewaehlt, die die Mod nicht kann: TNEIN(aktion,knopf) sagt es dem Spieler */
  else if(da)TNEIN(i,0,kc.vk|kc.modifiers<<8);if(da&&!tknopf(pc.buttons,b,48))TNEIN(i,1,pc.buttons);
#endif
  k++;if(da&&tknopf(pc.buttons,b,48))teins(k,tpads,a[i].pn,b,immer,&neu);k++;}
 for(int i=0;i<nw;i++){if(w[i].da&&H->config.get_choice){uint32_t x=H->config.get_choice(H->config.ctx,w[i].c);if(x<(uint32_t)(w[i].pad?topn:tokn))teins(k,w[i].pad?tpads:tkeys,w[i].kn,(w[i].pad?top:tok)[x],immer,&neu);}k++;}
 if(neu){int f=open(p,O_WRONLY|O_CREAT|O_TRUNC|O_CLOEXEC,0644);if(f>=0){for(int i=0;i<k&&i<64;i++)dprintf(f,"%s\n",tstand[i]);close(f);}}return neu;}
