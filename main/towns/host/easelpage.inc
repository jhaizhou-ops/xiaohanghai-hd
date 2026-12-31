// 画纹章那一页（play/crest）接到上屏和触摸。由 town.m 包含一次
static id<MTLTexture> crest_present(id<MTLTexture> src){
    if(!crest_page_on())return src;const Screen *s=shell_screen();return crest_page_draw(g_queue,^id<MTLLibrary>{NSError *e=nil;id<MTLLibrary> l=town_lib("crest",&e);if(!l)MLOG("[纹章] 着色器 %s",e.description.UTF8String);return l;},s,density(s),now_ns()*1e-9,src);
}
// 捏船那一页（forge/bench）：三维那一张垫底，日志那一页的字和纸叠在上面
extern _Atomic int pcOn;                                    // ui/logbook/pinch.h
static id<MTLTexture> bench_present(void){if(!bench_on())return nil;const Screen *s=shell_screen();id<MTLTexture> t=bench_draw((int)lroundf(s->w),(int)lroundf(s->h),now_ns()*1e-9);return atomic_load(&pcOn)?t:nil;}
typedef struct{uint32_t id;float x,y;}Fingertip;            // 和宿主的 dm_touch 一样
static void penned(int bench,uint32_t id,int kind,float x,float y,double t){if(bench)bench_touch((int)(id&0xffffff),kind,x,y,t);else crest_page_touch(id,kind,x,y,0,t);}
// 每一根手指都单独报。开页那一下还没抬起来的手指不算
int crest_fingers(const Fingertip *in,int n){
    static Fingertip was[10];static int many,stale_[10];const int bench=bench_on(),on=crest_page_on()||bench;Fingertip now[10];int st[10],m=0;const double t=now_ns()*1e-9;
    for(int i=0;i<n&&m<10;i++){int k=-1;for(int j=0;j<many;j++)if(was[j].id==in[i].id)k=j;const int old=k>=0?stale_[k]:!on;if(on&&!old){if(k<0)penned(bench,in[i].id,CREST_DOWN,in[i].x,in[i].y,t);else if(was[k].x!=in[i].x||was[k].y!=in[i].y)penned(bench,in[i].id,CREST_MOVE,in[i].x,in[i].y,t);}now[m]=in[i];st[m++]=old;}
    for(int j=0;j<many;j++){int still=0;for(int i=0;i<m;i++)still|=now[i].id==was[j].id;if(!still&&on&&!stale_[j])penned(bench,was[j].id,CREST_UP,was[j].x,was[j].y,t);}
    memcpy(was,now,sizeof was);memcpy(stale_,st,sizeof stale_);many=m;return on&&!bench;                                     // 捏船那一页底下的纸归日志收，手指两边都看得见：落在纸上的船那边不理
}
