// Kleine Direct3D-12-Schicht auf Vulkan, nur mit dem, was das Plugin benutzt. Wird von lader.c eingebunden.
#include <vulkan/vulkan.h>
#define VKF(X) X(CreateBuffer) X(DestroyBuffer) X(CreateBufferView) X(CreateImage) X(CreateImageView) X(AllocateMemory) X(BindBufferMemory) X(BindImageMemory) X(MapMemory) X(GetBufferMemoryRequirements) X(GetImageMemoryRequirements) \
 X(CreateSampler) X(CreateDescriptorSetLayout) X(CreatePipelineLayout) X(CreateDescriptorPool) X(ResetDescriptorPool) X(AllocateDescriptorSets) X(UpdateDescriptorSets) X(CreateShaderModule) X(CreateGraphicsPipelines) X(CreateComputePipelines) \
 X(CmdPipelineBarrier) X(CmdBeginRendering) X(CmdEndRendering) X(CmdBindPipeline) X(CmdBindDescriptorSets) X(CmdBindVertexBuffers) X(CmdBindIndexBuffer) X(CmdSetViewport) X(CmdSetScissor) X(CmdSetPrimitiveTopology) X(CmdDraw) X(CmdDrawIndexed) X(CmdDispatch) \
 X(CmdCopyBuffer) X(CmdCopyImage) X(CmdCopyImageToBuffer) X(CmdCopyBufferToImage) X(CmdClearColorImage) X(CmdClearDepthStencilImage) X(CmdBlitImage) X(CmdFillBuffer) X(DestroyImage) X(DestroyImageView) X(FreeMemory) X(CmdPushConstants) X(CmdDispatchIndirect)
#define X(n) static PFN_vk##n vk_##n;
VKF(X)
#undef X
static VkDevice G; static VkPhysicalDeviceMemoryProperties gmem; static const char*spvdir="/spiel/spv"; static int gfehler;
#define VK(e) do{VkResult r_=(e);if(r_){gfehler++;say("[grafik] %s -> %d (Zeile %d)\n",#e,r_,__LINE__);}}while(0)
enum{oDEV=1,oRES,oHEAP,oROOT,oPSO,oLIST,oALLOC,oFENCE,oQUEUE,oKETTE,oN};
typedef struct obj{void**vt;int kind,ref;}obj;
typedef struct{u32 dim,pad;u64 align,w;u32 h;u16 arr,mips;u32 fmt,smp,qual,layout,flags;}rdesc; // 56 Bytes
typedef struct{obj o;rdesc d;VkBuffer buf;VkImage img;VkDeviceMemory mem;u8*map;u64 va,size;VkFormat vf;int depth,fremd;VkImageView vs[96];u32 vk_[96];int nv;struct{u64 off,sz;VkBufferView v;}bv[64];int nbv;}res;
typedef struct{int kind;res*r;VkImageView v;u32 fmt,mip,mips;u64 pad[3];}desc; // 1 SRV 2 UAV 3 RTV 4 DSV
typedef struct{obj o;desc*d;u32 n,type;}heap;
typedef struct{int type;u32 reg,cnt;struct{int t;u32 n,reg,off;}rg[8];int nr;}rparam;
typedef struct{obj o;rparam p[16];int np;VkDescriptorSetLayout dsl;VkPipelineLayout pl;struct{int b,t;}bind[64];int nb;}root;
typedef struct{obj o;root*rs;int comp;VkShaderModule vs,ps,cs;u8 raw[656];struct{u32 loc;VkFormat f;u32 slot,off,rate;}in[16];int nin;struct{u32 key[3];VkPipeline p;}var[8];int nvar;}pso;
typedef struct{obj o;VkCommandBuffer cmd;pso*ps;root*rg,*rc;u64 ag[16],ac[16];u32 cg[16][64],cc[16][64];desc*rt[8];desc*ds;int nrt,in;u32 topo;u32 stride[16];VkViewport vp;VkRect2D sc;int zeich,disp;}list_;
typedef struct{obj o;u64 v;}fence_;
static res*allr[512];static int nres; static u64 nextva=0x200000000000ull;
static VkFormat dxf(u32 f,int depth){switch(f){case 2:return 109;case 6:return 106;case 9:case 10:return 97;case 13:return 92;case 16:return 103;case 24:return 64;case 26:return 122;case 27:case 28:return 37;case 29:return 43;case 30:return 41;case 33:case 34:return 83;case 39:return depth?126:100;case 19:case 20:return 130;case 40:return 126;case 41:return 100;case 42:return 98;case 54:return 76;case 56:return 70;case 57:return 74;case 61:return 9;case 67:return 123;case 87:return 44;case 91:return 50;case 0:return 0;}say("[grafik] unbekanntes Format %u\n",f);return 0;}
static u32 memtyp(u32 bits,u32 want){for(int run=0;run<2;run++)for(u32 i=0;i<gmem.memoryTypeCount;i++)if(bits>>i&1&&(gmem.memoryTypes[i].propertyFlags&want)==want&&(run||!(gmem.memoryTypes[i].propertyFlags&0xc0)))return i;return 0;}
// ---- neue Bilder muessen einmal nach GENERAL
static int hudzieh;static res*neu[64];static int nneu; static res*null_t,*null_u;
static void bar(VkCommandBuffer c){VkMemoryBarrier m={VK_STRUCTURE_TYPE_MEMORY_BARRIER,0,0x10000,0x18000};vk_CmdPipelineBarrier(c,0x10000,0x10000,0,1,&m,0,0,0,0);}
static void bereit(VkCommandBuffer c){for(int i=0;i<nneu;i++){VkImageMemoryBarrier b={VK_STRUCTURE_TYPE_IMAGE_MEMORY_BARRIER,0,0,0x18000,0,VK_IMAGE_LAYOUT_GENERAL,~0u,~0u,neu[i]->img,{neu[i]->vf==130?6:neu[i]->depth?2:1,0,~0u,0,~0u}};vk_CmdPipelineBarrier(c,0x10000,0x10000,0,0,0,0,0,1,&b);
  if(!neu[i]->depth){VkClearColorValue z={0};VkImageSubresourceRange r={1,0,~0u,0,~0u};vk_CmdClearColorImage(c,neu[i]->img,1,&z,1,&r);}}if(nneu)bar(c);nneu=0;}
