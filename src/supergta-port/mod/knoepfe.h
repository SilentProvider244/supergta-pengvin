// Einzelne Knoepfe fuer Kraefte: das Spiel darf auf denselben Knopf nicht auch noch reagieren (A sprinten, X springen, Y einsteigen).
// SuperGTA sperrt die Spielaktion nur, solange der erste Knopf einer Kombination gehalten wird. Andere Mods sehen den Knopf weiter.
// Ebenso die Tasten 1, 2, 3 und 5: das Original sperrt das Waffenrad nur im Flug, am Boden ging es beim Laser (1 halten) mit auf.
static volatile uint32_t kmaske;static uint8_t ktast[4];static int kan;static volatile double kwann;
static uint32_t kbits(void){static struct timespec alt;static uint32_t m;struct stat s;if(stat(tini,&s)||s.st_mtim.tv_sec==alt.tv_sec&&s.st_mtim.tv_nsec==alt.tv_nsec)return m;static const char*n[]={"pad_powers","pad_fly","pad_up","pad_down","pad_fast","pad_dive","pad_punch","pad_grab","pad_lock","pad_heat","pad_heat_next","pad_eyes","pad_vehicle","pad_freelook"};static char d[40000];if(tdatei(tini,d,sizeof d)<=0)return m;alt=s.st_mtim;uint32_t x=0;
 static const char*kt[]={"key_heat","key_heat_next","key_eyes","key_vehicle"};for(int i=0;i<4;i++){int l;char*q=tfinde(d,tkeys,kt[i],&l);char z=q&&l==1?*q&(*q>='a'?0xdf:0xff):0;ktast[i]=z>='0'&&z<='9'||z>='A'&&z<='Z'&&!strchr("WASD",z)?z:0;}
 for(int i=0;i<TN(n);i++){int l;char*q=tfinde(d,tpads,n[i],&l);if(q)for(int k=0;k<TN(tpn);k++)if(tpn[k].b&&(int)strlen(tpn[k].n)==l&&!strncasecmp(q,tpn[k].n,l))x|=tpn[k].b;}
 if(x!=m)say("Knoepfe, die waehrend der Kraefte nur SuperGTA gehoeren: %x",x);return m=x;}
static uint64_t kruf(uint64_t h,const uint64_t*a,int n,int*ok){uint64_t r[4]={0};if(!h||!H->natives.invoke(h,a,n,r,4)){*ok=0;return 0;}return r[0];}
static uint32_t kjoaat(const char*s){uint32_t h=0;for(;*s;s++){h+=(uint8_t)*s;h+=h<<10;h^=h>>6;}h+=h<<3;h^=h>>11;return h+(h<<15);}
static void knoepfe_takt(void){static uint64_t ped,dec,pau,tel,ste,fzg;static int r;kan=0;uint32_t b=kbits();if(!b&&!ktast[0]&&!ktast[1]&&!ktast[2]&&!ktast[3]||!H->natives.resolve||!H->natives.invoke||H->natives.on_script_thread&&!H->natives.on_script_thread()){kmaske=0;return;}
 if(!r++){ped=H->natives.resolve(TU("PLAYER::PLAYER_PED_ID"));dec=H->natives.resolve(TU("DECORATOR::DECOR_GET_INT"));pau=H->natives.resolve(TU("MISC::_GET_PAUSE_STATE_FLAGS"));tel=H->natives.resolve(TU("MOBILE::_IS_PED_MOBILE_PHONE_ACTIVE"));ste=H->natives.resolve(TU("PLAYER::IS_PLAYER_CONTROL_ON"));fzg=H->natives.resolve(TU("PED::IS_PED_IN_ANY_VEHICLE"));if(!ped||!dec||!pau||!tel||!ste||!fzg)say("Knopfsperre: ein Spielbefehl fehlt, bleibt aus");}
 int ok=1;uint64_t p[2]={0};if(!ped||!H->natives.invoke(ped,0,0,p,2)||!p[0]&&!p[1]){kmaske=0;return;}uint64_t a[5]={p[0],p[1],kjoaat("sm_flags"),0,0};
 int an=kruf(dec,a,3,&ok)&1;if(an){a[2]=kjoaat("sm_menu");an=!(kruf(dec,a,3,&ok)&1);}if(an)an=!kruf(pau,0,0,&ok);if(an)an=!(kruf(tel,a,2,&ok)&0xff);uint64_t sp[1]={0};if(an)an=!!(kruf(ste,sp,1,&ok)&0xff);a[2]=0;if(an)an=!(kruf(fzg,a,5,&ok)&0xff);
 kan=an&&ok;kwann=jetztS();uint32_t m=an&&ok?b:0;static int z;if(m!=kmaske&&z++<40)say("Knopfsperre %s",m?"an":"aus");kmaske=m;
 if(kan&&!(H->input.is_key_down&&H->input.is_key_down(9)))for(int i=0;i<4;i++)if(ktast[i]&&H->input_ext.block_key)H->input_ext.block_key(H->input_ext.ctx,ktast[i]);}
static uint32_t knoepfe_pad(uintptr_t u,uint32_t slot,bool da,pengvin_pad_t*p){uint32_t m=kmaske;if(!m||!da||slot||jetztS()-kwann>0.25)return 0;return m;}
