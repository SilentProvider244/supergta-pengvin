// ViceHook-Aufrufe der Windows-Plugins (Win64) auf VISEs Tabelle (SysV) umsetzen.
#include "dispatch.h"
#include <cstring>
#include <cstddef>
extern "C" { __attribute__((visibility("hidden"))) const vise_vh_dispatch_v1* VT=nullptr; }
#define W __attribute__((ms_abi))
#define X(ret,name,params,args) static W ret w_##name params { const auto*t=VT; if(t&&t->size>=offsetof(vise_vh_dispatch_v1,name)+8&&t->name) return t->name args; return static_cast<ret>(0); }
VISE_VH_DISPATCH_V1(X)
#undef X
#define X(ret,name,params,args) {#name,(void*)&w_##name},
static const struct{const char*n;void*f;}tab[]={VISE_VH_DISPATCH_V1(X)};
#undef X
#define H extern "C" __attribute__((visibility("hidden")))
static void*eigene(const char*n);
H void* vh_suche(const char*n){if(void*e=eigene(n))return e;for(auto&t:tab)if(!strcmp(t.n,n))return t.f;return nullptr;}
H int vh_bind(const vise_vh_dispatch_v1*t){VT=t;return 1;}
// Skripte und Tastenrueckrufe: je ein fester Platz, der die Windows-Funktion ruft
H int vh_seh(int);struct drin{int a;drin():a(vh_seh(1)){}~drin(){vh_seh(a);}};struct draus{int a;draus():a(vh_seh(0)){}~draus(){vh_seh(a);}};
typedef void (__attribute__((ms_abi)) *wskript)(void);
static wskript skripte[12]; static int nsk; static HMODULE modul;
template<int I> static void lauf(){drin s;skripte[I]();}
static void(*const laeufe[12])()={lauf<0>,lauf<1>,lauf<2>,lauf<3>,lauf<4>,lauf<5>,lauf<6>,lauf<7>,lauf<8>,lauf<9>,lauf<10>,lauf<11>};
H void vh_modul(void*m){modul=m;}
static int platz(void*f){for(int i=0;i<nsk;i++)if((void*)skripte[i]==f)return i;if(nsk==12)return -1;skripte[nsk]=(wskript)f;return nsk++;}
H W void vh_skript(void*,void*f){int i=platz(f);if(i>=0)VT->scriptRegister(modul,laeufe[i]);}
H W void vh_skript2(void*,void*f){int i=platz(f);if(i>=0)VT->scriptRegisterAdditionalThread(modul,laeufe[i]);}
H W void vh_abmelden(void*){VT->scriptUnregister(modul);}
typedef void (__attribute__((ms_abi)) *wtaste)(DWORD,WORD,BYTE,BOOL,BOOL,BOOL,BOOL);
static wtaste tasten_[4];
template<int I> static void taste(DWORD k,WORD r,BYTE s,BOOL a,BOOL b,BOOL c,BOOL d){if(auto f=tasten_[I]){drin q;f(k,r,s,a,b,c,d);}}
static const KeyboardHandler thand[4]={taste<0>,taste<1>,taste<2>,taste<3>};
H W void vh_taste(void*f){for(int i=0;i<4;i++)if(!tasten_[i]||(void*)tasten_[i]==f){tasten_[i]=(wtaste)f;VT->keyboardHandlerRegister(thand[i]);return;}}
H W void vh_tasteweg(void*f){for(int i=0;i<4;i++)if((void*)tasten_[i]==f){VT->keyboardHandlerUnregister(thand[i]);tasten_[i]=nullptr;}}
H void pfadlinux(const char*win,char*linux_);
H W int vh_textur(const char*p){char b[1024];pfadlinux(p,b);return VT->createTexture(b);}
// Pfad aus UTF-16 als Linux-Pfad. wchar_t ist hier 32 Bit breit, ein Zeichen je Stelle. o fasst 1024 Zeichen, b hat hoechstens 1023 Bytes
static void breit(const unsigned short*s,wchar_t*o){char a[1024],b[1024];int k=0;while(s&&*s&&k<1019){unsigned c=*s++;if(c>>10==0x36&&*s>>10==0x37)c=0x10000+((c&1023)<<10|(*s++&1023));if(c<128)a[k++]=(char)c;else if(c<2048){a[k++]=(char)(0xc0|c>>6);a[k++]=(char)(0x80|(c&63));}else if(c<65536){a[k++]=(char)(0xe0|c>>12);a[k++]=(char)(0x80|(c>>6&63));a[k++]=(char)(0x80|(c&63));}else{a[k++]=(char)(0xf0|c>>18);a[k++]=(char)(0x80|(c>>12&63));a[k++]=(char)(0x80|(c>>6&63));a[k++]=(char)(0x80|(c&63));}}a[k]=0;
 pfadlinux(a,b);const unsigned char*q=(const unsigned char*)b;k=0;while(*q){unsigned c=*q++;int z=c>=0xf0?3:c>=0xe0?2:c>=0xc0?1:0;if(z){c&=0x3f>>z;while(z--&&(*q&0xc0)==0x80)c=c<<6|(*q++&63);}o[k++]=(wchar_t)c;}o[k]=0;}