static void**vt[oN];
static res* mkres(const rdesc*d,u32 heap){res*r=calloc(1,sizeof*r);r->o=(obj){vt[oRES],oRES,1};r->d=*d;VkMemoryRequirements q;VkMemoryAllocateInfo ai={VK_STRUCTURE_TYPE_MEMORY_ALLOCATE_INFO};
 if(d->dim==1){VkBufferCreateInfo b={VK_STRUCTURE_TYPE_BUFFER_CREATE_INFO,0,0,d->w,0x1ff};VK(vk_CreateBuffer(G,&b,0,&r->buf));vk_GetBufferMemoryRequirements(G,r->buf,&q);ai.allocationSize=q.size;ai.memoryTypeIndex=memtyp(q.memoryTypeBits,heap==1?1:heap==3?0xe:6);VK(vk_AllocateMemory(G,&ai,0,&r->mem));VK(vk_BindBufferMemory(G,r->buf,r->mem,0));
  if(heap!=1)VK(vk_MapMemory(G,r->mem,0,~0ull,0,(void**)&r->map));r->size=d->w;r->va=nextva;nextva+=(d->w+0x1ffff)&~0xffffull;}
 else{r->depth=(d->flags&2)!=0;r->vf=dxf(d->fmt,r->depth);u32 us=3|4|((d->flags&1)?16:0)|(r->depth?32:0)|((d->flags&4)?8:0);u32 m=d->mips;if(!m){m=1;for(u32 k=d->w>d->h?d->w:d->h;k>1;k>>=1)m++;r->d.mips=m;}
  VkImageCreateInfo c={VK_STRUCTURE_TYPE_IMAGE_CREATE_INFO,0,(d->flags&4)&&!r->depth?8:0,VK_IMAGE_TYPE_2D,r->vf,{d->w,d->h,1},m,d->arr,1,VK_IMAGE_TILING_OPTIMAL,us};VK(vk_CreateImage(G,&c,0,&r->img));vk_GetImageMemoryRequirements(G,r->img,&q);ai.allocationSize=q.size;ai.memoryTypeIndex=memtyp(q.memoryTypeBits,1);VK(vk_AllocateMemory(G,&ai,0,&r->mem));VK(vk_BindImageMemory(G,r->img,r->mem,0));if(nneu<64)neu[nneu++]=r;}
 if(nres<512)allr[nres++]=r;return r;}
static VkImageView view(res*r,u32 fmt,u32 mip,u32 mips,int nur1){if(mips>r->d.mips-mip)mips=r->d.mips-mip;if(nur1)mips=1;VkFormat f=r->fremd||r->depth?r->vf:fmt?dxf(fmt,0):r->vf;u32 k=f|mip<<16|mips<<24;for(int i=0;i<r->nv;i++)if(r->vk_[i]==k)return r->vs[i];
 VkImageViewCreateInfo v={VK_STRUCTURE_TYPE_IMAGE_VIEW_CREATE_INFO,0,0,r->img,VK_IMAGE_VIEW_TYPE_2D,f,{0},{r->depth?2:1,mip,mips,0,1}};VkImageView o=0;VK(vk_CreateImageView(G,&v,0,&o));if(r->nv<96){r->vk_[r->nv]=k;r->vs[r->nv++]=o;}return o;}
static res* find(u64 va,u64*off){for(int i=0;i<nres;i++)if(allr[i]&&allr[i]->buf&&va>=allr[i]->va&&va<allr[i]->va+allr[i]->size){*off=va-allr[i]->va;return allr[i];}say("[grafik] Adresse %lx unbekannt\n",va);gfehler++;return 0;}
static VkBufferView texel(res*r,u64 off,u64 sz){for(int i=0;i<r->nbv;i++)if(r->bv[i].off==off&&r->bv[i].sz==sz)return r->bv[i].v;VkBufferViewCreateInfo b={VK_STRUCTURE_TYPE_BUFFER_VIEW_CREATE_INFO,0,0,r->buf,VK_FORMAT_R32_UINT,off,sz};VkBufferView v=0;VK(vk_CreateBufferView(G,&b,0,&v));if(r->nbv<64){r->bv[r->nbv].off=off;r->bv[r->nbv].sz=sz;r->bv[r->nbv++].v=v;}return v;}
// ---- Ring je Bild: Deskriptoren und Wurzelwerte
#define RING 8
static VkDescriptorPool pool[RING];static res*konst[RING];static u32 kpos;static int ring;
static VkDescriptorSet binden(root*rs,u64*arg,u32(*c32)[64]){VkDescriptorSet s=0;VkDescriptorSetAllocateInfo ai={VK_STRUCTURE_TYPE_DESCRIPTOR_SET_ALLOCATE_INFO,0,pool[ring],1,&rs->dsl};VK(vk_AllocateDescriptorSets(G,&ai,&s));if(!s)return 0;
 static VkWriteDescriptorSet w[64];static VkDescriptorImageInfo ii[64];static VkDescriptorBufferInfo bi[64];static VkBufferView bv[64];int n=0;
 #define WR(b,t) w[n]=(VkWriteDescriptorSet){VK_STRUCTURE_TYPE_WRITE_DESCRIPTOR_SET,0,s,b,0,1,t,&ii[n],&bi[n],&bv[n]};n++
 for(int i=0;i<rs->np;i++){rparam*p=&rs->p[i];u64 o=0;res*r;
  if(p->type==1){memcpy(konst[ring]->map+kpos,c32[i],256);bi[n]=(VkDescriptorBufferInfo){konst[ring]->buf,kpos,256};kpos=(kpos+256)%(konst[ring]->size-256);WR(p->reg,6);}
  else if(p->type==2){r=arg[i]?find(arg[i],&o):0;if(r){u64 z=r->size-o;bi[n]=(VkDescriptorBufferInfo){r->buf,o,z>65536?65536:z};}else bi[n]=(VkDescriptorBufferInfo){konst[ring]->buf,0,256};WR(p->reg,6);}
  else if(p->type==3||p->type==4){r=arg[i]?find(arg[i],&o):0;bv[n]=r?texel(r,o,VK_WHOLE_SIZE):texel(konst[ring],0,256);WR((p->type==3?16:48)+p->reg,p->type==3?4:5);}
  else if(p->type==0){desc*d=(desc*)arg[i];for(int g=0;g<p->nr;g++)for(u32 k=0;k<p->rg[g].n;k++){desc*e=d?&d[p->rg[g].off+k]:0;int uav=p->rg[g].t==1;VkImageView v=e&&e->kind==(uav?2:1)&&e->r?e->v:0;if(!v)v=view(uav?null_u:null_t,0,0,1,uav);ii[n]=(VkDescriptorImageInfo){0,v,VK_IMAGE_LAYOUT_GENERAL};WR((uav?48:16)+p->rg[g].reg+k,uav?3:2);}}}
 vk_UpdateDescriptorSets(G,n,w,0,0);return s;}
