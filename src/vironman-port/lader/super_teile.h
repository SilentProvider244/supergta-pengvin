// Zusatz fuer SuperGTAs drei kleine Plugins: C-Laufzeit, SHA-256, Dateisuche und eine kleine ViceHook-Schnittstelle.
#include <dirent.h>
#include <fnmatch.h>
#include <ucontext.h>
static W float asinf_(float x){return asinf(x);} static W float atan2f_(float y,float x){return atan2f(y,x);} static W float atanf_(float x){return atanf(x);} static W float remf_(float a,float b){return remainderf(a,b);}
static W void* memchr_(const void*p,int c,u64 n){return (void*)memchr(p,c,n);} static W char* strstr_(const char*a,const char*b){return (char*)strstr(a,b);} static W int strcmp_(const char*a,const char*b){return strcmp(a,b);} static W int atoi_(const char*a){return atoi(a);}
static W u64 wcslen_(const u16*s){u64 n=0;while(s[n])n++;return n;} static u16 wl(u16 c){return c>='A'&&c<='Z'?c+32:c;}
static W int wcsnicmp_(const u16*a,const u16*b,u64 n){for(u64 i=0;i<n;i++){int d=wl(a[i])-wl(b[i]);if(d||!a[i])return d;}return 0;} static W int lstrcmpiW_(const u16*a,const u16*b){return wcsnicmp_(a,b,~0ull);}
static W int rand_(void){return rand()&0x7fff;} static W void* malloc_(u64 n){return malloc(n);} static W void free_(void*p){free(p);} static W void* realloc_(void*p,u64 n){return realloc(p,n);} static W void* amalloc_(u64 n,u64 a){return aligned_alloc(a,(n+a-1)&~(a-1));}
static W void initterm_(W void(**a)(void),W void(**e)(void)){for(;a<e;a++)if(*a)(*a)();} static W int initterme_(W int(**a)(void),W int(**e)(void)){for(;a<e;a++)if(*a){int r=(*a)();if(r)return r;}return 0;}
static W int nichts(void){return 0;} static W void abort_(void){say("[lader] abort von +%lx\n",(u64)__builtin_return_address(0)-(u64)base);_exit(3);}
static W void* iob(u32 i){return (void*)(u64)(i+1);} static W u64 fwrite_(const void*p,u64 a,u64 n,void*f){write(1,p,a*n);return n;} static W int fputc_(int c,void*f){char b=c;write(1,&b,1);return c;}
// Windows-Argumentliste (je 8 Byte) selbst auswerten
static int wfmt(char*o,u64 n,const char*f,u64*a){u64 k=0;char t[1200];
 #define AUS(s,l) do{u64 l_=(l);for(u64 q_=0;q_<l_;q_++){if(o&&k+1<n)o[k]=(s)[q_];k++;}}while(0)
 for(;*f;f++){if(*f!='%'){AUS(f,1);continue;}if(f[1]=='%'){AUS(f,1);f++;continue;}char sp[40];int j=0,lang=0;sp[j++]='%';f++;while(strchr("-+ #0123456789.*lhzIjt",*f)&&*f){if(*f=='*'){j+=sprintf(sp+j,"%d",(int)*a++);f++;continue;}if(*f=='l'||*f=='z'||*f=='I'||*f=='j'||*f=='h'){if(f[0]=='l'&&f[1]=='l'){lang=1;f+=2;continue;}if(*f=='z'||*f=='j')lang=1;if(!strncmp(f,"I64",3)){lang=1;f+=3;continue;}f++;continue;}if(j<30)sp[j++]=*f;f++;}
  if(strchr("diuxXoc",*f)){if(lang){sp[j++]='l';sp[j++]='l';}sp[j++]=*f;sp[j]=0;int l=lang?snprintf(t,1200,sp,(long long)*a):snprintf(t,1200,sp,(int)*a);a++;AUS(t,l>1199?1199:l);}
  else if(strchr("fFeEgGaA",*f)){sp[j++]=*f;sp[j]=0;double d;memcpy(&d,a++,8);int l=snprintf(t,1200,sp,d);AUS(t,l>1199?1199:l);}
  else if(*f=='s'){sp[j++]='s';sp[j]=0;const char*s=(char*)*a++;char*q=0;int l=asprintf(&q,sp,s?s:"(null)");AUS(q,l);free(q);}
  else if(*f=='p'){int l=snprintf(t,1200,"%016lx",*a++);AUS(t,l);}else{say("[lader] Format %%%c unbekannt\n",*f);}}
 if(o&&n)o[k<n?k:n-1]=0;return k;}
