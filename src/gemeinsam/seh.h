// Windows-Fehlerbehandlung (__try/__except/__finally) fuer portierte Plugins.
// Unter VISE kommt sie sonst nie dran: dessen Schutz bricht beim ersten Fehler den ganzen Takt ab und legt das Plugin still.
// Zwei Schritte wie unter Windows: Absicherung suchen, dann aufraeumen und dort weiterlaufen. Tabellen liest PengVIn.
// Braucht vorher: W, u8/u32/u64, base, imgsize, say(). Nur waehrend seh_im>0, alles andere geht unveraendert weiter.
#include <errno.h>
#include <setjmp.h>
#include <signal.h>
#include <ucontext.h>
#include <sys/uio.h>
#include <sys/mman.h>
typedef struct{u64 ip,ib;void*fe;u64 fr,ziel;void*cx;u64 lh;void*hd,*hist;u32 si,f;}sehdc;
typedef struct{u32 code,fl;u64 rec,ad;u32 n,p;u64 inf[15];}sehrec;
typedef struct{u8 cx[1232];sehrec rec;u8*fp;u64 xs;int leer;}sehlage;
_Static_assert(sizeof(sehdc)==80&&sizeof(sehrec)==152,"Windows-Groessen");
#define SR(c,i) (*(u64*)((c)+0x78+8*(i)))
#define SIP(c) (*(u64*)((c)+0xf8))
#define SEHNI __attribute__((noinline,noipa))
static __thread int seh_im_,seh_nochmal;static __thread sehlage*seh_lage_;static __thread u64 seh_durch_,seh_nadr;static __thread jmp_buf*seh_rand_;
static W void*(*seh_look)(u64,u64*,void*);static W u64(*seh_virt)(u32,u64,u64,void*,u8*,void**,u64*,void*);
__attribute__((used,visibility("hidden"))) void*seh_pvunwind;static struct sigaction seh_vor[4];static const int seh_sig[4]={SIGSEGV,SIGBUS,SIGFPE,SIGILL};static int seh_an;static u32 seh_zahl,seh_verworfen;
SEHNI static int seh_rein(int n){int a=seh_im_;seh_im_=n;return a;}
SEHNI static jmp_buf* seh_rand(jmp_buf*n){jmp_buf*a=seh_rand_;seh_rand_=n;return a;}
SEHNI static void seh_setz(sehlage*l,u64 durch){seh_lage_=l;seh_durch_=durch;}
__attribute__((used,visibility("hidden"),noinline,noipa)) void* seh_offen(void){return seh_lage_;}
SEHNI static jmp_buf* seh_randda(void){return seh_rand_;}
// nur die Register, die ein Windows-Aufruf erhalten muss, dazu rax
__attribute__((visibility("hidden"),noreturn)) void seh_sprung(u8*cx);
__asm__(".text\n.hidden seh_sprung\n.globl seh_sprung\nseh_sprung:\nvzeroupper\nmovups 0x200(%rdi),%xmm6\nmovups 0x210(%rdi),%xmm7\nmovups 0x220(%rdi),%xmm8\nmovups 0x230(%rdi),%xmm9\nmovups 0x240(%rdi),%xmm10\nmovups 0x250(%rdi),%xmm11\nmovups 0x260(%rdi),%xmm12\nmovups 0x270(%rdi),%xmm13\nmovups 0x280(%rdi),%xmm14\nmovups 0x290(%rdi),%xmm15\n"
 "mov 0x90(%rdi),%rbx\nmov 0xa0(%rdi),%rbp\nmov 0xa8(%rdi),%rsi\nmov 0xd8(%rdi),%r12\nmov 0xe0(%rdi),%r13\nmov 0xe8(%rdi),%r14\nmov 0xf0(%rdi),%r15\nmov 0x78(%rdi),%rax\nmov 0x98(%rdi),%rcx\nmov 0xf8(%rdi),%rdx\nmov 0xb0(%rdi),%rdi\nmov %rcx,%rsp\njmp *%rdx\n");