H W int vh_ton(const unsigned short*p,float v,BOOL l){wchar_t b[1024];breit(p,b);return VT->audioPlay(b,v,l);}
H W int vh_tonort(const unsigned short*p,Vector3 o,float r,float v,BOOL l){wchar_t b[1024];breit(p,b);return VT->audioPlayAt(b,o,r,v,l);}
H void vh_warten(unsigned ms){draus s;VT->scriptWait(ms);}static W void warten(DWORD ms){vh_warten(ms);}
H int vh_lesen(const void*a,void*b,size_t n){return VT->memRead(a,b,n);}
// Weitere Rueckrufe: VISE ruft Linux-Funktionen, das Plugin gibt Windows-Funktionen. Je ein fester Platz dazwischen.
#include <utility>
typedef W void (*wmeld)(const char*,const char*,void*);typedef W void (*wzeile)(int,void*);typedef W void (*wleer)(void);
struct mplatz{wmeld f;void*c;int id;};struct zplatz{wzeile f;void*c;int id;};
static mplatz mp[256];static zplatz zp[64],ep[64];static wleer up[8];static int schloss;
struct sperre{sperre(){while(__atomic_exchange_n(&schloss,1,__ATOMIC_ACQUIRE))__builtin_ia32_pause();}~sperre(){__atomic_store_n(&schloss,0,__ATOMIC_RELEASE);}};
template<int I> static void mruf(const char*n,const char*j,void*){mplatz p=mp[I];if(p.f){drin s;p.f(n,j,p.c);}}
template<int I> static void zruf(int id,void*){zplatz p=zp[I];if(p.f){drin s;p.f(id,p.c);}}
template<int I> static void eruf(int id,void*){zplatz p=ep[I];if(p.f){drin s;p.f(id,p.c);}}
template<int I> static void uruf(){if(up[I])up[I]();}
template<class T,int N> struct feld{T f[N];};
template<int...I> static constexpr feld<VhEventHandler,sizeof...(I)> mf(std::integer_sequence<int,I...>){return {{mruf<I>...}};}
template<int...I> static constexpr feld<VhPauseRowFn,sizeof...(I)> zf(std::integer_sequence<int,I...>){return {{zruf<I>...}};}
template<int...I> static constexpr feld<VhSettingsRowFn,sizeof...(I)> ef(std::integer_sequence<int,I...>){return {{eruf<I>...}};}
static constexpr auto mt=mf(std::make_integer_sequence<int,256>{});static constexpr auto zt=zf(std::make_integer_sequence<int,64>{});static constexpr auto et=ef(std::make_integer_sequence<int,64>{});
static void(*const ut[8])()={uruf<0>,uruf<1>,uruf<2>,uruf<3>,uruf<4>,uruf<5>,uruf<6>,uruf<7>};
#define DA(n) (VT&&VT->size>=offsetof(vise_vh_dispatch_v1,n)+8&&VT->n)
static W int m_an(void*,const char*n,wmeld f,void*c){if(!f||!DA(eventSubscribe))return 0;sperre s;for(int i=0;i<256;i++)if(!mp[i].f){mp[i]={f,c,0};int id=VT->eventSubscribe(modul,n,mt.f[i],nullptr);if(id)mp[i].id=id;else mp[i]={};return id;}return 0;}
static W BOOL m_aus(int id){if(!id||!DA(eventUnsubscribe))return 0;BOOL r=VT->eventUnsubscribe(id);sperre s;for(auto&p:mp)if(p.id==id)p={};return r;}
static W int z_an(const char*l,const char*t,wzeile f,void*c){if(!DA(pauseRowAdd))return 0;if(!f)return VT->pauseRowAdd(l,t,nullptr,c);sperre s;for(int i=0;i<64;i++)if(!zp[i].f){zp[i]={f,c,0};int id=VT->pauseRowAdd(l,t,zt.f[i],nullptr);if(id>0)zp[i].id=id;else zp[i]={};return id;}return 0;}
static W BOOL z_aus(int id){if(!DA(pauseRowRemove))return 0;BOOL r=VT->pauseRowRemove(id);if(id){sperre s;for(auto&p:zp)if(p.id==id)p={};}return r;}
static W int e_an(int a,const char*l,wzeile f,void*c){if(!DA(settingsRowAdd))return 0;if(!f)return VT->settingsRowAdd(a,l,nullptr,c);sperre s;for(int i=0;i<64;i++)if(!ep[i].f){ep[i]={f,c,0};int id=VT->settingsRowAdd(a,l,et.f[i],nullptr);if(id>0)ep[i].id=id;else ep[i]={};return id;}return 0;}
static W BOOL e_aus(int id){if(!DA(settingsRowRemove))return 0;BOOL r=VT->settingsRowRemove(id);if(id){sperre s;for(auto&p:ep)if(p.id==id)p={};}return r;}
static W void u_an(void*,wleer f){if(!f||!DA(unloadHandlerRegister))return;sperre s;for(int i=0;i<8;i++){if(up[i]==f)return;if(!up[i]){up[i]=f;VT->unloadHandlerRegister(modul,ut[i]);return;}}}
static W uint32_t r_an(const char*i,const char*n,const unsigned short*o){if(!DA(radioStationAdd))return 0;wchar_t b[1024];breit(o,b);return VT->radioStationAdd(i,n,o?b:nullptr);}
// Rueckrufe, die SuperGTA nicht benutzt: lieber nicht vorhanden als falsch gerufen
static W int nichts(void){return 0;}
// PengVIns Anzeigeschrift hat nur ASCII und wenige Zeichen dazu, der Rest kaeme als Fragezeichen. Umlaute, Akzente und Pfeile umschreiben.
static const struct{unsigned c;const char*t;}ersatz[]={{0xa0," "},{0xa1,"!"},{0xab,"\""},{0xbb,"\""},{0xbf,""},{0xc0,"A"},{0xc1,"A"},{0xc2,"A"},{0xc3,"A"},{0xc4,"Ae"},{0xc5,"A"},{0xc6,"AE"},{0xc7,"C"},{0xc8,"E"},{0xc9,"E"},{0xca,"E"},{0xcb,"E"},{0xcc,"I"},{0xcd,"I"},{0xce,"I"},{0xcf,"I"},{0xd1,"N"},{0xd2,"O"},{0xd3,"O"},{0xd4,"O"},{0xd5,"O"},{0xd6,"Oe"},{0xd8,"O"},{0xd9,"U"},{0xda,"U"},{0xdb,"U"},{0xdc,"Ue"},{0xdd,"Y"},{0xdf,"ss"},{0xe0,"a"},{0xe1,"a"},{0xe2,"a"},{0xe3,"a"},{0xe4,"ae"},{0xe5,"a"},{0xe6,"ae"},{0xe7,"c"},{0xe8,"e"},{0xe9,"e"},{0xea,"e"},{0xeb,"e"},{0xec,"i"},{0xed,"i"},{0xee,"i"},{0xef,"i"},{0xf1,"n"},{0xf2,"o"},{0xf3,"o"},{0xf4,"o"},{0xf5,"o"},{0xf6,"oe"},{0xf8,"o"},{0xf9,"u"},{0xfa,"u"},{0xfb,"u"},{0xfc,"ue"},{0xfd,"y"},{0xff,"y"},{0x100,"A"},{0x101,"a"},{0x102,"A"},{0x103,"a"},{0x104,"A"},{0x105,"a"},{0x106,"C"},{0x107,"c"},{0x108,"C"},{0x109,"c"},{0x10a,"C"},{0x10b,"c"},{0x10c,"C"},{0x10d,"c"},{0x10e,"D"},{0x10f,"d"},{0x110,"D"},{0x111,"d"},{0x112,"E"},{0x113,"e"},{0x114,"E"},{0x115,"e"},{0x116,"E"},{0x117,"e"},{0x118,"E"},{0x119,"e"},{0x11a,"E"},{0x11b,"e"},{0x11c,"G"},{0x11d,"g"},{0x11e,"G"},{0x11f,"g"},{0x120,"G"},{0x121,"g"},{0x122,"G"},{0x123,"g"},{0x124,"H"},{0x125,"h"},{0x128,"I"},{0x129,"i"},{0x12a,"I"},{0x12b,"i"},{0x12c,"I"},{0x12d,"i"},{0x12e,"I"},{0x12f,"i"},{0x130,"I"},{0x131,"i"},{0x134,"J"},{0x135,"j"},{0x136,"K"},{0x137,"k"},{0x139,"L"},{0x13a,"l"},{0x13b,"L"},{0x13c,"l"},{0x13d,"L"},{0x13e,"l"},{0x141,"L"},{0x142,"l"},{0x143,"N"},{0x144,"n"},{0x145,"N"},{0x146,"n"},{0x147,"N"},{0x148,"n"},{0x14c,"O"},{0x14d,"o"},{0x14e,"O"},{0x14f,"o"},{0x150,"O"},{0x151,"o"},{0x152,"OE"},{0x153,"oe"},{0x154,"R"},{0x155,"r"},{0x156,"R"},{0x157,"r"},{0x158,"R"},{0x159,"r"},{0x15a,"S"},{0x15b,"s"},{0x15c,"S"},{0x15d,"s"},{0x15e,"S"},{0x15f,"s"},{0x160,"S"},{0x161,"s"},{0x162,"T"},{0x163,"t"},{0x164,"T"},{0x165,"t"},{0x168,"U"},{0x169,"u"},{0x16a,"U"},{0x16b,"u"},{0x16c,"U"},{0x16d,"u"},{0x16e,"U"},{0x16f,"u"},{0x170,"U"},{0x171,"u"},{0x172,"U"},{0x173,"u"},{0x174,"W"},{0x175,"w"},{0x176,"Y"},{0x177,"y"},{0x178,"Y"},{0x179,"Z"},{0x17a,"z"},{0x17b,"Z"},{0x17c,"z"},{0x17d,"Z"},{0x17e,"z"},{0x218,"S"},{0x219,"s"},{0x21a,"T"},{0x21b,"t"},{0x2009," "},{0x2014,"\xe2\x80\x93"},{0x2018,"'"},{0x2019,"'"},{0x201a,","},{0x201c,"\""},{0x201d,"\""},{0x201e,"\""},{0x2022,"\xc2\xb7"},{0x2026,"..."},{0x202f," "},{0x2039,"<"},{0x203a,">"},{0x2190,"<"},{0x2191,"^"},{0x2192,">"},{0x2193,"v"},{0x21b5,"Enter"},{0x2212,"-"},{0x232b,"Back"},{0x23ce,"Enter"},{0x25b2,"^"},{0x25b6,">"},{0x25b8,">"},{0x25ba,">"},{0x25bc,"v"},{0x25c0,"<"},{0x25c2,"<"},{0x25c4,"<"},{0x2713,"x"},{0x276e,"<"},{0x276f,">"}};
H const char*vh_text(const char*s,char*o,int n){if(!s)return s;const unsigned char*p=(const unsigned char*)s;while(*p&&*p<128)p++;if(!*p)return s;p=(const unsigned char*)s;int k=0;while(*p&&k<n-8){if(*p<128){o[k++]=*p++;continue;}int z=*p>=0xf0?3:*p>=0xe0?2:*p>=0xc0?1:0,l=1;unsigned c=*p&(0x3f>>z);while(l<=z&&(p[l]&0xc0)==0x80)c=c<<6|(p[l++]&63);const char*t=nullptr;for(auto&e:ersatz)if(e.c==c)t=e.t;if(t){int gr=t[0]>='A'&&t[0]<='Z'&&t[1]>='a'&&((k&&o[k-1]>='A'&&o[k-1]<='Z')||(p[l]>='A'&&p[l]<='Z'));while(*t){o[k++]=gr&&*t>='a'?*t-32:*t;t++;}}else for(int i=0;i<l;i++)o[k++]=p[i];p+=l;}o[k]=0;return o;}
#define T char tb[2048];s=vh_text(s,tb,sizeof tb)
static W void t_z(const char*s,float x,float y,float g,uint32_t f,int a){if(!VT||!VT->drawText)return;T;VT->drawText(s,x,y,g,f,a);}
static W void t_zf(const char*s,float x,float y,float g,uint32_t f,int a,int i){if(!VT||VT->size<offsetof(vise_vh_dispatch_v1,drawTextFont)+8||!VT->drawTextFont)return;T;VT->drawTextFont(s,x,y,g,f,a,i);}
static W float t_b(const char*s,float g){if(!VT||VT->size<offsetof(vise_vh_dispatch_v1,getTextWidth)+8||!VT->getTextWidth)return 0;T;return VT->getTextWidth(s,g);}
static W float t_bf(const char*s,float g,int i){if(!VT||VT->size<offsetof(vise_vh_dispatch_v1,getTextWidthFont)+8||!VT->getTextWidthFont)return 0;T;return VT->getTextWidthFont(s,g,i);}
static W void t_zs(const char*s,float x,float y,float w,float h,int st){if(!VT||VT->size<offsetof(vise_vh_dispatch_v1,drawTextStyled)+8||!VT->drawTextStyled)return;T;VT->drawTextStyled(s,x,y,w,h,st);}
#undef T
static const struct{const char*n;void*f;}eig[]={{"scriptWait",(void*)warten},{"drawText",(void*)t_z},{"drawTextFont",(void*)t_zf},{"getTextWidth",(void*)t_b},{"getTextWidthFont",(void*)t_bf},{"drawTextStyled",(void*)t_zs},{"scriptRegister",(void*)vh_skript},{"scriptRegisterAdditionalThread",(void*)vh_skript2},{"scriptUnregister",(void*)vh_abmelden},{"keyboardHandlerRegister",(void*)vh_taste},{"keyboardHandlerUnregister",(void*)vh_tasteweg},{"createTexture",(void*)vh_textur},{"audioPlay",(void*)vh_ton},{"audioPlayAt",(void*)vh_tonort},
 {"eventSubscribe",(void*)m_an},{"eventUnsubscribe",(void*)m_aus},{"pauseRowAdd",(void*)z_an},{"pauseRowRemove",(void*)z_aus},{"settingsRowAdd",(void*)e_an},{"settingsRowRemove",(void*)e_aus},{"unloadHandlerRegister",(void*)u_an},{"radioStationAdd",(void*)r_an},{"nativeWatch",(void*)nichts},{"presentRegister",(void*)nichts},{"gameFn",(void*)nichts}};
static void*eigene(const char*n){for(auto&e:eig)if(!strcmp(e.n,n))return e.f;return nullptr;}
