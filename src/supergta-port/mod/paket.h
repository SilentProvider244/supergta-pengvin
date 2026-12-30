// Richtet die Mod beim ersten Start ein: Skriptpaket in VISEs Ordner "packages" legen, Einstellungen mit passenden Tasten anlegen.
// VISE liest seine Pakete, bevor diese Mod dran ist, deshalb gilt ein neues Paket erst nach einem Neustart.
#include <dirent.h>
#include <errno.h>
static int pgleich(const char*a,const char*b){static char x[65536],y[65536];int f=open(a,O_RDONLY|O_CLOEXEC),g=open(b,O_RDONLY|O_CLOEXEC),ok=f>=0&&g>=0;while(ok){int n=read(f,x,sizeof x),m=read(g,y,sizeof y);if(n!=m||n<0||n&&memcmp(x,y,n))ok=0;if(n<=0)break;}if(f>=0)close(f);if(g>=0)close(g);return ok;}
// was 0: jede Datei aus a liegt gleich in b; was 1: Ordner a nach b kopieren
static int pbaum(const char*a,const char*b,int was){DIR*d=opendir(a);if(!d)return 0;int ok=!was||!mkdir(b,0755);struct dirent*e;while(ok&&(e=readdir(d))){if(!strcmp(e->d_name,".")||!strcmp(e->d_name,".."))continue;char p[1100],q[1100];snprintf(p,1100,"%s/%s",a,e->d_name);snprintf(q,1100,"%s/%s",b,e->d_name);struct stat s;if(stat(p,&s))ok=0;else if(S_ISDIR(s.st_mode))ok=pbaum(p,q,was);else ok=was?pkopie(p,q):pgleich(p,q);}closedir(d);return ok;}
// Ausgeschaltet wird die Mod nicht geladen, VISE startet ihr Skript aus "packages" aber trotzdem. Deshalb liegt dort nach dem Beenden
// ein leeres Startskript, und beim Start kommt das Original zurueck. VISE merkt sich vorher nur den Ordner und liest das Skript spaeter.
static const char RUHE[]="-- Placeholder: SuperGTA (Port) puts its own script here while it is switched on.\n";
static void ruhewege(char*von,char*main_,char*neu){snprintf(von,700,"%s/packages/superman/scripts/main.luau",mdir);snprintf(main_,700,"%.*s/../vise/packages/superman/scripts/main.luau",(int)H->data_dir.len,(char*)H->data_dir.data);snprintf(neu,700,"%.*s/main.neu",(int)H->data_dir.len,(char*)H->data_dir.data);unlink(neu);}
static int ruht(const char*p){char b[sizeof RUHE+1];int f=open(p,O_RDONLY|O_CLOEXEC);if(f<0)return 0;int n=read(f,b,sizeof b);close(f);return n==sizeof RUHE-1&&!memcmp(b,RUHE,n);}
static void wecken(void){char v[700],m[700],n[700];ruhewege(v,m,n);if(ruht(m)&&(!pkopie(v,n)||rename(n,m)))say("Start script NOT put back: %s",strerror(errno));}
static void ruhen(void){char v[700],m[700],n[700];ruhewege(v,m,n);if(!pgleich(v,m))return;int f=open(n,O_WRONLY|O_CREAT|O_EXCL|O_CLOEXEC,0644),ok=0;if(f>=0){ok=write(f,RUHE,sizeof RUHE-1)==sizeof RUHE-1;if(close(f))ok=0;}if(!ok||rename(n,m))say("Start script NOT put to rest: %s",strerror(errno));}
static void einrichten(void){char von[640],nach[640],neu[700],p[700];snprintf(von,640,"%s/packages/superman",mdir);snprintf(p,700,"%.*s/../vise/packages",(int)H->data_dir.len,(char*)H->data_dir.data);snprintf(nach,640,"%.600s/superman",p);
 wecken();
 if(!pbaum(von,nach,0)){int l=strlen(p);mkdir(H->data_dir.len?(p[l-9]=0,p):p,0755);p[l-9]='/';mkdir(p,0755);snprintf(neu,700,"%.*s/paket-neu-%ld",(int)H->data_dir.len,(char*)H->data_dir.data,(long)time(0));int ok=pbaum(von,neu,1);
  if(ok&&!access(nach,F_OK)){char alt[700];snprintf(alt,700,"%.*s/paket-alt-%ld",(int)H->data_dir.len,(char*)H->data_dir.data,(long)time(0));ok=!rename(nach,alt);say("The package that was there is kept in %s",alt);}
  if(ok)ok=!rename(neu,nach);paketneu=ok?1:-1;say(ok?"Script package copied to %s":"Script package NOT copied to %s: %s",nach,strerror(errno));}
 // Erster Start: M oeffnet im Spiel die Karte, Shift und Strg meldet PengVIn getrennt nach links und rechts
 snprintf(p,700,"%s/superman_settings.ini",mdir);snprintf(neu,700,"%s/settings-default.ini",mdir);behalten_holen(p,neu);
 snprintf(p,700,"%.*s/../vise/scripts/.data",(int)H->data_dir.len,(char*)H->data_dir.data);snprintf(neu,700,"%.660s/superman.json",p);if(access(neu,F_OK)){char*q=strstr(p,"/scripts/");q[8]=0;mkdir(p,0755);q[8]='/';mkdir(p,0755);int f=open(neu,O_WRONLY|O_CREAT|O_EXCL|O_CLOEXEC,0644);if(f>=0){dprintf(f,"{\"binds\":{\"menu\":117,\"fast\":160,\"down\":162}}");close(f);}}}