// alles wie im Augenblick des Fehlers
__attribute__((visibility("hidden"),noreturn)) void seh_genau(u8*cx,u8*fp,u64 xs);
__asm__(".text\n.hidden seh_genau\n.globl seh_genau\nseh_genau:\ntest %rsi,%rsi\njz 3f\ntest %rdx,%rdx\njz 2f\nmov $-1,%eax\nmov $-1,%edx\nxrstor64 (%rsi)\njmp 3f\n2:\nfxrstor64 (%rsi)\n3:\n"
 "mov 0x98(%rdi),%rcx\nmov 0xf8(%rdi),%rdx\nmov %rdx,-8(%rcx)\nmov 0x44(%rdi),%edx\nmov %rdx,-16(%rcx)\nmov 0x78(%rdi),%rax\nmov 0x90(%rdi),%rbx\nmov 0xa0(%rdi),%rbp\nmov 0xa8(%rdi),%rsi\nmov 0xb8(%rdi),%r8\nmov 0xc0(%rdi),%r9\nmov 0xc8(%rdi),%r10\nmov 0xd0(%rdi),%r11\nmov 0xd8(%rdi),%r12\nmov 0xe0(%rdi),%r13\nmov 0xe8(%rdi),%r14\nmov 0xf0(%rdi),%r15\nmov 0x88(%rdi),%rdx\nlea -16(%rcx),%rsp\nmov 0x80(%rdi),%rcx\nmov 0xb0(%rdi),%rdi\npopfq\nret\n");
static int seh_unser(u64 ip){return ip-(u64)base<imgsize;}
static u64 seh_wort(u64 a){u64 v=0;struct iovec l={&v,8},r={(void*)a,8};return process_vm_readv(getpid(),&l,1,&r,1,0)==8?v:0;}
static int seh_lesbar(u64 a){u8 v;struct iovec l={&v,1},r={(void*)a,1};return process_vm_readv(getpid(),&l,1,&r,1,0)==1;}
// Einen Rahmen hoch. 0 = hier endet der Windows-Teil.
static int seh_hoch(u8*c,int art,int erster,int leer,u64*b,void**fe,void**hd,u64*est,u64*h){u64 ip=SIP(c);*b=0;*h=0;*est=0;*hd=0;*fe=erster&&leer?0:seh_look(ip,b,0);if(!*fe){if(!*b&&!(erster&&leer))return 0;u64 r=seh_wort(SR(c,4));if(!r)return 0;SIP(c)=r;SR(c,4)+=8;return 1;}*h=seh_virt(seh_unser(ip)?art:0,*b,ip,*fe,c,hd,est,0);if(!seh_unser(ip))*h=0;return 1;}
// Aufraeumen bis zum Zielrahmen (ziel=0: bis zum Rand des Windows-Teils). Liefert den Zustand am Ziel in cur.
static int seh_rollen(sehlage*L,u8*cur,u64 ziel,u64 tip,sehrec*r){static const int UNW=2,ZIEL=0x20;memcpy(cur,L->cx,1232);r->fl|=UNW;u8 w[1232] __attribute__((aligned(16)));for(int k=0;k<4096;k++){u64 ip=SIP(cur),b,est,h;void*fe,*hd;memcpy(w,cur,1232);if(!seh_hoch(w,2,!k,L->leer,&b,&fe,&hd,&est,&h))return !ziel;
  if(fe&&est==ziel&&ziel)r->fl|=ZIEL;if(h){sehdc d={ip,b,fe,est,tip,cur,h,hd,0,0,0};((W int(*)(void*,u64,void*,void*))h)(r,est,L->cx,&d);}if(fe&&ziel&&est==ziel)return 1;if(fe&&ziel&&est>ziel)return 0;if(!SIP(w))return !ziel;memcpy(cur,w,1232);}return 0;}
__attribute__((used,visibility("hidden"),noreturn,noinline)) void seh_ziel(u64 fr,u64 ip,sehrec*r,u64 ret){sehlage*L=seh_offen();static __thread u8 cur[1232] __attribute__((aligned(16)));u64 wo=SIP(L->cx);if(!r)r=&L->rec;int ok=seh_rollen(L,cur,fr,ip,r);
 if(!ok){say("Fehlerbehandlung: Zielrahmen %lx nicht erreicht, zuletzt %lx bei %lx",fr,SR(cur,4),SIP(cur));seh_setz(0,wo);seh_genau(L->cx,L->fp,L->xs);}
 u32 n=__atomic_add_fetch(&seh_zahl,1,5);if(n<=20||n%500==0)say("Fehler %x bei %s+%lx (Adresse %lx) wie unter Windows abgefangen, weiter bei +%lx (%u.)",L->rec.code,seh_unser(wo)?"":"Spiel",wo-(seh_unser(wo)?(u64)base:0x140000000ull),L->rec.inf[1],ip-(u64)base,n);
 SIP(cur)=ip;SR(cur,0)=ret;seh_setz(0,0);seh_sprung(cur);}