// ---- gemeinsame Methoden
static W long QI_(obj*o,const void*iid,void**out){*out=0;return 0x80004002;}
static W u32 Add_(obj*o){return ++o->ref;} static W u32 Rel_(obj*o){return o->ref>1?--o->ref:1;}
static obj dev; static W long GetDev_(obj*o,const void*iid,void**out){*out=&dev;dev.ref++;return 0;}
// ---- Ressource
static W long Map_(res*r,u32 s,void*rg,void**out){if(out)*out=r->map;return r->map?0:0x80004005;} static W void Unmap_(res*r){}
static W rdesc* Desc_(res*r,rdesc*o){*o=r->d;return o;} static W u64 Va_(res*r){return r->va;}
// ---- Heap
static W void* HStart_(heap*h,u64*o){*o=(u64)h->d;return o;}
// ---- Geraet
static W long CAlloc_(obj*d,u32 t,const void*i,void**o){obj*a=calloc(1,sizeof*a);*a=(obj){vt[oALLOC],oALLOC,1};*o=a;return 0;}
static W long CList_(obj*d,u32 n,u32 t,void*al,void*ps,const void*i,void**o){list_*l=calloc(1,sizeof*l);l->o=(obj){vt[oLIST],oLIST,1};*o=l;return 0;}
static W long CQueue_(obj*d,void*q,const void*i,void**o){obj*a=calloc(1,sizeof*a);*a=(obj){vt[oQUEUE],oQUEUE,1};*o=a;return 0;}
static W long CFence_(obj*d,u64 v,u32 f,const void*i,void**o){fence_*a=calloc(1,sizeof*a);a->o=(obj){vt[oFENCE],oFENCE,1};a->v=v;*o=a;return 0;} static W u64 FVal_(fence_*f){return f->v;}
static W long CHeap_(obj*d,u32*h,const void*i,void**o){heap*x=calloc(1,sizeof*x);x->o=(obj){vt[oHEAP],oHEAP,1};x->n=h[1];x->type=h[0];x->d=calloc(h[1]+1,sizeof(desc));*o=x;return 0;}
static W u32 Inc_(obj*d,u32 t){return sizeof(desc);}
static W long CRes_(obj*d,u32*hp,u32 hf,rdesc*rd,u32 st,void*clr,const void*i,void**o){int f=gfehler;*o=mkres(rd,hp[0]);say("[grafik] Ressource %s %lux%u Format %u Mips %u Flags %u Heap %u\n",rd->dim==1?"Puffer":"Bild",rd->w,rd->h,rd->fmt,rd->mips,rd->flags,hp[0]);return f==gfehler?0:0x80004005;}
static W void Srv_(obj*d,res*r,u32*s,desc*o){memset(o,0,sizeof*o);o->kind=1;o->r=r;if(!r)return;o->fmt=s?s[0]:0;o->mip=s?s[3]:0;o->mips=s?s[4]:1;if(r->img)o->v=view(r,o->fmt,o->mip,o->mips,0);}
static W void Uav_(obj*d,res*r,res*cnt,u32*s,desc*o){memset(o,0,sizeof*o);o->kind=2;o->r=r;if(!r)return;o->fmt=s?s[0]:0;o->mip=s?s[2]:0;if(r->img)o->v=view(r,o->fmt,o->mip,1,1);}
static W void Rtv_(obj*d,res*r,u32*s,desc*o){memset(o,0,sizeof*o);o->kind=3;o->r=r;o->fmt=s?s[0]:0;o->v=view(r,o->fmt,0,1,1);}
static W void Dsv_(obj*d,res*r,u32*s,desc*o){memset(o,0,sizeof*o);o->kind=4;o->r=r;o->v=view(r,0,0,1,1);}
static u8* teil(const u8*d,const char*n){u32 c=rd32(d+28);for(u32 i=0;i<c;i++){const u8*p=d+rd32(d+32+4*i);if(!memcmp(p,n,4))return (u8*)p+8;}return 0;}
static VkCompareOp cmp(u32 f){return f?f-1:0;}
static W long CRoot_(obj*d,u32 nm,const u8*blob,u64 n,const void*iid,void**out){const u8*q=teil(blob,"RTS0");if(!q)return 0x80004005;root*r=calloc(1,sizeof*r);r->o=(obj){vt[oROOT],oROOT,1};u32 v=rd32(q),np=rd32(q+4),po=rd32(q+8),ns=rd32(q+12),so=rd32(q+16);r->np=np;static VkDescriptorSetLayoutBinding b[64];int k=0;VkSampler sm[8];
 #define BI(x,t) b[k]=(VkDescriptorSetLayoutBinding){x,t,1,0x3f};k++
 for(u32 i=0;i<np;i++){rparam*p=&r->p[i];p->type=rd32(q+po+12*i);u32 o=rd32(q+po+12*i+8);if(p->type==0){p->nr=rd32(q+o);u32 ro=rd32(q+o+4),st=v==2?24:20,app=0;for(int g=0;g<p->nr;g++){const u8*e=q+ro+st*g;p->rg[g].t=rd32(e);p->rg[g].n=rd32(e+4);p->rg[g].reg=rd32(e+8);u32 of=rd32(e+st-4);p->rg[g].off=of==~0u?app:of;app=p->rg[g].off+p->rg[g].n;for(u32 j=0;j<p->rg[g].n;j++){BI((p->rg[g].t==1?48:16)+p->rg[g].reg+j,p->rg[g].t==1?3:2);}}}
  else{p->reg=rd32(q+o);p->cnt=rd32(q+o+8);if(p->type<=2){BI(p->reg,6);}else if(p->type==3){BI(16+p->reg,4);}else{BI(48+p->reg,5);}}}
 for(u32 i=0;i<ns;i++){const u8*s=q+so+52*i;u32 f=rd32(s);static const u32 ad[]={0,0,1,2,3,4};VkSamplerCreateInfo c={VK_STRUCTURE_TYPE_SAMPLER_CREATE_INFO,0,0,(f>>2)&1,(f>>4)&1,f&1,ad[rd32(s+4)],ad[rd32(s+8)],ad[rd32(s+12)],0,0,1,(f&0x80)!=0,cmp(rd32(s+24)),0,1000,rd32(s+28)==2?4:rd32(s+28)==1?2:0};VK(vk_CreateSampler(G,&c,0,&sm[i]));BI(64+rd32(s+40),0);b[k-1].pImmutableSamplers=&sm[i];}
 VkDescriptorSetLayoutCreateInfo l={VK_STRUCTURE_TYPE_DESCRIPTOR_SET_LAYOUT_CREATE_INFO,0,0,k,b};VK(vk_CreateDescriptorSetLayout(G,&l,0,&r->dsl));VkPipelineLayoutCreateInfo pl={VK_STRUCTURE_TYPE_PIPELINE_LAYOUT_CREATE_INFO,0,0,1,&r->dsl};VK(vk_CreatePipelineLayout(G,&pl,0,&r->pl));*out=r;say("[grafik] Root-Signatur: %u Werte, %u Sampler\n",np,ns);return 0;}
