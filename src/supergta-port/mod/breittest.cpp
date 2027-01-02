// Tonpfade: UTF-16 vom Plugin, Linux-Pfad in wchar_t an VISE. Gebaut mit --unresolved-symbols=ignore-all, pfadlinux hier nachgestellt
#include BREIT
#include <cstdio>
#include <cstring>
#include <cwchar>
static char gesehen[1024];
extern "C" void pfadlinux(const char*w,char*l){strcpy(gesehen,w);if(w[0]=='Z'&&w[1]==':')w+=2;int i=0;for(;w[i]&&i<1023;i++)l[i]=w[i]=='\\'?'/':w[i];l[i]=0;}
extern "C" int vh_seh(int){return 0;}
static int gut=1;static void soll(const char*n,bool ok){printf("%s %s\n",ok?"ok  ":"FEHL",n);gut&=ok;}
int main(){wchar_t o[1024];breit((const unsigned short*)u"Z:\\home\\J\u00f6rg \u20ac \U0001F3AE\\a.wav",o);soll("Umlaut, Euro, Spielsymbol im Pfad",!wcscmp(o,L"/home/J\u00f6rg \u20ac \U0001F3AE/a.wav"));
 breit((const unsigned short*)u"Z:\\home\\emre\\a.wav",o);soll("gewoehnlicher Pfad",!wcscmp(o,L"/home/emre/a.wav"));breit(nullptr,o);soll("kein Pfad",!*o);
 static unsigned short g[3000];for(int i=0;i<2999;i++)g[i]=0x20ac;struct{wchar_t a[1024],w[64];}s;wmemset(s.w,7,64);breit(g,s.a);bool h=1;for(auto x:s.w)h&=x==7;soll("viel zu langer Pfad schreibt nicht ueber den Rand",h&&wcslen(s.a)<1024);puts(gut?"alles bestanden":"NICHT BESTANDEN");return !gut;}