// Das Plugin ruft RtlUnwindEx: bei unserem Fehler wir, sonst (C++-Ausnahmen) unveraendert PengVIn
__attribute__((visibility("hidden"))) W void seh_unwindex(void*,void*,void*,void*,void*,void*);
__asm__(".text\n.hidden seh_unwindex\n.globl seh_unwindex\nseh_unwindex:\npush %rcx\npush %rdx\npush %r8\npush %r9\npush %rbp\nmov %rsp,%rbp\nsub $32,%rsp\nand $-16,%rsp\ncall seh_offen\nmov %rbp,%rsp\npop %rbp\npop %r9\npop %r8\npop %rdx\npop %rcx\ntest %rax,%rax\njnz 1f\nmov seh_pvunwind(%rip),%rax\njmp *%rax\n1:\nmov %rcx,%rdi\nmov %rdx,%rsi\nmov %r8,%rdx\nmov %r9,%rcx\nand $-16,%rsp\ncall seh_ziel\nud2\n");
static int seh_zuoft(void){static double t[6];static int i;struct timespec x;clock_gettime(CLOCK_MONOTONIC,&x);double j=x.tv_sec+x.tv_nsec*1e-9,a=t[i%6];t[i++%6]=j;return a>0&&j-a<10;}
__attribute__((used,noreturn)) static void seh_verteilen(sehlage*L){u8 w[1232] __attribute__((aligned(16)));memcpy(w,L->cx,1232);u64 wo=SIP(L->cx);
 for(int k=0;k<4096;k++){u64 ip=SIP(w),b,est,h;void*fe,*hd;if(!seh_hoch(w,1,!k,L->leer,&b,&fe,&hd,&est,&h))break;if(h){sehdc d={ip,b,fe,est,0,w,h,hd,0,0,0};if(((W int(*)(void*,u64,void*,void*))h)(&L->rec,est,L->cx,&d)==0){seh_setz(0,0);seh_genau(L->cx,L->fp,L->xs);}}if(!SIP(w))break;}
 // keine Absicherung in der Mod
 jmp_buf*rand=seh_randda();if(rand&&!seh_zuoft()){static __thread u8 cur[1232] __attribute__((aligned(16)));seh_rollen(L,cur,0,0,&L->rec);u32 n=__atomic_add_fetch(&seh_verworfen,1,5);say("Fehler %x bei %s+%lx (Adresse %lx): dieser Takt entfaellt, die Mod laeuft weiter (%u.)",L->rec.code,seh_unser(wo)?"":"Spiel",wo-(seh_unser(wo)?(u64)base:0x140000000ull),L->rec.inf[1],n);seh_setz(0,0);_longjmp(*rand,1);}
 seh_setz(0,wo);seh_genau(L->cx,L->fp,L->xs);}