static VkShaderModule modul(const u8*d,u64 n){u64 h=0xcbf29ce484222325ull;for(u64 i=0;i<n;i++)h=(h^d[i])*0x100000001b3ull;char p[300];snprintf(p,300,"%s/%016lx.spv",spvdir,h);int f=open(p,O_RDONLY);struct stat s;if(f<0||fstat(f,&s)){say("[grafik] Shader %s fehlt\n",p);gfehler++;return 0;}u32*c=malloc(s.st_size);if(read(f,c,s.st_size)!=s.st_size)gfehler++;close(f);VkShaderModuleCreateInfo ci={VK_STRUCTURE_TYPE_SHADER_MODULE_CREATE_INFO,0,0,s.st_size,c};VkShaderModule m=0;VK(vk_CreateShaderModule(G,&ci,0,&m));free(c);return m;}
static W long CComp_(obj*d,void**ds,const void*i,void**out){pso*p=calloc(1,sizeof*p);p->o=(obj){vt[oPSO],oPSO,1};p->comp=1;p->rs=ds[0];p->cs=modul(ds[1],(u64)ds[2]);if(!p->cs)return 0x80004005;VkComputePipelineCreateInfo c={VK_STRUCTURE_TYPE_COMPUTE_PIPELINE_CREATE_INFO,0,0,{VK_STRUCTURE_TYPE_PIPELINE_SHADER_STAGE_CREATE_INFO,0,0,0x20,p->cs,"main"},p->rs->pl};VK(vk_CreateComputePipelines(G,0,1,&c,0,&p->var[0].p));*out=p;say("[grafik] Rechen-Pipeline %s\n",p->var[0].p?"fertig":"FEHLT");return p->var[0].p?0:0x80004005;}
static W long CGfx_(obj*d,u8*g,const void*iid,void**out){pso*p=calloc(1,sizeof*p);p->o=(obj){vt[oPSO],oPSO,1};memcpy(p->raw,g,656);if(rd32(g+580)==28){p->raw[164]=15;*(u32*)(p->raw+152)=6;*(u32*)(p->raw+148)=2;}p->rs=*(void**)g;p->vs=modul(*(u8**)(g+8),*(u64*)(g+16));if(*(u8**)(g+24)&&*(u64*)(g+32))p->ps=modul(*(u8**)(g+24),*(u64*)(g+32));if(!p->vs)return 0x80004005;
 u8*sig=teil(*(u8**)(g+8),"ISGN");int st=24;if(!sig){sig=teil(*(u8**)(g+8),"ISG1");st=32;}u8*el=*(u8**)(g+552);u32 ne=rd32(g+560),app[16]={0};
 for(u32 i=0;i<ne;i++){u8*e=el+32*i;const char*nm=*(char**)e;u32 idx=rd32(e+8),f=rd32(e+12),sl=rd32(e+16),of=rd32(e+20);static const u8 sz[64]={[2]=16,[6]=12,[10]=8,[13]=8,[16]=8,[28]=4,[30]=4,[34]=4,[41]=4,[42]=4};if(of==~0u)of=app[sl];app[sl]=of+sz[f&63];
  for(u32 k=0;sig&&k<rd32(sig);k++){u8*s=sig+8+st*k;if(st==32)s+=4;const char*sn=(char*)sig+rd32(s);if(!strcasecmp(sn,nm)&&rd32(s+4)==idx){int j=p->nin++;p->in[j].loc=rd32(s+16);p->in[j].f=dxf(f,0);p->in[j].slot=sl;p->in[j].off=of;p->in[j].rate=rd32(e+24);}}}
 *out=p;say("[grafik] Zeichen-Pipeline: %d Eingaben, %u Ziele, Pixel-Shader %s\n",p->nin,rd32(g+576),p->ps?"ja":"nein");return 0;}
