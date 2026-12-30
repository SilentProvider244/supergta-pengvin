// Richtet die Mod beim ersten Start ein: Skriptpaket in VISEs Ordner "packages" legen, Einstellungen mit passenden Tasten anlegen.
// VISE liest seine Pakete, bevor diese Mod dran ist, deshalb gilt ein neues Paket erst nach einem Neustart.
#include <dirent.h>
#include <errno.h>
#include <sys/sendfile.h>
static int pkopie(const char*a,const char*b){int f=open(a,O_RDONLY|O_CLOEXEC),g=open(b,O_WRONLY|O_CREAT|O_EXCL|O_CLOEXEC,0644),ok=0;struct stat s;if(f>=0&&g>=0&&!fstat(f,&s)){off_t o=0;while(o<s.st_size&&sendfile(g,f,&o,s.st_size-o)>0);ok=o==s.st_size;}if(f>=0)close(f);if(g>=0&&close(g))ok=0;return ok;}
static int pgleich(const char*a,const char*b){static char x[65536],y[65536];int f=open(a,O_RDONLY|O_CLOEXEC),g=open(b,O_RDONLY|O_CLOEXEC),ok=f>=0&&g>=0;while(ok){int n=read(f,x,sizeof x),m=read(g,y,sizeof y);if(n!=m||n<0||n&&memcmp(x,y,n))ok=0;if(n<=0)break;}if(f>=0)close(f);if(g>=0)close(g);return ok;}
// was 0: jede Datei aus a liegt gleich in b; was 1: Ordner a nach b kopieren
static int pbaum(const char*a,const char*b,int was){DIR*d=opendir(a);if(!d)return 0;int ok=!was||!mkdir(b,0755);struct dirent*e;while(ok&&(e=readdir(d))){if(!strcmp(e->d_name,".")||!strcmp(e->d_name,".."))continue;char p[1100],q[1100];snprintf(p,1100,"%s/%s",a,e->d_name);snprintf(q,1100,"%s/%s",b,e->d_name);struct stat s;if(stat(p,&s))ok=0;else if(S_ISDIR(s.st_mode))ok=pbaum(p,q,was);else ok=was?pkopie(p,q):pgleich(p,q);}closedir(d);return ok;}
static void einrichten(void){char von[640],nach[640],neu[700],p[700];snprintf(von,640,"%s/packages/superman",mdir);snprintf(p,700,"%.*s/../vise/packages",(int)H->data_dir.len,(char*)H->data_dir.data);snprintf(nach,640,"%.600s/superman",p);
 if(!pbaum(von,nach,0)){int l=strlen(p);mkdir(H->data_dir.len?(p[l-9]=0,p):p,0755);p[l-9]='/';mkdir(p,0755);snprintf(neu,700,"%.*s/paket-neu-%ld",(int)H->data_dir.len,(char*)H->data_dir.data,(long)time(0));int ok=pbaum(von,neu,1);
  if(ok&&!access(nach,F_OK)){char alt[700];snprintf(alt,700,"%.*s/paket-alt-%ld",(int)H->data_dir.len,(char*)H->data_dir.data,(long)time(0));ok=!rename(nach,alt);say("The package that was there is kept in %s",alt);}
  if(ok)ok=!rename(neu,nach);paketneu=ok?1:-1;say(ok?"Script package copied to %s":"Script package NOT copied to %s: %s",nach,strerror(errno));}
 // Erster Start: M oeffnet im Spiel die Karte, Shift und Strg meldet PengVIn getrennt nach links und rechts
 snprintf(p,700,"%s/superman_settings.ini",mdir);snprintf(neu,700,"%s/settings-default.ini",mdir);if(access(p,F_OK)&&!access(neu,R_OK))say(pkopie(neu,p)?"Settings written with the default keys":"Settings NOT written");
 snprintf(p,700,"%.*s/../vise/scripts/.data",(int)H->data_dir.len,(char*)H->data_dir.data);snprintf(neu,700,"%.660s/superman.json",p);if(access(neu,F_OK)){char*q=strstr(p,"/scripts/");q[8]=0;mkdir(p,0755);q[8]='/';mkdir(p,0755);int f=open(neu,O_WRONLY|O_CREAT|O_EXCL|O_CLOEXEC,0644);if(f>=0){dprintf(f,"{\"binds\":{\"menu\":117,\"fast\":160,\"down\":162}}");close(f);}}}