static void seh_kontext(ucontext_t*u,u8*c){static const int von[16]={REG_RAX,REG_RCX,REG_RDX,REG_RBX,REG_RSP,REG_RBP,REG_RSI,REG_RDI,REG_R8,REG_R9,REG_R10,REG_R11,REG_R12,REG_R13,REG_R14,REG_R15};greg_t*g=u->uc_mcontext.gregs;memset(c,0,1232);for(int i=0;i<16;i++)SR(c,i)=g[von[i]];SIP(c)=g[REG_RIP];*(u32*)(c+0x30)=0x10000f;*(u32*)(c+0x44)=g[REG_EFL];*(u16*)(c+0x38)=g[REG_CSGSFS];*(u16*)(c+0x3a)=*(u16*)(c+0x3c)=*(u16*)(c+0x42)=0x2b;if(u->uc_mcontext.fpregs){memcpy(c+0x100,u->uc_mcontext.fpregs,512);*(u32*)(c+0x34)=*(u32*)(c+0x118);}}
static int seh_aussicht(const u8*c,int leer){u8 w[1232] __attribute__((aligned(16)));memcpy(w,c,1232);for(int k=0;k<512;k++){u64 b,est,h;void*fe,*hd;u64 ip=SIP(w);if(seh_unser(ip))return 1;if(!seh_hoch(w,0,!k,leer,&b,&fe,&hd,&est,&h)||!SIP(w))return 0;}return 0;}
SEHNI static int seh_nehmen(int s,siginfo_t*si,ucontext_t*u){greg_t*g=u->uc_mcontext.gregs;u64 rip=g[REG_RIP],rsp=g[REG_RSP],ad=(u64)si->si_addr;int seite=s==SIGSEGV&&g[REG_TRAPNO]==14;
 if(!seh_im_||seh_lage_)return 0;if(seh_durch_){int d=seh_durch_==rip;seh_durch_=0;if(d)return 0;}
 // Seite inzwischen da: einfach noch einmal
 if(seite&&!(g[REG_ERR]&0x12)&&seh_lesbar(ad)){if(seh_nadr!=ad){seh_nadr=ad;seh_nochmal=0;}if(seh_nochmal++<3)return 1;}
 u8 c[1232] __attribute__((aligned(16)));seh_kontext(u,c);int leer=seite&&(g[REG_ERR]&0x10)&&ad==rip;if(!seh_aussicht(c,leer))return 0;
 u8*fp=(u8*)u->uc_mcontext.fpregs;u64 n=0,xs=0;if(fp){u32 z=*(u32*)(fp+480);n=512;if(*(u32*)(fp+464)==0x46505853&&z>=576&&z<=65536){n=z;xs=1;}}
 u64 fa=(rsp-128-n)&~63ull,la=(fa-sizeof(sehlage))&~63ull;for(u64 q=rsp-64;q>la-40960;q-=4096)if(!seh_lesbar(q))return 0;if(!seh_lesbar(la-40960))return 0;
 sehlage*L=(void*)la;memcpy(L->cx,c,1232);if(n)memcpy((void*)fa,fp,n);L->fp=n?(u8*)fa:0;L->xs=xs;L->leer=leer;memset(&L->rec,0,sizeof L->rec);L->rec.ad=rip;
 if(s==SIGFPE)L->rec.code=si->si_code==FPE_INTDIV?0xc0000094:si->si_code==FPE_INTOVF?0xc0000095:si->si_code==FPE_FLTDIV?0xc000008e:si->si_code==FPE_FLTOVF?0xc0000091:si->si_code==FPE_FLTUND?0xc0000093:si->si_code==FPE_FLTRES?0xc000008f:0xc0000090;
 else{L->rec.code=s==SIGBUS?0xc0000006:0xc0000005;L->rec.n=2;L->rec.inf[0]=seite?(g[REG_ERR]&0x10?8:g[REG_ERR]&2?1:0):0;L->rec.inf[1]=seite||s==SIGBUS?ad:~0ull;}
 seh_lage_=L;g[REG_RSP]=la-8;g[REG_RDI]=la;g[REG_RIP]=(u64)seh_verteilen;g[REG_EFL]&=~0x500ll;return 1;}
static void seh_signal(int s,siginfo_t*si,void*v){ucontext_t*u=v;int e=errno;
 // Schreibwaechter und Konsolenbefehle gehoeren PengVIn: ohne Umweg weiter
 int w=si&&u&&(u->uc_mcontext.gregs[REG_ERR]&2)&&(s==SIGSEGV&&si->si_code==SEGV_ACCERR||s==SIGBUS&&si->si_code==BUS_ADRERR);
 if(si&&u&&si->si_code>0&&s!=SIGILL&&!w&&seh_nehmen(s,si,u)){errno=e;return;}errno=e;
 struct sigaction*a=0;for(int i=0;i<4;i++)if(seh_sig[i]==s)a=&seh_vor[i];if(a&&a->sa_flags&SA_SIGINFO&&a->sa_sigaction){a->sa_sigaction(s,si,v);return;}if(a&&a->sa_handler==SIG_IGN)return;if(a&&a->sa_handler!=SIG_DFL){a->sa_handler(s);return;}
 struct sigaction d={0};d.sa_handler=SIG_DFL;sigaction(s,&d,0);if(!si||si->si_code<=0)raise(s);}
// holen(name) liefert PengVIns Fassung einer Windows-Funktion
static void seh_start(void*(*holen)(const char*)){if(seh_an)return;seh_an=1;seh_look=holen("RtlLookupFunctionEntry");seh_virt=holen("RtlVirtualUnwind");if(!seh_pvunwind)seh_pvunwind=holen("RtlUnwindEx");if(!seh_look||!seh_virt||!seh_pvunwind){say("Fehlerbehandlung: PengVIn-Funktion fehlt, bleibt aus");return;}
 for(int i=0;i<3;i++){struct sigaction a={0};if(sigaction(seh_sig[i],0,&seh_vor[i]))continue;a.sa_sigaction=seh_signal;a.sa_mask=seh_vor[i].sa_mask;a.sa_flags=SA_SIGINFO|SA_ONSTACK|SA_NODEFER|seh_vor[i].sa_flags&SA_RESTART;sigaction(seh_sig[i],&a,0);}say("Fehlerbehandlung der Mod ist an");}