static VkPipeline variante(pso*p,list_*l){u32 k[3]={l->nrt|(l->ds?16:0),l->topo,0};for(int i=0;i<16;i++)k[2]=k[2]*31+l->stride[i];for(int i=0;i<p->nvar;i++)if(!memcmp(p->var[i].key,k,12))return p->var[i].p;if(p->nvar==8)return p->var[7].p;
 u8*g=p->raw;VkPipelineShaderStageCreateInfo st[2]={{VK_STRUCTURE_TYPE_PIPELINE_SHADER_STAGE_CREATE_INFO,0,0,1,p->vs,"main"},{VK_STRUCTURE_TYPE_PIPELINE_SHADER_STAGE_CREATE_INFO,0,0,16,p->ps,"main"}};
 VkVertexInputAttributeDescription a[16];VkVertexInputBindingDescription b[16];int nb=0;for(int i=0;i<p->nin;i++){a[i]=(VkVertexInputAttributeDescription){p->in[i].loc,p->in[i].slot,p->in[i].f,p->in[i].off};int h=0;for(int j=0;j<nb;j++)h|=b[j].binding==p->in[i].slot;if(!h)b[nb++]=(VkVertexInputBindingDescription){p->in[i].slot,l->stride[p->in[i].slot],p->in[i].rate};}
 VkPipelineVertexInputStateCreateInfo vi={VK_STRUCTURE_TYPE_PIPELINE_VERTEX_INPUT_STATE_CREATE_INFO,0,0,nb,b,p->nin,a};static const u32 tp[]={0,0,1,2,3,4};VkPipelineInputAssemblyStateCreateInfo ia={VK_STRUCTURE_TYPE_PIPELINE_INPUT_ASSEMBLY_STATE_CREATE_INFO,0,0,tp[l->topo<6?l->topo:4]};if(l->topo==4)ia.topology=3;if(l->topo==5)ia.topology=4;
 VkPipelineViewportStateCreateInfo vp={VK_STRUCTURE_TYPE_PIPELINE_VIEWPORT_STATE_CREATE_INFO,0,0,1,0,1,0};u32 cull=rd32(g+456);float bc,bs;memcpy(&bc,g+468,4);memcpy(&bs,g+472,4);
 VkPipelineRasterizationStateCreateInfo rs={VK_STRUCTURE_TYPE_PIPELINE_RASTERIZATION_STATE_CREATE_INFO,0,0,0,0,rd32(g+452)==2?1:0,cull==2?1:cull==3?2:0,rd32(g+460)?0:1,rd32(g+464)||bs!=0,(float)(int)rd32(g+464),bc,bs,1};rs.cullMode=cull==2?1:cull==3?2:0;rs.cullMode=cull==2?VK_CULL_MODE_FRONT_BIT:cull==3?VK_CULL_MODE_BACK_BIT:0;
 VkPipelineMultisampleStateCreateInfo ms={VK_STRUCTURE_TYPE_PIPELINE_MULTISAMPLE_STATE_CREATE_INFO,0,0,1};VkPipelineDepthStencilStateCreateInfo dz={VK_STRUCTURE_TYPE_PIPELINE_DEPTH_STENCIL_STATE_CREATE_INFO,0,0,rd32(g+496),rd32(g+500),cmp(rd32(g+504))};
 static const u8 bf[]={0,0,1,2,3,6,7,8,9,4,5,14,10,11,0,0,0,0};VkPipelineColorBlendAttachmentState ba[8];VkFormat cf[8];for(int i=0;i<l->nrt;i++){u8*e=g+128+40*(rd32(g+124)?i:0);ba[i]=(VkPipelineColorBlendAttachmentState){rd32(e),bf[rd32(e+8)%18],bf[rd32(e+12)%18],(rd32(e+16)?rd32(e+16)-1:0),bf[rd32(e+20)%18],bf[rd32(e+24)%18],(rd32(e+28)?rd32(e+28)-1:0),e[36]&15};cf[i]=l->rt[i]->r->fremd?l->rt[i]->r->vf:dxf(l->rt[i]->fmt?l->rt[i]->fmt:l->rt[i]->r->d.fmt,0);}
 VkPipelineColorBlendStateCreateInfo cb={VK_STRUCTURE_TYPE_PIPELINE_COLOR_BLEND_STATE_CREATE_INFO,0,0,0,0,l->nrt,ba};VkDynamicState dy[]={0,1};VkPipelineDynamicStateCreateInfo ds={VK_STRUCTURE_TYPE_PIPELINE_DYNAMIC_STATE_CREATE_INFO,0,0,2,dy};VkPipelineRenderingCreateInfo rc={VK_STRUCTURE_TYPE_PIPELINE_RENDERING_CREATE_INFO,0,0,l->nrt,cf,l->ds?l->ds->r->vf:0,0};
 VkGraphicsPipelineCreateInfo ci={VK_STRUCTURE_TYPE_GRAPHICS_PIPELINE_CREATE_INFO,&rc,0,p->ps?2:1,st,&vi,&ia,0,&vp,&rs,&ms,&dz,&cb,&ds,p->rs->pl};VkPipeline o=0;VK(vk_CreateGraphicsPipelines(G,0,1,&ci,0,&o));memcpy(p->var[p->nvar].key,k,12);p->var[p->nvar++].p=o;return o;}