static W int vsprintf_(u64 op,char*o,u64 n,const char*f,void*l,u64*a){int k=wfmt(o,n,f,a);if((u64)k>=n&&!(op&2)&&o)return -1;return k;}
static W int vfprintf_(u64 op,void*fl,const char*f,void*l,u64*a){char b[4096];int k=wfmt(b,4096,f,a);write(1,b,k<4095?k:4095);return k;}
static W int vsscanf_(u64 op,const char*s,u64 n,const char*f,void*l,u64*a){char b[4096];u64 m=n<4095?n:4095;m=strnlen(s,m);memcpy(b,s,m);b[m]=0;return sscanf(b,f,(void*)a[0],(void*)a[1],(void*)a[2],(void*)a[3],(void*)a[4],(void*)a[5]);}
// SHA-256
static const u32 K2[64]={0x428a2f98,0x71374491,0xb5c0fbcf,0xe9b5dba5,0x3956c25b,0x59f111f1,0x923f82a4,0xab1c5ed5,0xd807aa98,0x12835b01,0x243185be,0x550c7dc3,0x72be5d74,0x80deb1fe,0x9bdc06a7,0xc19bf174,0xe49b69c1,0xefbe4786,0x0fc19dc6,0x240ca1cc,0x2de92c6f,0x4a7484aa,0x5cb0a9dc,0x76f988da,0x983e5152,0xa831c66d,0xb00327c8,0xbf597fc7,0xc6e00bf3,0xd5a79147,0x06ca6351,0x14292967,0x27b70a85,0x2e1b2138,0x4d2c6dfc,0x53380d13,0x650a7354,0x766a0abb,0x81c2c92e,0x92722c85,0xa2bfe8a1,0xa81a664b,0xc24b8b70,0xc76c51a3,0xd192e819,0xd6990624,0xf40e3585,0x106aa070,0x19a4c116,0x1e376c08,0x2748774c,0x34b0bcb5,0x391c0cb3,0x4ed8aa4a,0x5b9cca4f,0x682e6ff3,0x748f82ee,0x78a5636f,0x84c87814,0x8cc70208,0x90befffa,0xa4506ceb,0xbef9a3f7,0xc67178f2};
typedef struct{u32 h[8];u8 b[64];u64 n;}sha;
static void shab(sha*s,const u8*p){u32 w[64],v[8];for(int i=0;i<16;i++)w[i]=p[4*i]<<24|p[4*i+1]<<16|p[4*i+2]<<8|p[4*i+3];
 #define RR(x,n) ((x)>>(n)|(x)<<(32-(n)))
 for(int i=16;i<64;i++)w[i]=w[i-16]+w[i-7]+(RR(w[i-15],7)^RR(w[i-15],18)^w[i-15]>>3)+(RR(w[i-2],17)^RR(w[i-2],19)^w[i-2]>>10);memcpy(v,s->h,32);
 for(int i=0;i<64;i++){u32 a=v[7]+(RR(v[4],6)^RR(v[4],11)^RR(v[4],25))+((v[4]&v[5])^(~v[4]&v[6]))+K2[i]+w[i],b=(RR(v[0],2)^RR(v[0],13)^RR(v[0],22))+((v[0]&v[1])^(v[0]&v[2])^(v[1]&v[2]));memmove(v+1,v,28);v[4]+=a;v[0]=a+b;}for(int i=0;i<8;i++)s->h[i]+=v[i];}
