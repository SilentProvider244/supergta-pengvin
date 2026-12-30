// Schalter "Police react": an (Standard) = alles wie im Original, Treffer zaehlen als deine und bringen Sterne.
// Aus = solange der Anzug bzw. die Kraefte an sind, bleibt die Fahndung bei 0. Danach gilt wieder die alte Obergrenze.
// Braucht vorher: H, say(), tasten.h (TU, tdeutsch, tdat).
static pengvin_config_id_t pcfg;static int pda,pkappe=-1;
static void polizei_melden(const char*en,const char*de,const char*ben,const char*bde){snprintf(tdat,640,"%.*s",(int)H->data_dir.len,(char*)H->data_dir.data);int d=tdeutsch();if(!H->config.register_bool)return;pcfg=H->config.register_bool(H->config.ctx,TU("police"),TU(d?de:en),TU(d?bde:ben),true,0,0);pda=1;}
static int pruf(uint64_t h,const uint64_t*a,int n,uint64_t*r){r[0]=r[1]=r[2]=r[3]=0;return h&&H->natives.invoke(h,a,n,r,4);}
static void polizei_takt(int an){int ruhe=an&&pda&&!H->config.get_bool(H->config.ctx,pcfg);if(!ruhe&&pkappe<0)return;
 if(!H->natives.resolve||!H->natives.invoke||H->natives.on_script_thread&&!H->natives.on_script_thread())return;
 static uint64_t ped,lies,setz,stufe,weg;static int da;if(!da){da=1;ped=H->natives.resolve(TU("PLAYER::PLAYER_PED_ID"));lies=H->natives.resolve(TU("PLAYER::GET_MAX_WANTED_LEVEL"));setz=H->natives.resolve(TU("PLAYER::SET_MAX_WANTED_LEVEL"));stufe=H->natives.resolve(TU("PLAYER::GET_PLAYER_WANTED_LEVEL"));weg=H->natives.resolve(TU("PLAYER::CLEAR_PLAYER_WANTED_LEVEL"));if(!ped||!lies||!setz||!stufe||!weg){da=-1;say("Police switch: a game function is missing, the switch does nothing");}}if(da<0)return;
 uint64_t r[4],p[4],a[2]={0};if(!pruf(lies,0,0,r))return;int m=(int)r[0];
 if(!ruhe){if(pkappe>0&&m==0){a[0]=pkappe;pruf(setz,a,1,r);}pkappe=-1;say("Police react again");return;}
 // Obergrenze 0 von einer anderen Mod (Never Wanted) gehoert ihr: nicht merken, spaeter nicht anheben
 if(m>0){if(pkappe<=0)say("Police stay calm, the limit was %d",m);pkappe=m>5?5:m;pruf(setz,a,1,r);}else if(pkappe<0)pkappe=0;
 if(pruf(ped,0,0,p)&&(p[0]||p[1])){a[0]=p[0];a[1]=p[1];if(pruf(stufe,a,2,r)&&(int)r[0]>0)pruf(weg,a,2,r);}}