// ---- Befehlsliste
static void ende(list_*l){if(l->in){vk_CmdEndRendering(l->cmd);l->in=0;}}
// Zeichenflaeche ist die kleinste aller Ziele, sonst schriebe die Karte neben das kleinere
static void groesse(res*r,u32*w,u32*h){if(*w&&(*w!=r->d.w||*h!=r->d.h)){static int z;if(z++<4)say("[grafik] Ziele verschieden gross: %ux%u und %lux%u\n",*w,*h,r->d.w,r->d.h);}if(!*w||r->d.w<*w)*w=r->d.w;if(!*h||r->d.h<*h)*h=r->d.h;}
static int anfang(list_*l){if(l->in)return 1;VkRenderingAttachmentInfo c[8],d;u32 w=0,h=0;for(int i=0;i<l->nrt;i++){c[i]=(VkRenderingAttachmentInfo){VK_STRUCTURE_TYPE_RENDERING_ATTACHMENT_INFO,0,l->rt[i]->v,1,0,0,0,0,0};groesse(l->rt[i]->r,&w,&h);}if(l->ds){d=(VkRenderingAttachmentInfo){VK_STRUCTURE_TYPE_RENDERING_ATTACHMENT_INFO,0,l->ds->v,1,0,0,0,0,0};groesse(l->ds->r,&w,&h);}if(!w)return 0;
 VkRenderingInfo r={VK_STRUCTURE_TYPE_RENDERING_INFO,0,0,{{0,0},{w,h}},1,0,l->nrt,c,l->ds?&d:0};vk_CmdBeginRendering(l->cmd,&r);l->in=1;return 1;}
static W long LGetType_(list_*l){return 0;} static VkCommandBuffer hudcmd;static void ende(list_*l);static W long LClose_(list_*l){if(l->cmd&&hudcmd){ende(l);l->cmd=0;}return 0;} static W long LReset_(list_*l,void*a,void*p){if(hudcmd){obj o=l->o;memset(l,0,sizeof*l);l->o=o;l->cmd=hudcmd;l->ps=p;bereit(hudcmd);}return 0;}
static int vorDraw(list_*l){if(!l->cmd||!l->ps||l->ps->comp||!l->rg)return 0;VkPipeline p=variante(l->ps,l);if(!p||!anfang(l))return 0;VkDescriptorSet s=binden(l->rg,l->ag,l->cg);if(!s)return 0;vk_CmdBindPipeline(l->cmd,0,p);vk_CmdBindDescriptorSets(l->cmd,0,l->rg->pl,0,1,&s,0,0);
 VkViewport v=l->vp;v.y+=v.height;v.height=-v.height;vk_CmdSetViewport(l->cmd,0,1,&v);vk_CmdSetScissor(l->cmd,0,1,&l->sc);l->zeich++;if(hudcmd)hudzieh++;return 1;}
