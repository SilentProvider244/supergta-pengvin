// Einstellungen ueberleben ein Update: Der Launcher ersetzt den Mod-Ordner, deshalb liegt eine Kopie der INI im Datenordner.
// Braucht vorher: H, say(), fcntl, sys/stat, unistd.
#include <sys/sendfile.h>
static int pkopie(const char*a,const char*b){int f=open(a,O_RDONLY|O_CLOEXEC),g=open(b,O_WRONLY|O_CREAT|O_EXCL|O_CLOEXEC,0644),ok=0;struct stat s;if(f>=0&&g>=0&&!fstat(f,&s)){off_t o=0;while(o<s.st_size&&sendfile(g,f,&o,s.st_size-o)>0);ok=o==s.st_size;}if(f>=0)close(f);if(g>=0&&close(g))ok=0;return ok;}
static char bini[640],bkopie[700];
static void behalten_holen(const char*ini,const char*standard){snprintf(bini,640,"%s",ini);snprintf(bkopie,700,"%.*s/%s",(int)H->data_dir.len,(char*)H->data_dir.data,strrchr(ini,'/')+1);if(!access(ini,F_OK))return;const char*q=!access(bkopie,R_OK)?bkopie:standard;say(pkopie(q,ini)?"Settings taken from %s":"Settings NOT taken from %s",q);}
static void behalten_merken(void){static struct timespec alt;struct stat s;if(!*bini||stat(bini,&s)||!s.st_size||s.st_mtim.tv_sec==alt.tv_sec&&s.st_mtim.tv_nsec==alt.tv_nsec)return;alt=s.st_mtim;char n[720];snprintf(n,720,"%s.neu",bkopie);unlink(n);if(!pkopie(bini,n)||rename(n,bkopie)){static int m;if(!m++)say("Settings could not be backed up");}}
