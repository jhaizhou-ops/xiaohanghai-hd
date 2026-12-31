// 原程序画图用的那套接口（NVN）。它只管 2D：贴着图的三角形、两种混合、四种贴图格式，全在主线程上叫。这里把每一笔记成一条命令，交给画图线（nvn_queue.c），由画架（towns/host/easel.m）真画。
// 只写它真叫到的。每样该是什么数，都是照它跑全程量出来的，别的数一律报红字，不猜。
#include <CommonCrypto/CommonDigest.h>
#include <stdatomic.h>
#include "hle.h"
#include "nvn_obj.h"
#define RED(...) do{static _Atomic int told;if(!atomic_exchange(&told,1))LOG("[RED] 画图：" __VA_ARGS__);}while(0)      // 会画错的。同一处只写一条
#define NVN(ret,name,...) static ret h_##name(__VA_ARGS__)   // port/win/over.py 照这几个字认，给它标上调用约定
#define NOP(name) NVN(void,name,void){}                      // 设了也不影响这种画法，或者本来就没事可做
#define NEVER(name) NVN(void,name,void){RED("没写过的接口 nvn" #name);}
#define ON(b) ((b)&0xff)                                     // 开关只有低 8 位作数，高位是脏的
// ---------- 内存池、缓冲 ----------
// 显卡地址就是内存地址。1.8 GB 那个池一个字节都别碰：系统用到哪页才给哪页，碰了占用就真涨
typedef struct{uint8_t *mem;uint64_t size;uint32_t flags;}pool_t;FITS(pool_t,NVNmemoryPool);FITS(pool_t,NVNmemoryPoolBuilder);
typedef struct{pool_t *pool;int64_t at;uint64_t size;uint8_t *p,*cpu;}buf_t;FITS(buf_t,NVNbuffer);FITS(buf_t,NVNbufferBuilder);
static void *seen(const pool_t *p,uint8_t *at){return p->flags&NVN_MEMORY_POOL_FLAGS_CPU_NO_ACCESS?NULL:at;}      // 处理器看得见的地址
NOP(MemoryPoolBuilderSetDevice)NOP(MemoryPoolFlushMappedRange)
NVN(void,MemoryPoolBuilderSetDefaults,pool_t *b){*b=(pool_t){0};}
NVN(void,MemoryPoolBuilderSetStorage,pool_t *b,void *mem,uint64_t size){b->mem=mem;b->size=size;}
NVN(void,MemoryPoolBuilderSetFlags,pool_t *b,uint32_t flags){b->flags=flags;}
NVN(uint32_t,MemoryPoolInitialize,pool_t *p,const pool_t *b){
    if(b->flags&(NVN_MEMORY_POOL_FLAGS_PHYSICAL|NVN_MEMORY_POOL_FLAGS_VIRTUAL))die("没写过的内存池 %#x",b->flags);*p=*b;dm_device_share(p->mem,p->size,1);return 1;
}
NVN(void,MemoryPoolFinalize,pool_t *p){dm_device_share(p->mem,p->size,0);*p=(pool_t){0};}      // 不说一声，系统调用那边不让它退这块内存
NVN(uint32_t,MemoryPoolGetFlags,const pool_t *p){return p->flags;}
NVN(void*,MemoryPoolMap,const pool_t *p){return seen(p,p->mem);}
NVN(uint64_t,MemoryPoolGetBufferAddress,const pool_t *p){return (uint64_t)p->mem;}
NOP(BufferBuilderSetDevice)NOP(BufferFlushMappedRange)NOP(BufferInvalidateMappedRange)
NVN(void,BufferBuilderSetDefaults,buf_t *b){*b=(buf_t){0};}
NVN(void,BufferBuilderSetStorage,buf_t *b,pool_t *pool,int64_t at,uint64_t size){b->pool=pool;b->at=at;b->size=size;}
NVN(uint32_t,BufferInitialize,buf_t *b,const buf_t *from){      // 地址当场算好：它收摊时，池可能已经没了
    const pool_t *p=from->pool;if(!p||!p->mem)die("缓冲没有内存");if(from->at<0||from->at+from->size>p->size)die("缓冲出了内存池：从 %#llx 起 %#llx，池一共 %#llx",(long long)from->at,(long long)from->size,(long long)p->size);
    *b=*from;b->p=p->mem+b->at;b->cpu=seen(p,b->p);return 1;
}
NVN(void,BufferFinalize,buf_t *b){*b=(buf_t){0};}
NVN(uint64_t,BufferGetAddress,const buf_t *b){return (uint64_t)b->p;}
NVN(void*,BufferMap,const buf_t *b){return b->cpu;}
NVN(pool_t*,BufferGetMemoryPool,const buf_t *b){return b->pool;}
// ---------- 贴图 ----------
typedef struct{nvn_texdesc d;pool_t *pool;int64_t at;}texB;FITS(texB,NVNtextureBuilder);
static uint64_t serials,onTex,onBoard;                       // 发到几号；画架眼下蘸着哪张、画在哪张：它自己留着，录到下一盘也还算数
NOP(TextureBuilderSetDevice)NEVER(TextureBuilderSetSamples)NEVER(TextureBuilderSetStride)NEVER(TextureBuilderSetPackagedTextureLayout)
NVN(void,TextureBuilderSetDefaults,texB *b){*b=(texB){.d={.target=NVN_TEXTURE_TARGET_2D,.width=1,.height=1,.depth=1,.levels=1}};}
NVN(void,TextureBuilderSetFlags,texB *b,int v){b->d.flags=v;}
NVN(void,TextureBuilderSetTarget,texB *b,int v){b->d.target=v;}
NVN(void,TextureBuilderSetFormat,texB *b,int v){b->d.format=v;}
NVN(void,TextureBuilderSetWidth,texB *b,uint32_t v){b->d.width=v;}
NVN(void,TextureBuilderSetHeight,texB *b,uint32_t v){b->d.height=v;}
NVN(void,TextureBuilderSetDepth,texB *b,uint32_t v){b->d.depth=v;}
NVN(void,TextureBuilderSetLevels,texB *b,uint32_t v){b->d.levels=v;}
NVN(void,TextureBuilderSetStorage,texB *b,pool_t *pool,int64_t at){b->pool=pool;b->at=at;}
NVN(uint64_t,TextureBuilderGetStorageSize,const texB *b){nvn_texlayout l;nvn_tex_layout(&b->d,&l);return l.size;}      // 原程序照这两个数切那 1.8 GB，答错就叠在一起
NVN(uint64_t,TextureBuilderGetStorageAlignment,const texB *b){nvn_texlayout l;nvn_tex_layout(&b->d,&l);return l.align;}
NVN(void,TextureFinalize,tex_t *t){                          // 队伍里要用的已经钉住了，画完才真扔
    if(t->mark!=TEX_MARK)return;mtl_tex_release(t);if(onTex==t->serial)onTex=0;if(onBoard==t->serial)onBoard=0;t->mark=0;
}
NVN(uint32_t,TextureInitialize,tex_t *t,const texB *b){
    line_owner("建贴图");if(!b->pool)die("贴图没有内存");h_TextureFinalize(t);const nvn_texdesc *d=&b->d;
    const int f=d->format,known=f==NVN_FORMAT_R8||f==NVN_FORMAT_RGBA8||f==NVN_FORMAT_RGBA_DXT1||f==NVN_FORMAT_RGBA_DXT5||f==NVN_FORMAT_R32UI||f==NVN_FORMAT_DEPTH24_STENCIL8,flat=d->target==NVN_TEXTURE_TARGET_2D;
    if(!known||!(flat||d->target==NVN_TEXTURE_TARGET_BUFFER)||d->levels>1||d->depth>1||d->flags&~0xd)RED("没见过的贴图：样子 %d 格式 %#x 标志 %#x，%ux%ux%u，%u 级",d->target,f,d->flags,d->width,d->height,d->depth,d->levels);
    if(flat&&!(b->pool->flags&NVN_MEMORY_POOL_FLAGS_CPU_NO_ACCESS))RED("贴图放在处理器碰得到的池里（%#x）：直接往里写的，画面上看不到",b->pool->flags);      // 换内容只认搬图那条命令
    nvn_texlayout l;nvn_tex_layout(d,&l);*t=(tex_t){.mark=TEX_MARK,.d=*d,.size=l.size,.serial=++serials};mtl_tex_init(t);return 1;
}
NVN(uint32_t,TextureGetFlags,const tex_t *t){return t->d.flags;}
NVN(uint32_t,TextureGetTarget,const tex_t *t){return t->d.target;}
NVN(uint64_t,TextureGetStorageSize,const tex_t *t){return t->size;}
NOP(TextureViewSetDepthStencilMode)
NVN(void,TextureViewSetDefaults,view_t *v){*v=(view_t){0};}
NVN(void,TextureViewSetLevels,view_t *v,int from,int n){v->level=from;v->levels=n;}
NVN(void,TextureViewSetLayers,view_t *v,int from,int n){v->layer=from;v->layers=n;}
NVN(void,TextureViewSetFormat,view_t *v,int f){v->format=f;}
NVN(void,TextureViewSetTarget,view_t *v,int t){v->target=t;}
NVN(void,TextureViewSetSwizzle,view_t *v,uint32_t r,uint32_t g,uint32_t b,uint32_t a){v->set_swizzle=1;v->swz[0]=r;v->swz[1]=g;v->swz[2]=b;v->swz[3]=a;}
static void same(const tex_t *t,const view_t *v){            // 除了换通道，看到的就是贴图本身
    if(v&&(v->level||v->levels>1||v->layer||v->layers>1||(v->format&&v->format!=t->d.format)||(v->target&&v->target!=t->d.target)))RED("没见过的看法：%d 级起 %d 级，%d 层起 %d 层，格式 %#x（本来 %#x），样子 %d（本来 %d）",v->level,v->levels,v->layer,v->layers,v->format,t->d.format,v->target,t->d.target);
}
// ---------- 取样、登记成号码 ----------
typedef struct{int n;}book_t;FITS(book_t,NVNtexturePool);FITS(book_t,NVNsamplerPool);_Static_assert(sizeof(samp_par)<=sizeof(NVNsamplerBuilder),"");
static uint64_t *pics;static int picN;                       // 每个号码眼下是哪张贴图。登记当场生效，画还排在后头：没出错是因为号码转一圈要一万两千多次画
static int within(const book_t *b,int n){if(n<0||n>=b->n)die("登记的号码 %d 出界了，一共 %d 格",n,b->n);return n;}
NOP(TexturePoolFinalize)NOP(SamplerPoolFinalize)NEVER(TexturePoolRegisterImage)
NVN(uint32_t,TexturePoolInitialize,book_t *b,const pool_t *p,int64_t at,int n){if(pics)die("又开了一本贴图号码簿");pics=calloc(n,sizeof *pics);b->n=picN=n;return 1;}
NVN(uint32_t,SamplerPoolInitialize,book_t *b,const pool_t *p,int64_t at,int n){b->n=n;return 1;}
NVN(void,TexturePoolRegisterTexture,const book_t *b,int n,const tex_t *t,const view_t *v){same(t,v);pics[within(b,n)]=t->serial;mtl_reg_tex(n,t,v);}
NVN(void,SamplerPoolRegisterSampler,const book_t *b,int n,const samp_par *s){mtl_reg_samp(within(b,n),s);}
NOP(SamplerBuilderSetDevice)NOP(SamplerBuilderSetLodClamp)NOP(SamplerBuilderSetLodBias)NOP(SamplerBuilderSetCompare)NOP(SamplerBuilderSetBorderColor)NOP(SamplerBuilderSetMaxAnisotropy)NOP(SamplerBuilderSetReductionFilter)NOP(SamplerFinalize)
NVN(void,SamplerBuilderSetDefaults,samp_par *s){*s=(samp_par){NVN_MIN_FILTER_LINEAR,NVN_MAG_FILTER_LINEAR,NVN_WRAP_MODE_REPEAT,NVN_WRAP_MODE_REPEAT};}
NVN(void,SamplerBuilderSetMinMagFilter,samp_par *s,int min,int mag){s->minf=min;s->magf=mag;}
NVN(void,SamplerBuilderSetWrapMode,samp_par *s,int x,int y,int z){s->ws=x;s->wt=y;}
NVN(uint32_t,SamplerInitialize,samp_par *s,const samp_par *b){*s=*b;return 1;}
// ---------- 着色器程序 ----------
// 每个程序只有一段。指纹当场算：控制段在这次调用以后就不保证还在。控制段自己多长写在 0x20，代码多长写在 0x704
static void finger(const uint8_t *code,const uint8_t *ctl,uint8_t key[8]){
    uint32_t n,m;memcpy(&n,ctl+0x20,4);memcpy(&m,ctl+0x704,4);uint8_t h[CC_SHA256_DIGEST_LENGTH];CC_SHA256_CTX c;
    CC_SHA256_Init(&c);CC_SHA256_Update(&c,ctl,n>=0x760&&n<0x880?n:0x880);CC_SHA256_Update(&c,code,m);CC_SHA256_Final(h,&c);memcpy(key,h,8);
}
int prog_key(const prog_t *p,unsigned stage,uint8_t key[8]){if(stage>=6||!(p->has>>stage&1))return 0;memcpy(key,p->key[stage],8);return 1;}
NOP(ProgramFinalize)
NVN(uint32_t,ProgramInitialize,prog_t *p,const void *dev){*p=(prog_t){0};return 1;}
NVN(uint32_t,ProgramSetShaders,prog_t *p,int n,const NVNshaderData *s){
    if(n>6)die("一个程序 %d 段",n);*p=(prog_t){.serial=++serials,.nstage=n};for(int i=0;i<n;i++)if(s[i].data&&s[i].control)finger((const uint8_t*)s[i].data,s[i].control,p->key[i]),p->has|=1<<i;return 1;
}
// ---------- 各种状态：原程序拿它当一个数，存进去就行 ----------
typedef struct{uint8_t cover,on;}multi_st;typedef struct{uint8_t cull,mode,offset;}poly_st;typedef struct{uint8_t format,stream;uint16_t at;}attr_st;typedef struct{int stride,divisor;}flow_st;
FITS(multi_st,NVNmultisampleState);FITS(poly_st,NVNpolygonState);FITS(attr_st,NVNvertexAttribState);FITS(flow_st,NVNvertexStreamState);
NVN(void,BlendStateSetDefaults,blend_st *s){*s=(blend_st){.src_rgb=NVN_BLEND_FUNC_ONE,.dst_rgb=NVN_BLEND_FUNC_ZERO,.src_a=NVN_BLEND_FUNC_ONE,.dst_a=NVN_BLEND_FUNC_ZERO,.eq_rgb=NVN_BLEND_EQUATION_ADD,.eq_a=NVN_BLEND_EQUATION_ADD};}
NVN(void,BlendStateSetBlendTarget,blend_st *s,int i){s->target=i;}
NVN(void,BlendStateSetBlendFunc,blend_st *s,int sc,int dc,int sa,int da){s->src_rgb=sc;s->dst_rgb=dc;s->src_a=sa;s->dst_a=da;}
NVN(void,BlendStateSetBlendEquation,blend_st *s,int c,int a){s->eq_rgb=c;s->eq_a=a;}
NVN(void,ColorStateSetDefaults,color_st *s){s->blend_en=0;}
NVN(void,ColorStateSetBlendEnable,color_st *s,int i,uint32_t on){s->blend_en=(s->blend_en&~(1u<<i))|(uint32_t)!!ON(on)<<i;}
NVN(void,ChannelMaskStateSetDefaults,chmask_st *s){s->mask=~0u;}
NVN(void,ChannelMaskStateSetChannelMask,chmask_st *s,int i,uint32_t r,uint32_t g,uint32_t b,uint32_t a){s->mask=(s->mask&~(15u<<4*i))|(uint32_t)(!!ON(r)|!!ON(g)<<1|!!ON(b)<<2|!!ON(a)<<3)<<4*i;}
NOP(DepthStencilStateSetStencilFunc)NOP(DepthStencilStateSetStencilOp)      // 只有开了模板测试才要紧，开了画架会报
NVN(void,DepthStencilStateSetDefaults,ds_st *s){*s=(ds_st){.dw=1,.df=NVN_DEPTH_FUNC_LESS};}
NVN(void,DepthStencilStateSetDepthTestEnable,ds_st *s,uint32_t on){s->dt=ON(on);}
NVN(void,DepthStencilStateSetDepthWriteEnable,ds_st *s,uint32_t on){s->dw=ON(on);}
NVN(void,DepthStencilStateSetDepthFunc,ds_st *s,int f){s->df=f;}
NVN(void,DepthStencilStateSetStencilTestEnable,ds_st *s,uint32_t on){s->st=ON(on);}
NEVER(MultisampleStateSetSamples)
NVN(void,MultisampleStateSetDefaults,multi_st *s){*s=(multi_st){0};}
NVN(void,MultisampleStateSetMultisampleEnable,multi_st *s,uint32_t on){s->on=ON(on);}
NVN(void,MultisampleStateSetAlphaToCoverageEnable,multi_st *s,uint32_t on){s->cover=ON(on);}
NVN(void,PolygonStateSetDefaults,poly_st *s){*s=(poly_st){.mode=NVN_POLYGON_MODE_FILL};}
NVN(void,PolygonStateSetCullFace,poly_st *s,int f){s->cull=f;}
NVN(void,PolygonStateSetPolygonMode,poly_st *s,int m){s->mode=m;}
NVN(void,PolygonStateSetPolygonOffsetEnables,poly_st *s,int m){s->offset=m;}
NVN(void,VertexAttribStateSetDefaults,attr_st *s){*s=(attr_st){0};}
NVN(void,VertexAttribStateSetFormat,attr_st *s,int f,int64_t at){s->format=f;s->at=at;}
NVN(void,VertexAttribStateSetStreamIndex,attr_st *s,int i){s->stream=i;}
NVN(void,VertexStreamStateSetDefaults,flow_st *s){*s=(flow_st){0};}
NVN(void,VertexStreamStateSetStride,flow_st *s,int64_t n){s->stride=(int)n;}
NVN(void,VertexStreamStateSetDivisor,flow_st *s,int n){s->divisor=n;}
// ---------- 命令缓冲 ----------
// 两只缓冲会交错着录（主的录到一半，搬图的录完交掉），所以录到哪儿跟着缓冲走。
// 录完一盘就跟缓冲脱开：它有一处是录完、先开下一录、再回头交上一盘。
// 录进我们自己的内存，它给的不用，用量恒答 0：它拿这个数推自己那圈环形内存，答 0 就是一直没用掉，永远不缺，也就永远不叫它那个要内存的回调
typedef struct{tape_t *tape;}cmd_t;FITS(cmd_t,NVNcommandBuffer);
static int loose;                                            // 录完还没交的有几盘
static void *put(cmd_t *c,int op,size_t n){                  // 往带子末尾接一条，还回放内容的地方
    tape_t *t=c->tape;if(!t)die("没开录就往里记（第 %d 种）",op);n=((n+7)&~(size_t)7)+8;
    if(t->n+n+8>t->room&&!(t->p=realloc(t->p,t->room=(t->n+n+8)*2)))die("没内存了");      // 末尾总留着一条 OP_END 的地方
    op_hdr *h=(void*)(t->p+t->n);*h=(op_hdr){op,(uint32_t)n};t->n+=n;return h+1;
}
#define PUT(op,type,...) (*(type*)put(c,op,sizeof(type))=(type){__VA_ARGS__})
static void hold(cmd_t *c,uint64_t serial){                  // 这一录要用的贴图，记下的时候就钉住，画完才松：原程序交完就收摊是常事
    tape_t *t=c->tape;if(!serial)return;for(int i=t->pins;i--;)if(t->pin[i]==serial)return;
    if(t->pins==t->pinRoom&&!(t->pin=realloc(t->pin,(t->pinRoom=t->pinRoom*2+16)*sizeof *t->pin)))die("没内存了");mtl_tex_pin(t->pin[t->pins++]=serial);
}
NOP(CommandBufferFinalize)NOP(CommandBufferSetMemoryCallback)NOP(CommandBufferSetMemoryCallbackData)NOP(CommandBufferAddCommandMemory)NOP(CommandBufferAddControlMemory)
NVN(uint32_t,CommandBufferInitialize,cmd_t *c,const void *dev){c->tape=NULL;return 1;}
NVN(uint64_t,CommandBufferGetCommandMemoryUsed,void){return 0;}
NVN(uint64_t,CommandBufferGetControlMemoryUsed,void){return 0;}
NVN(void,CommandBufferBeginRecording,cmd_t *c){
    if(c->tape)die("上一录没收尾又开录");c->tape=tape_take();
}
NVN(uint64_t,CommandBufferEndRecording,cmd_t *c){put(c,OP_END,0);tape_t *t=c->tape;c->tape=NULL;t->ready=1;if(++loose>4)RED("录完了不交，攒着 %d 盘",loose);return (uint64_t)t;}
// 画在哪、怎么画
NOP(CommandBufferBarrier)NOP(CommandBufferSetTiledCacheAction)NOP(CommandBufferSetTexturePool)NOP(CommandBufferSetSamplerPool)NOP(CommandBufferSetPatchSize)NOP(CommandBufferSetStencilMask)NOP(CommandBufferSetStencilRef)NOP(CommandBufferSetStencilValueMask)NOP(CommandBufferSetShaderScratchMemory)NOP(CommandBufferClearDepthStencil)
NEVER(CommandBufferBindStorageBuffer)NEVER(CommandBufferBindImage)NEVER(CommandBufferBeginTransformFeedback)NEVER(CommandBufferEndTransformFeedback)NEVER(CommandBufferSetRasterizerDiscard)NEVER(CommandBufferSetTiledCacheTileSize)NEVER(CommandBufferCopyTextureToBuffer)NEVER(CommandBufferCopyTextureToTexture)
NVN(void,CommandBufferSetRenderTargets,cmd_t *c,int n,const tex_t *const *t,const view_t *const *v,const tex_t *depth,const view_t *dv){      // 常带一张深度贴图，从来不测深度，不管它
    if(n>1)RED("同时画 %d 张",n);p_set_rt *r=put(c,OP_SET_RT,sizeof *r);const tex_t *a=n>0?t[0]:NULL;r->n=a!=NULL;onBoard=0;if(a)r->to=*a,same(a,v?v[0]:NULL),hold(c,onBoard=a->serial);
}
NVN(void,CommandBufferSetViewports,cmd_t *c,int first,int n,const float *v){if(first)RED("用到第 %d 个视口",first);else if(n>0)PUT(OP_VIEWPORT,p_viewport,{v[0],v[1],v[2],v[3]});}
NVN(void,CommandBufferSetScissor,cmd_t *c,int x,int y,int w,int h){PUT(OP_SCISSOR,p_scissor,x,y,w,h);}
NVN(void,CommandBufferSetScissors,cmd_t *c,int first,int n,const int *v){if(first)RED("用到第 %d 个裁剪",first);else if(n>0)PUT(OP_SCISSOR,p_scissor,v[0],v[1],v[2],v[3]);}
NVN(void,CommandBufferSetDepthRanges,cmd_t *c,int first,int n,const float *v){if(n>0&&(v[0]!=0||v[1]!=1))RED("深度范围 %g 到 %g",v[0],v[1]);}
NVN(void,CommandBufferSetPolygonOffsetClamp,cmd_t *c,float k,float u,float most){if(k!=0||u!=0)RED("用到了深度偏移");}
NVN(void,CommandBufferSetDepthBounds,cmd_t *c,uint32_t on,float a,float b){if(ON(on))RED("用到了深度界限");}
NVN(void,CommandBufferSetPrimitiveRestart,cmd_t *c,uint32_t on,int k){if(ON(on))RED("用到了图元重启");}
#define KEEP(which,s) p_bind_state *r=put(c,OP_BIND_STATE,sizeof *r);*r=(p_bind_state){.kind=which};memcpy(r->bytes,s,sizeof *s)
NVN(void,CommandBufferBindBlendState,cmd_t *c,const blend_st *s){KEEP(STATE_BLEND,s);}
NVN(void,CommandBufferBindColorState,cmd_t *c,const color_st *s){KEEP(STATE_COLOR,s);}
NVN(void,CommandBufferBindChannelMaskState,cmd_t *c,const chmask_st *s){KEEP(STATE_MASK,s);}
NVN(void,CommandBufferBindDepthStencilState,cmd_t *c,const ds_st *s){KEEP(STATE_DEPTH,s);}
NVN(void,CommandBufferBindMultisampleState,cmd_t *c,const multi_st *s){if(s->on||s->cover)RED("用到了反走样");}
NVN(void,CommandBufferBindPolygonState,cmd_t *c,const poly_st *s){if(s->cull!=NVN_FACE_NONE||s->mode!=NVN_POLYGON_MODE_FILL||s->offset)RED("没见过的多边形状态：剔 %d 样子 %d 偏移 %d",s->cull,s->mode,s->offset);}
NVN(void,CommandBufferBindProgram,cmd_t *c,const prog_t *p,uint32_t stages){if(stages&3){if(!p)RED("没有着色器就画");PUT(OP_BIND_PROGRAM,p_bind_program,own_prog_record(p),stages&3);}}
// 一个角 24 字节：三个浮点的位置、四个字节的颜色、两个浮点的贴图坐标。画架照死了读，这里核对
NVN(void,CommandBufferBindVertexAttribState,cmd_t *c,int n,const attr_st *s){
    static const attr_st is[3]={{NVN_FORMAT_RGB32F,0,0},{NVN_FORMAT_RGBA8,0,12},{NVN_FORMAT_RG32F,0,16}};if(n<3||memcmp(s,is,sizeof is))RED("没见过的顶点：%d 样",n);
}
NVN(void,CommandBufferBindVertexStreamState,cmd_t *c,int n,const flow_st *s){if(n<1)return;if(s->stride!=24||s->divisor)RED("一个角 %d 字节，隔 %d 个换",s->stride,s->divisor);PUT(OP_BIND_VSTREAM,p_bind_vstream,s->stride);}
NVN(void,CommandBufferBindVertexBuffer,cmd_t *c,int i,uint64_t at,uint64_t size){if(i)RED("用到第 %d 号顶点缓冲",i);else PUT(OP_BIND_VBUF,p_bind_addr,at);}
NVN(void,CommandBufferBindUniformBuffer,cmd_t *c,int stage,int i,uint64_t at,uint64_t size){if(stage!=NVN_SHADER_STAGE_VERTEX||i)RED("第 %d 段用到第 %d 号常量",stage,i);else PUT(OP_BIND_UBO,p_bind_addr,at);}
NVN(void,CommandBufferBindTexture,cmd_t *c,int stage,int i,uint64_t h){
    if(stage!=NVN_SHADER_STAGE_FRAGMENT||i){RED("第 %d 段用到第 %d 号贴图",stage,i);return;}const int n=h&0xfffff;if(n>=picN)die("贴图号码 %d 出界了",n);PUT(OP_BIND_TEX,p_bind_tex,h);hold(c,onTex=pics[n]);
}
// 画、清、搬
NVN(void,CommandBufferClearColor,cmd_t *c,int i,const float *v,int mask){if(mask!=15)RED("只清部分颜色 %#x",mask);hold(c,onBoard);PUT(OP_CLEAR_COLOR,p_clear_color,i,{v[0],v[1],v[2],v[3]});}
static void draw(cmd_t *c,p_draw d){hold(c,onBoard);hold(c,onTex);PUT(OP_DRAW,p_draw,d.prim,d.itype,d.count,d.base,d.ibuf);}      // 上一录留下的贴图，这一录没绑就画，也要钉住
NVN(void,CommandBufferDrawElementsBaseVertex,cmd_t *c,int prim,int itype,int n,uint64_t at,int base){draw(c,(p_draw){prim,itype,n,base,at});}
NVN(void,CommandBufferDrawArrays,cmd_t *c,int prim,int first,int n){draw(c,(p_draw){prim,-1,n,first,0});}
NVN(void,CommandBufferSetCopyRowStride,cmd_t *c,int64_t n){if(n)RED("搬图一行隔 %lld 字节",(long long)n);}
NVN(void,CommandBufferSetCopyImageStride,cmd_t *c,int64_t n){if(n)RED("搬图一张隔 %lld 字节",(long long)n);}
NVN(void,CommandBufferCopyBufferToTexture,cmd_t *c,uint64_t from,const tex_t *t,const view_t *v,const NVNcopyRegion *r,int flags){same(t,v);hold(c,t->serial);PUT(OP_COPY_B2T,p_copy_b2t,from,*t,*r,flags);}
NVN(void,CommandBufferCopyBufferToBuffer,cmd_t *c,uint64_t from,uint64_t to,uint64_t n,int flags){PUT(OP_COPY_B2B,p_copy_b2b,from,to,n);}
// ---------- 队列、同步、窗口 ----------
typedef struct{uint64_t last;}que_t;typedef struct{uint64_t at;int canvas;}sync_t;typedef struct{int n,every,next,crop[4];const tex_t *t[2];}win_t;      // last、at：排在第几；canvas：取画布时给的，第几张加一
FITS(que_t,NVNqueue);FITS(sync_t,NVNsync);FITS(win_t,NVNwindow);FITS(win_t,NVNwindowBuilder);
NOP(QueueBuilderSetDevice)NOP(QueueBuilderSetDefaults)NOP(QueueBuilderSetCommandMemorySize)NOP(QueueBuilderSetControlMemorySize)NOP(QueueBuilderSetComputeMemorySize)NOP(QueueBuilderSetCommandFlushThreshold)NOP(QueueFlush)NOP(SyncFinalize)
NVN(uint32_t,QueueInitialize,que_t *q,const void *b){q->last=0;return 1;}
NVN(void,QueueFinish,que_t *q){line_done(q->last,UINT64_MAX);}      // 搬图的源内容，它一回来就拿去装下一张，所以非等到底不可
NVN(void,QueueFinalize,que_t *q){h_QueueFinish(q);}
NVN(void,QueueSubmitCommands,que_t *q,int n,const uint64_t *h){
    line_owner("交命令");for(int i=0;i<n;i++){tape_t *t=(tape_t*)h[i];if(!t||!t->ready)die("交上来的不是录好的带子 %p",(void*)t);t->ready=0;loose--;q->last=line_ink(t);}
}
NVN(uint32_t,SyncInitialize,sync_t *s,const void *dev){*s=(sync_t){0};return 1;}
NVN(void,QueueFenceSync,que_t *q,sync_t *s,int what,int flags){*s=(sync_t){.at=q->last};}
NVN(uint32_t,SyncWait,const sync_t *s,uint64_t ns){          // 它靠这个收回顶点和命令的内存，放早了画面就花
    return line_done(s->at,0)?NVN_SYNC_WAIT_RESULT_ALREADY_SIGNALED:ns&&line_done(s->at,ns)?NVN_SYNC_WAIT_RESULT_CONDITION_SATISFIED:NVN_SYNC_WAIT_RESULT_TIMEOUT_EXPIRED;
}
NVN(uint32_t,QueueWaitSync,que_t *q,const sync_t *s){if(s->canvas)q->last=line_canvas(s->canvas-1);return 1;}      // 别的都在一条线上，先交的自然先画，不用等
NOP(WindowBuilderSetDevice)NOP(WindowBuilderSetNativeWindow)NOP(WindowFinalize)
NVN(void,WindowBuilderSetDefaults,win_t *w){*w=(win_t){.every=1};}
NVN(void,WindowBuilderSetTextures,win_t *w,int n,const tex_t *const *t){if(n!=2)die("窗口要两张画布，给了 %d 张",n);w->n=n;w->t[0]=t[0];w->t[1]=t[1];}
NVN(void,WindowBuilderSetPresentInterval,win_t *w,int n){w->every=n;}
NVN(uint32_t,WindowInitialize,win_t *w,const win_t *b){*w=*b;w->next=0;return 1;}
NVN(void,WindowSetCrop,win_t *w,int x,int y,int cw,int ch){w->crop[0]=x;w->crop[1]=y;w->crop[2]=cw;w->crop[3]=ch;}
NVN(int,WindowGetPresentInterval,const win_t *w){return w->every;}
NVN(void,WindowSetPresentInterval,win_t *w,int n){w->every=n;if(n!=1)RED("要隔 %d 拍上一回屏",n);}
NVN(uint32_t,WindowAcquireTexture,win_t *w,sync_t *s,int *which){line_pace();*which=w->next;*s=(sync_t){.canvas=w->next+1};w->next=!w->next;return NVN_WINDOW_ACQUIRE_TEXTURE_RESULT_SUCCESS;}
NVN(void,QueuePresentTexture,que_t *q,win_t *w,int i){line_owner("上屏");if(i<0||i>=w->n)die("没有第 %d 张画布",i);line_show(w->t[i],i,w->crop);q->last=line_last();}
// ---------- 设备 ----------
NOP(DeviceBuilderSetDefaults)NOP(DeviceBuilderSetFlags)NOP(DeviceFinalize)NOP(DeviceFinalizeCommandHandle)
NVN(uint32_t,DeviceInitialize,void *d,const void *b){return 1;}
NVN(void,DeviceSetWindowOriginMode,void *d,int m){if(m!=NVN_WINDOW_ORIGIN_MODE_UPPER_LEFT)RED("画面原点不在左上");}
NVN(void,DeviceSetDepthMode,void *d,int m){if(m!=NVN_DEPTH_MODE_NEAR_IS_ZERO)RED("深度近处不是 0");}
NVN(uint64_t,DeviceGetTextureHandle,const void *d,uint32_t tex,uint32_t samp){return tex|(uint64_t)samp<<20;}
NVN(uint64_t,DeviceGetImageHandle,const void *d,uint32_t n){return n;}
NVN(void,DeviceGetInteger,const void *d,int what,int *out){  // 开机问一遍，照主机的答
    switch(what){
        case 0x04:case 0x11:case 0x12:*out=256;break;       // 常量缓冲对齐；号码簿里留给系统的格数，贴图、取样各一
        case 0x0B:case 0x0C:*out=4;break;                   // 变换反馈的两种对齐
        case 0x0F:case 0x10:*out=32;break;                  // 号码簿一格多少字节
        case 0x24:*out=1<<20;break;case 0x25:*out=1<<12;break;      // 号码簿最多几格
        case 0x28:case 0x29:case 0x2A:case 0x32:case 0x3B:case 0x42 ... 0x45:case 0x47 ... 0x4C:case 0x57:*out=1;break;      // 有没有某项功能
        default:RED("问到没答过的设备参数 %#x",what);case 0x5A:*out=0;      // 0x5A：调试层，没有
    }
}
// ---------- 按名字给地址 ----------
static void *door(const char *name);
NVN(void*,DeviceGetProcAddress,const void *d,const char *name){return door(name);}
NVN(uint64_t,Absent,void){                                   // 表里没有的名字都给这一个，不能给空：它拿到就存着，未必叫
    static void *told[16];void *from=__builtin_return_address(0);for(int i=0;i<16;i++){if(told[i]==from)return 0;if(!told[i]){told[i]=from;const module_t *m=module_of(from);LOG("[RED] 画图：叫了没写过的接口，从 %s+%#llx",m?m->name:"?",(unsigned long long)((uint8_t*)from-(m?m->base:NULL)));return 0;}}return 0;
}
#define E(name) {"nvn" #name,(void*)h_##name},
static const struct{const char *name;void *fn;}doors[]={
    E(DeviceGetProcAddress)E(DeviceBuilderSetDefaults)E(DeviceBuilderSetFlags)E(DeviceInitialize)E(DeviceFinalize)E(DeviceSetWindowOriginMode)E(DeviceSetDepthMode)E(DeviceFinalizeCommandHandle)E(DeviceGetTextureHandle)E(DeviceGetImageHandle)E(DeviceGetInteger)
    E(MemoryPoolBuilderSetDevice)E(MemoryPoolBuilderSetDefaults)E(MemoryPoolBuilderSetStorage)E(MemoryPoolBuilderSetFlags)E(MemoryPoolInitialize)E(MemoryPoolFinalize)E(MemoryPoolGetFlags)E(MemoryPoolMap)E(MemoryPoolGetBufferAddress)E(MemoryPoolFlushMappedRange)
    E(BufferBuilderSetDevice)E(BufferBuilderSetDefaults)E(BufferBuilderSetStorage)E(BufferInitialize)E(BufferFinalize)E(BufferGetAddress)E(BufferMap)E(BufferGetMemoryPool)E(BufferFlushMappedRange)E(BufferInvalidateMappedRange)
    E(TextureBuilderSetDevice)E(TextureBuilderSetDefaults)E(TextureBuilderSetFlags)E(TextureBuilderSetTarget)E(TextureBuilderSetFormat)E(TextureBuilderSetWidth)E(TextureBuilderSetHeight)E(TextureBuilderSetDepth)E(TextureBuilderSetLevels)E(TextureBuilderSetStorage)E(TextureBuilderSetSamples)E(TextureBuilderSetStride)E(TextureBuilderSetPackagedTextureLayout)E(TextureBuilderGetStorageSize)E(TextureBuilderGetStorageAlignment)
    E(TextureInitialize)E(TextureFinalize)E(TextureGetFlags)E(TextureGetTarget)E(TextureGetStorageSize)
    E(TextureViewSetDefaults)E(TextureViewSetLevels)E(TextureViewSetLayers)E(TextureViewSetFormat)E(TextureViewSetTarget)E(TextureViewSetSwizzle)E(TextureViewSetDepthStencilMode)
    E(TexturePoolInitialize)E(TexturePoolFinalize)E(TexturePoolRegisterTexture)E(TexturePoolRegisterImage)E(SamplerPoolInitialize)E(SamplerPoolFinalize)E(SamplerPoolRegisterSampler)
    E(SamplerBuilderSetDevice)E(SamplerBuilderSetDefaults)E(SamplerBuilderSetMinMagFilter)E(SamplerBuilderSetWrapMode)E(SamplerBuilderSetLodClamp)E(SamplerBuilderSetLodBias)E(SamplerBuilderSetCompare)E(SamplerBuilderSetBorderColor)E(SamplerBuilderSetMaxAnisotropy)E(SamplerBuilderSetReductionFilter)E(SamplerInitialize)E(SamplerFinalize)
    E(ProgramInitialize)E(ProgramSetShaders)E(ProgramFinalize)
    E(BlendStateSetDefaults)E(BlendStateSetBlendTarget)E(BlendStateSetBlendFunc)E(BlendStateSetBlendEquation)E(ColorStateSetDefaults)E(ColorStateSetBlendEnable)E(ChannelMaskStateSetDefaults)E(ChannelMaskStateSetChannelMask)
    E(DepthStencilStateSetDefaults)E(DepthStencilStateSetDepthTestEnable)E(DepthStencilStateSetDepthWriteEnable)E(DepthStencilStateSetDepthFunc)E(DepthStencilStateSetStencilTestEnable)E(DepthStencilStateSetStencilFunc)E(DepthStencilStateSetStencilOp)
    E(MultisampleStateSetDefaults)E(MultisampleStateSetMultisampleEnable)E(MultisampleStateSetAlphaToCoverageEnable)E(MultisampleStateSetSamples)E(PolygonStateSetDefaults)E(PolygonStateSetCullFace)E(PolygonStateSetPolygonMode)E(PolygonStateSetPolygonOffsetEnables)
    E(VertexAttribStateSetDefaults)E(VertexAttribStateSetFormat)E(VertexAttribStateSetStreamIndex)E(VertexStreamStateSetDefaults)E(VertexStreamStateSetStride)E(VertexStreamStateSetDivisor)
    E(CommandBufferInitialize)E(CommandBufferFinalize)E(CommandBufferSetMemoryCallback)E(CommandBufferSetMemoryCallbackData)E(CommandBufferAddCommandMemory)E(CommandBufferAddControlMemory)E(CommandBufferGetCommandMemoryUsed)E(CommandBufferGetControlMemoryUsed)E(CommandBufferBeginRecording)E(CommandBufferEndRecording)
    E(CommandBufferSetRenderTargets)E(CommandBufferSetViewports)E(CommandBufferSetScissor)E(CommandBufferSetScissors)E(CommandBufferSetDepthRanges)E(CommandBufferSetPolygonOffsetClamp)E(CommandBufferSetDepthBounds)E(CommandBufferSetPrimitiveRestart)E(CommandBufferSetPatchSize)E(CommandBufferSetStencilMask)E(CommandBufferSetStencilRef)E(CommandBufferSetStencilValueMask)E(CommandBufferSetTexturePool)E(CommandBufferSetSamplerPool)E(CommandBufferSetShaderScratchMemory)E(CommandBufferSetTiledCacheAction)E(CommandBufferSetTiledCacheTileSize)E(CommandBufferSetRasterizerDiscard)E(CommandBufferBarrier)
    E(CommandBufferBindBlendState)E(CommandBufferBindColorState)E(CommandBufferBindChannelMaskState)E(CommandBufferBindDepthStencilState)E(CommandBufferBindMultisampleState)E(CommandBufferBindPolygonState)E(CommandBufferBindProgram)E(CommandBufferBindVertexAttribState)E(CommandBufferBindVertexStreamState)E(CommandBufferBindVertexBuffer)E(CommandBufferBindUniformBuffer)E(CommandBufferBindTexture)E(CommandBufferBindStorageBuffer)E(CommandBufferBindImage)E(CommandBufferBeginTransformFeedback)E(CommandBufferEndTransformFeedback)
    E(CommandBufferClearColor)E(CommandBufferClearDepthStencil)E(CommandBufferDrawElementsBaseVertex)E(CommandBufferDrawArrays)E(CommandBufferSetCopyRowStride)E(CommandBufferSetCopyImageStride)E(CommandBufferCopyBufferToTexture)E(CommandBufferCopyBufferToBuffer)E(CommandBufferCopyTextureToBuffer)E(CommandBufferCopyTextureToTexture)
    E(QueueBuilderSetDevice)E(QueueBuilderSetDefaults)E(QueueBuilderSetCommandMemorySize)E(QueueBuilderSetControlMemorySize)E(QueueBuilderSetComputeMemorySize)E(QueueBuilderSetCommandFlushThreshold)E(QueueInitialize)E(QueueFinalize)E(QueueFlush)E(QueueFinish)E(QueueSubmitCommands)E(QueueFenceSync)E(QueueWaitSync)E(QueuePresentTexture)
    E(SyncInitialize)E(SyncFinalize)E(SyncWait)E(WindowBuilderSetDevice)E(WindowBuilderSetNativeWindow)E(WindowBuilderSetDefaults)E(WindowBuilderSetTextures)E(WindowBuilderSetPresentInterval)E(WindowInitialize)E(WindowFinalize)E(WindowAcquireTexture)E(WindowGetPresentInterval)E(WindowSetPresentInterval)E(WindowSetCrop)
    E(Absent)};                                              // 末一个是占位的，名字谁也不会问到