static W void LDraw_(list_*l,u32 n,u32 i,u32 a,u32 b){if(vorDraw(l))vk_CmdDraw(l->cmd,n,i,a,b);}
static W void LDrawI_(list_*l,u32 n,u32 i,u32 f,int bv,u32 fi){if(n&&vorDraw(l))vk_CmdDrawIndexed(l->cmd,n,i,f,bv,fi);}
static W void LDisp_(list_*l,u32 x,u32 y,u32 z){if(!l->cmd||!l->ps||!l->ps->comp||!l->rc)return;ende(l);VkDescriptorSet s=binden(l->rc,l->ac,l->cc);if(!s)return;vk_CmdBindPipeline(l->cmd,1,l->ps->var[0].p);vk_CmdBindDescriptorSets(l->cmd,1,l->rc->pl,0,1,&s,0,0);vk_CmdDispatch(l->cmd,x,y,z);l->disp++;}
static W void LCopyB_(list_*l,res*d,u64 o,res*s,u64 so,u64 n){if(!l->cmd)return;ende(l);VkBufferCopy c={so,o,n};vk_CmdCopyBuffer(l->cmd,s->buf,d->buf,1,&c);bar(l->cmd);}
static W void LCopyT_(list_*l,u8*z,u32 x,u32 y,u32 t,u8*q,u32*k){res*d=*(res**)z,*s=*(res**)q;if(!l->cmd)return;ende(l);if(rd32(z+8)==0&&rd32(q+8)==1&&rd32(q+24)==61){VkBufferImageCopy c={*(u64*)(q+16),rd32(q+40),0,{1,rd32(z+16),0,1},{x,y,0},{rd32(q+28),rd32(q+32),1}};vk_CmdCopyBufferToImage(l->cmd,s->buf,d->img,1,1,&c);bar(l->cmd);}else say("[grafik] Bildkopie dieser Art fehlt");}
static W void LTopo_(list_*l,u32 t){l->topo=t;}
static W void LVp_(list_*l,u32 n,float*v){l->vp=(VkViewport){v[0],v[1],v[2],v[3],v[4],v[5]};}
static W void LSc_(list_*l,u32 n,int*r){int x=r[0]<0?0:r[0],y=r[1]<0?0:r[1];l->sc=(VkRect2D){{x,y},{r[2]>x?r[2]-x:0,r[3]>y?r[3]-y:0}};}
static W void LPso_(list_*l,pso*p){l->ps=p;}
static W void LBar_(list_*l,u32 n,void*b){if(l->cmd){ende(l);bar(l->cmd);}}
static W void LNix_(list_*l){}
static W void LRc_(list_*l,root*r){if(l->rc!=r)memset(l->ac,0,sizeof l->ac);l->rc=r;} static W void LRg_(list_*l,root*r){if(l->rg!=r)memset(l->ag,0,sizeof l->ag);l->rg=r;}
static W void LTc_(list_*l,u32 i,u64 h){l->ac[i]=h;} static W void LTg_(list_*l,u32 i,u64 h){l->ag[i]=h;}
static W void LC1_(list_*l,u32 i,u32 v,u32 o){l->cc[i][o]=v;} static W void LG1_(list_*l,u32 i,u32 v,u32 o){l->cg[i][o]=v;}
static W void LCn_(list_*l,u32 i,u32 n,u32*v,u32 o){memcpy(&l->cc[i][o],v,4*n);} static W void LGn_(list_*l,u32 i,u32 n,u32*v,u32 o){memcpy(&l->cg[i][o],v,4*n);}
static W void LIb_(list_*l,u32*v){if(!l->cmd||!v)return;u64 o;res*r=find(*(u64*)v,&o);if(r)vk_CmdBindIndexBuffer(l->cmd,r->buf,o,v[3]==57?0:1);}
static W void LVb_(list_*l,u32 s,u32 n,u32*v){for(u32 i=0;l->cmd&&v&&i<n;i++,v+=4){u64 o;res*r=find(*(u64*)v,&o);if(r){VkDeviceSize of=o;vk_CmdBindVertexBuffers(l->cmd,s+i,1,&r->buf,&of);l->stride[s+i]=v[3];}}}
static W void LRt_(list_*l,u32 n,u64*h,int eins,u64*d){if(l->cmd)ende(l);l->nrt=n;for(u32 i=0;i<n;i++)l->rt[i]=eins?(desc*)h[0]+i:(desc*)h[i];l->ds=d?(desc*)*d:0;}
static W void LClD_(list_*l,desc*d,u32 fl,float z,u8 st,u32 n,void*r){if(!l->cmd)return;ende(l);VkRenderingAttachmentInfo a={VK_STRUCTURE_TYPE_RENDERING_ATTACHMENT_INFO,0,d->v,1,0,0,0,1,0,{.depthStencil={z,st}}};VkRenderingInfo i={VK_STRUCTURE_TYPE_RENDERING_INFO,0,0,{{0,0},{d->r->d.w,d->r->d.h}},1,0,0,0,&a};vk_CmdBeginRendering(l->cmd,&i);vk_CmdEndRendering(l->cmd);bar(l->cmd);}
static W void LClR_(list_*l,desc*d,float*c,u32 n,void*r){if(!l->cmd)return;ende(l);VkRenderingAttachmentInfo a={VK_STRUCTURE_TYPE_RENDERING_ATTACHMENT_INFO,0,d->v,1,0,0,0,1,0};memcpy(&a.clearValue,c,16);VkRenderingInfo i={VK_STRUCTURE_TYPE_RENDERING_INFO,0,0,{{0,0},{d->r->d.w,d->r->d.h}},1,0,1,&a,0};vk_CmdBeginRendering(l->cmd,&i);vk_CmdEndRendering(l->cmd);bar(l->cmd);}
// ---- Einrichtung: das "Modul" traegt einen PE-Kopf, denn das Plugin sieht nach, wem die Schnittstelle gehoert
static W u32 ffx_ziel(void*c,u8*h);static PFN_vkGetDeviceProcAddr mgp;
#ifdef ALS_MOD
#define FAKEMEM() ((u8*)FAKE)
#else
#define FAKEMEM() mmap((void*)FAKE,65536,7,MAP_PRIVATE|MAP_ANONYMOUS|MAP_FIXED_NOREPLACE,-1,0)
#endif
static void gfx_vt(void){u8*m=FAKEMEM();memcpy(m,"MZ",2);*(u32*)(m+60)=0x80;memcpy(m+0x80,"PE\0\0",4);*(u16*)(m+0x84)=0x8664;*(u16*)(m+0x98)=0x20b;*(u16*)(m+0xdc)=2;*(u32*)(m+0xd0)=65536;
 static const char*nm[]={0,"Geraet","Ressource","Heap","Root","Pipeline","Liste","Zuteiler","Zaun","Warteschlange","Bildkette"};for(int k=1;k<oN;k++){vt[k]=(void**)(m+0x1000+0x400*k);for(int i=0;i<96;i++){char b[64];snprintf(b,64,"D3D12 %s +0x%x",nm[k],i*8);vt[k][i]=0;if(i<3)continue;static char*names;(void)names;vt[k][i]=mkstub(b);}vt[k][0]=QI_;vt[k][1]=Add_;vt[k][2]=Rel_;if(k!=oDEV)vt[k][7]=GetDev_;}
 #define S(k,o,f) vt[k][(o)/8]=(void*)f
 S(oDEV,0x40,CQueue_);S(oDEV,0x48,CAlloc_);S(oDEV,0x50,CGfx_);S(oDEV,0x58,CComp_);S(oDEV,0x60,CList_);S(oDEV,0x70,CHeap_);S(oDEV,0x78,Inc_);S(oDEV,0x80,CRoot_);S(oDEV,0x90,Srv_);S(oDEV,0x98,Uav_);S(oDEV,0xa0,Rtv_);S(oDEV,0xa8,Dsv_);S(oDEV,0xd8,CRes_);S(oDEV,0x120,CFence_);
 S(oRES,0x40,Map_);S(oRES,0x48,Unmap_);S(oRES,0x50,Desc_);S(oRES,0x58,Va_);S(oHEAP,0x48,HStart_);S(oHEAP,0x50,HStart_);S(oFENCE,0x40,FVal_);S(oALLOC,0x40,LGetType_);
 S(oLIST,0x40,LGetType_);S(oLIST,0x48,LClose_);S(oLIST,0x50,LReset_);S(oLIST,0x60,LDraw_);S(oLIST,0x68,LDrawI_);S(oLIST,0x70,LDisp_);S(oLIST,0x78,LCopyB_);S(oLIST,0x80,LCopyT_);S(oFENCE,0x48,LGetType_);S(oLIST,0xa0,LTopo_);S(oLIST,0xa8,LVp_);S(oLIST,0xb0,LSc_);S(oLIST,0xc8,LPso_);S(oLIST,0xd0,LBar_);S(oLIST,0xe0,LNix_);S(oLIST,0xe8,LRc_);S(oLIST,0xf0,LRg_);S(oLIST,0xf8,LTc_);S(oLIST,0x100,LTg_);S(oLIST,0x108,LC1_);S(oLIST,0x110,LG1_);S(oLIST,0x118,LCn_);S(oLIST,0x120,LGn_);S(oLIST,0x128,LTc_);S(oLIST,0x130,LTg_);S(oLIST,0x138,LTc_);S(oLIST,0x140,LTg_);S(oLIST,0x148,LTc_);S(oLIST,0x150,LTg_);S(oLIST,0x158,LIb_);S(oLIST,0x160,LVb_);S(oLIST,0x170,LRt_);S(oLIST,0x178,LClD_);S(oLIST,0x180,LClR_);
 // ffxDispatch: gewoehnlicher Anfang, damit das Plugin seinen Haken setzen kann
 static const u8 c[]={0x55,0x48,0x89,0xe5,0x48,0x83,0xec,0x20,0x48,0xb8,0,0,0,0,0,0,0,0,0xff,0xd0,0xc9,0xc3};u8*f=m+0x800;memcpy(f,c,sizeof c);void*z=ffx_ziel;memcpy(f+10,&z,8);ffx_fn=f;}