static void shau(sha*s,const u8*p,u64 n){while(n){u64 o=s->n&63,k=64-o<n?64-o:n;memcpy(s->b+o,p,k);s->n+=k;p+=k;n-=k;if(!(s->n&63))shab(s,s->b);}}
static W u32 BCreate_(void*a,void**h,void*ob,u32 on,void*k,u32 kn,u32 f){sha*s=calloc(1,sizeof*s);static const u32 i[8]={0x6a09e667,0xbb67ae85,0x3c6ef372,0xa54ff53a,0x510e527f,0x9b05688c,0x1f83d9ab,0x5be0cd19};memcpy(s->h,i,32);*h=s;return 0;}
static W u32 BData_(sha*s,const u8*p,u32 n,u32 f){shau(s,p,n);return 0;}
static W u32 BFin_(sha*s,u8*o,u32 n,u32 f){u64 bits=s->n*8;u8 z=0x80;shau(s,&z,1);z=0;while((s->n&63)!=56)shau(s,&z,1);u8 l[8];for(int i=0;i<8;i++)l[i]=bits>>(56-8*i);shau(s,l,8);for(u32 i=0;i<n&&i<32;i++)o[i]=s->h[i/4]>>(24-8*(i&3));return 0;}
static W u32 BOpen_(void**h,const u16*alg,const u16*im,u32 f){char a[64];w2a(alg,a,64);say("[lader] Pruefsummenart %s\n",a);*h=(void*)1;return strcmp(a,"SHA256")?0xc00000bb:0;} static W u32 BDel_(void*s){free(s);return 0;}
// Dateien mit breiten Namen; Gross- und Kleinschreibung wie unter Windows egal
// d fasst 1024 Byte. Passt ein Name nicht, kommt ein leerer Pfad zurueck: jede Dateifunktion meldet dann "nicht gefunden"
static void lpathW(const u16*n,char*d){char a[1024];*d=0;if(!w2a(n,a,1024)||strlen(a)>1000){say("[lader] Pfad zu lang\n");return;}lpath(!strncmp(a,"\\\\?\\",4)?a+4:a,d);struct stat s;if(!stat(d,&s))return;char o[1024]="",t[1024];snprintf(t,1024,"%s",d);for(char*sv=0,*p=strtok_r(t,"/",&sv);p;p=strtok_r(0,"/",&sv)){DIR*D=opendir(*o?o:"/");struct dirent*e;char hit[300];snprintf(hit,300,"%s",p);if(D){while((e=readdir(D)))if(!strcasecmp(e->d_name,p)){snprintf(hit,300,"%s",e->d_name);break;}closedir(D);}size_t l=strlen(o),h=strlen(hit);if(l+h+2>sizeof o){say("[lader] Pfad zu lang\n");*d=0;return;}o[l]='/';memcpy(o+l+1,hit,h+1);}strcpy(d,o);}
static u64 ftm(struct stat*s){return s->st_mtime*10000000ull+116444736000000000ull;}
static W int FAttrExW_(const u16*n,int l,u32*o){char p[1024];struct stat s;lpathW(n,p);if(stat(p,&s)){lasterr=2;return 0;}memset(o,0,36);o[0]=S_ISDIR(s.st_mode)?16:32;u64 t=ftm(&s);memcpy(o+5,&t,8);o[7]=s.st_size>>32;o[8]=s.st_size;return 1;} static W u32 FAttrW_(const u16*n){u32 o[9];return FAttrExW_(n,0,o)?o[0]:~0u;}
typedef struct{DIR*d;char dir[1024],pat[256];}fnd;
static int fnext(fnd*f,u32*o){struct dirent*e;while((e=readdir(f->d))){if(fnmatch(f->pat,e->d_name,FNM_CASEFOLD))continue;char p[1400];snprintf(p,1400,"%s/%s",f->dir,e->d_name);struct stat s;if(stat(p,&s))continue;memset(o,0,592);o[0]=S_ISDIR(s.st_mode)?16:32;u64 t=ftm(&s);memcpy(o+5,&t,8);o[7]=s.st_size>>32;o[8]=s.st_size;if(!a2w(e->d_name,(u16*)(o+11),260))continue;return 1;}lasterr=18;return 0;}
static W void* FFirstW_(const u16*n,u32*o){char p[1024];lpathW(n,p);char*s=strrchr(p,'/');fnd*f=calloc(1,sizeof*f);snprintf(f->pat,256,"%s",s?s+1:p);if(!strcmp(f->pat,"*.*"))strcpy(f->pat,"*");if(s)*s=0;snprintf(f->dir,1024,"%s",*p?p:"/");f->d=opendir(f->dir);if(!f->d||!fnext(f,o)){lasterr=f->d?2:3;if(f->d)closedir(f->d);free(f);return (void*)-1;}return f;}
static W int FNextW_(fnd*f,u32*o){return fnext(f,o);} static W int FClose_(fnd*f){if(!f||f==(void*)-1)return 0;closedir(f->d);free(f);return 1;}
static W int DelW_(const u16*n){char p[1024];lpathW(n,p);say("[lader] loescht %s\n",p);return !unlink(p);} static W int MoveW_(const u16*a,const u16*b,u32 f){char p[1024],q[1024];lpathW(a,p);lpathW(b,q);say("[lader] benennt %s um\n",p);return !rename(p,q);}
static W int nein(void){lasterr=2;return 0;} static W u32 Tick32_(void){return GetTickCount64_();} static W u32 Lang_(void){return 0x407;}
static W int RPM_(void*h,void*a,void*b,u64 n,u64*g){memcpy(b,a,n);if(g)*g=n;return 1;} static W int WPM_(void*h,void*a,void*b,u64 n,u64*g){memcpy(a,b,n);if(g)*g=n;return 1;}
// ---- ViceHook: Skripte laufen als eigene Faeden, immer nur einer zur Zeit
typedef struct{W void(*f)(void);sem_t an,aus;u64 bis;int ende;}skr;static skr*sk[16];static int nsk;
#define ich (*(skr**)&faden()->ich_)
static u64 jetzt;
static void* sfad(void*p){ich=p;thread_env();stack_t ss={malloc(262144),0,262144};sigaltstack(&ss,0);sem_wait(&ich->an);ich->f();ich->ende=1;say("[vicehook] Skript zu Ende\n");sem_post(&ich->aus);return 0;}
static W void sreg(void*m,void*f){skr*s=calloc(1,sizeof*s);s->f=f;sem_init(&s->an,0,0);sem_init(&s->aus,0,0);sk[nsk++]=s;pthread_t t;pthread_create(&t,0,sfad,s);say("[vicehook] Skript angemeldet +%lx\n",(u64)f-(u64)base);} static W void sunreg(void*m){}
static W void swait(u32 ms){ich->bis=jetzt+(ms?ms:1);sem_post(&ich->aus);sem_wait(&ich->an);}
static void takt(void){jetzt+=16;for(int i=0;i<nsk;i++)if(!sk[i]->ende&&sk[i]->bis<=jetzt){sem_post(&sk[i]->an);sem_wait(&sk[i]->aus);}}
static W void* gbase(void){return (void*)GAME;} static W u32 gver(void){return 1794606036u;} static W void vlogl(const char*s){say("  PLUGIN| %s\n",s);} static W void dtext(const char*s,float x,float y,float z,u32 c,int a){static char v[300];if(strncmp(v,s,299)){snprintf(v,300,"%s",s);say("  BILD| %s\n",s);}}
static u64 nid,narg[32];static int nnarg;static u64 nres_[4];static struct{u64 id;int n;int z;}nst[400];static int nnst;static struct{u32 k;int v;}dek[64];static int ndek;
static W void ninit(u64 i){nid=i;nnarg=0;} static W void npush(u64 v){if(nnarg<32)narg[nnarg++]=v;} static u64*antwort(void);static W u64* ncall(void){int i=0;for(;i<nnst;i++)if(nst[i].id==nid)break;if(i==nnst&&nnst<400){nst[nnst].id=nid;nst[nnst++].n=nnarg;say("NATIV %016lx mit %d Werten\n",nid,nnarg);}nst[i].z++;return antwort();}
static W int rpm(void*h,void*a,void*b,u64 n,u64*g){memcpy(b,a,n);if(g)*g=n;return 1;}
static W int wpm(void*h,void*a,void*b,u64 n,u64*g){memcpy(a,b,n);if(g)*g=n;return 1;}
static W int memr(void*a,void*b,u64 n){memcpy(b,a,n);return 1;}
static W int spwn(u64 m,void*p,float h,u64*o){return 0;}
#define ERSATZ E(asinf,asinf_),E(atan2f,atan2f_),E(atanf,atanf_),E(remainderf,remf_),E(memchr,memchr_),E(strstr,strstr_),E(strcmp,strcmp_),E(atoi,atoi_),E(wcslen,wcslen_),E(_wcsnicmp,wcsnicmp_),E(lstrcmpiW,lstrcmpiW_),E(rand,rand_),E(malloc,malloc_),E(free,free_),E(realloc,realloc_),E(_aligned_malloc,amalloc_),E(_aligned_free,free_),\
E(_initterm,initterm_),E(_initterm_e,initterme_),E(_initialize_onexit_table,nichts),E(_register_onexit_function,nichts),E(_execute_onexit_table,nichts),E(abort,abort_),E(_exit,Exit_),E(__acrt_iob_func,iob),E(fwrite,fwrite_),E(fputc,fputc_),E(fflush,nichts),E(__stdio_common_vsprintf,vsprintf_),E(__stdio_common_vfprintf,vfprintf_),E(__stdio_common_vsscanf,vsscanf_),\
E(BCryptOpenAlgorithmProvider,BOpen_),E(BCryptCloseAlgorithmProvider,nichts),E(BCryptCreateHash,BCreate_),E(BCryptHashData,BData_),E(BCryptFinishHash,BFin_),E(BCryptDestroyHash,BDel_),E(GetFileAttributesExW,FAttrExW_),E(GetFileAttributesW,FAttrW_),E(FindFirstFileW,FFirstW_),E(FindNextFileW,FNextW_),E(FindClose,FClose_),E(DeleteFileW,DelW_),E(MoveFileExW,MoveW_),E(CopyFileW,nein),E(GetEnvironmentVariableW,nein),E(GetTickCount,Tick32_),E(GetUserDefaultUILanguage,Lang_),E(ReadProcessMemory,RPM_),E(WriteProcessMemory,WPM_),E(InitializeCriticalSection,InitCS_),E(TlsGetValue,FlsGetValue_),\
E(scriptRegister,sreg),E(scriptRegisterAdditionalThread,sreg),E(scriptUnregister,sunreg),E(scriptWait,swait),E(getGameBase,gbase),E(getGameVersion,gver),E(logLine,vlogl),E(drawText,dtext),E(nativeInit,ninit),E(nativePush64,npush),E(nativeCall,ncall),E(spawnPed,spwn),E(unloadHandlerRegister,nichts),E(memRead,memr),E(ReadProcessMemory,rpm),E(WriteProcessMemory,wpm),E(worldGetAll,nichts),E(outfitSave,nichts),E(outfitApply,nichts),E(outfitRelease,nichts)