const int nvn_doors=sizeof doors/sizeof *doors;void *nvn_door(int i){return doors[i].fn;}      // Windows 上要挨个登记调用约定（port/win/left.c）
static void *door(const char *name){for(int i=0;i<nvn_doors-1;i++)if(!strcmp(doors[i].name,name))return doors[i].fn;return doors[nvn_doors-1].fn;}      // 只在开机问一千来次
// ---------- 从原版系统库手里接过来的 ----------
#define OURS "画图、上屏由我们自己管"
static uint64_t token[2];                                    // 显示器、图层、窗口都不用，它只看给没给
HLE_FORCE("nvnBootstrapLoader",OURS,void*,nvn_bootstrap,const char *name){return door(name);}
HLE_FORCE("_ZN2nv18InitializeGraphicsEPvm",OURS,void,nv_InitializeGraphics,void *mem,uint64_t size){}      // 给显卡驱动的 8 MB，用不上
HLE_FORCE("_ZN2nn2vi10InitializeEv",OURS,void,vi_Initialize,void){}
HLE_FORCE("_ZN2nn2vi8FinalizeEv",OURS,void,vi_Finalize,void){}
HLE_FORCE("_ZN2nn2vi18OpenDefaultDisplayEPPNS0_7DisplayE",OURS,Result,vi_OpenDefaultDisplay,void **out){*out=token;return RES_OK;}
HLE_FORCE("_ZN2nn2vi12CloseDisplayEPNS0_7DisplayE",OURS,void,vi_CloseDisplay,void *d){}
HLE_FORCE("_ZN2nn2vi11CreateLayerEPPNS0_5LayerEPNS0_7DisplayE",OURS,Result,vi_CreateLayer,void **out,void *d){*out=token;return RES_OK;}
HLE_FORCE("_ZN2nn2vi12DestroyLayerEPNS0_5LayerE",OURS,void,vi_DestroyLayer,void *l){}
HLE_FORCE("_ZN2nn2vi15GetNativeWindowEPPvPNS0_5LayerE",OURS,Result,vi_GetNativeWindow,void **out,void *l){*out=token;return RES_OK;}