static void gfx_init(VkDevice d,VkPhysicalDevice pd,PFN_vkGetDeviceProcAddr gp,PFN_vkGetPhysicalDeviceMemoryProperties mp){G=d;mgp=gp;mp(pd,&gmem);
 #define X(n) vk_##n=(PFN_vk##n)gp(d,"vk" #n);if(!vk_##n)say("[grafik] vk" #n " fehlt\n");
 VKF(X)
 #undef X
 dev=(obj){vt[oDEV],oDEV,1};for(int i=0;i<RING;i++){VkDescriptorPoolSize z[]={{0,256},{2,2048},{3,512},{4,512},{5,128},{6,512}};VkDescriptorPoolCreateInfo c={VK_STRUCTURE_TYPE_DESCRIPTOR_POOL_CREATE_INFO,0,0,192,6,z};VK(vk_CreateDescriptorPool(G,&c,0,&pool[i]));rdesc k={1,0,0,65536,1,1,1,0,1,0,1,0};konst[i]=mkres(&k,2);}
 rdesc t={3,0,0,1,1,1,1,10,1,0,0,4};null_t=mkres(&t,1);null_u=mkres(&t,1);}
// ein Bild: das Plugin zeichnet auf cmd und nennt seine drei Ergebnisbilder
static res*ffx_aus[3];static int ffx_neu;static res fremd[3];static list_ liste;
static W u32 ffx_ziel(void*c,u8*h){for(int i=0;i<3;i++)ffx_aus[i]=*(res**)(h+0x18+48*i);ffx_neu=ffx_aus[0]!=&fremd[0];return 0;}
// Das Tiefenbild des Spiels ist meist D32 mit Schablone. Als Farbbild angesprochen, schreibt die Kopie hinter das Bild und beschaedigt fremden Grafikspeicher.
static u8 ffx_kopf[0x168];static int ffx_kopfda;
static VkFormat tiefenart(VkImage im,u32 w,u32 h){static VkImage zi;static u32 zw,zh;static u64 zq;static VkFormat zf;VkMemoryRequirements q={0};vk_GetImageMemoryRequirements(G,im,&q);if(im==zi&&w==zw&&h==zh&&q.size==zq)return zf;u32 nutz=ffx_kopfda?*(u32*)(ffx_kopf+0x18+48+36):0;zi=im;zw=w;zh=h;zq=q.size;zf=q.size>=(u64)w*h*5?130:nutz&18?126:100;
 static int n;if(n++<6){say("[grafik] Tiefenbild %ux%u: %lu Bytes, Nutzung %x, also Format %d\n",w,h,q.size,nutz,zf);}return zf;}
static void fremdes(int i,VkImage im,VkFormat f,u32 dxgi,u32 w,u32 h,int depth){res*r=&fremd[i];if(r->img!=im||r->vf!=f){r->nv=0;r->o=(obj){vt[oRES],oRES,1};r->img=im;r->vf=f;r->fremd=1;r->depth=depth;}r->d=(rdesc){3,0,0,w,h,1,1,dxgi,1,0,0,8};}
static float gfx_fov=0.9f;static const u8*gfx_echt;
static int gfx_bild(VkCommandBuffer cmd,u32 w,u32 h,float jx,float jy,float mx,float my){ring=(ring+1)%RING;vk_ResetDescriptorPool(G,pool[ring],0);kpos=0;bereit(cmd);memset(&liste,0,sizeof liste);liste.o=(obj){vt[oLIST],oLIST,1};liste.cmd=cmd;static u8 b[0x1b0];memset(b,0,sizeof b);*(u64*)b=0x10001;*(void**)(b+16)=&liste;static const u32 ff[]={4,0x1c,0x12};
 for(int i=0;i<3;i++){u8*p=b+0x18+48*i;*(void**)p=&fremd[i];*(u32*)(p+8)=2;*(u32*)(p+12)=ff[i];*(u32*)(p+16)=fremd[i].d.w;*(u32*)(p+20)=fremd[i].d.h;*(u32*)(p+24)=1;*(u32*)(p+28)=1;*(u32*)(p+40)=4;}
 float*g=(float*)(b+0x168);g[0]=jx;g[1]=jy;g[2]=mx;g[3]=my;*(u32*)(b+0x178)=w;*(u32*)(b+0x17c)=h;*(float*)(b+0x1a4)=gfx_fov;if(gfx_echt&&*(u32*)(gfx_echt+16)==w&&*(u32*)(gfx_echt+20)==h)memcpy(b+0x168,gfx_echt,0x48);ffx_neu=0;((W u32(*)(void*,void*))ffx_fn)((void*)1,b);ende(&liste);if(nneu)bereit(cmd);bar(cmd);liste.cmd=0;return ffx_neu;}
