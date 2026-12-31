// 右侧情报牌与日期条。游戏每帧先画底板、再画文字层，尺寸相同：底板换成全透明的，文字层换成我们画好的牌。
extern _Atomic int lbPanelVer[2];extern void lb_panel_lend(int,void (^)(const void*,int,int));      // 锁着借来看一眼，当场传进贴图
static id<MTLTexture> lbTex[2][4],lbBackTex[3];static int lbTexSeen[2],lbBackSeen;       // 牌、日期条各四张轮着用，正在显示的那张不会被改写；选港页的底层三张。用到才开
static void lbTexRest(void){for(int k=0;k<2;k++)shed(lbTex[k],4),lbTexSeen[k]=0;shed(lbBackTex,3);lbBackSeen=0;}      // 离开城：都还掉，回来头一格再开
static id<MTLTexture> lbCard(int k){
    static int at[2];int ver=atomic_load(&lbPanelVer[k]);if(!ver)return nil;
    if(ver!=lbTexSeen[k]){lbTexSeen[k]=ver;at[k]=(at[k]+1)%4;id<MTLTexture> __strong *to=&lbTex[k][at[k]];
        lb_panel_lend(k,^(const void *b,int W,int H){id<MTLTexture> t=*to;if(t.width!=W||t.height!=H){MTLTextureDescriptor *d=[MTLTextureDescriptor texture2DDescriptorWithPixelFormat:MTLPixelFormatRGBA8Unorm width:W height:H mipmapped:NO];d.storageMode=MTLStorageModeShared;*to=t=[g_dev newTextureWithDescriptor:d];}
            [t replaceRegion:MTLRegionMake2D(0,0,W,H) mipmapLevel:0 withBytes:b bytesPerRow:(NSUInteger)W*4];});}
    return lbTex[k][at[k]];
}
extern _Atomic int lbBackVer;extern void lb_back_lend(void (^)(const void*,int,int));
static id<MTLTexture> lbBack(void){                         // 选港页的底层：和页面同一张图，对话、菜单压在它上面
    id<MTLTexture> __strong *T=lbBackTex;static int at;int ver=atomic_load(&lbBackVer);if(!ver)return nil;
    if(ver!=lbBackSeen){lbBackSeen=ver;at=(at+1)%3;const int i=at;lb_back_lend(^(const void *b,int w,int h){if(T[i].width!=w||T[i].height!=h){MTLTextureDescriptor *d=[MTLTextureDescriptor texture2DDescriptorWithPixelFormat:MTLPixelFormatRGBA8Unorm width:w height:h mipmapped:NO];d.storageMode=MTLStorageModeShared;T[i]=[g_dev newTextureWithDescriptor:d];res_add(T[i]);}
            [T[i] replaceRegion:MTLRegionMake2D(0,0,w,h) mipmapLevel:0 withBytes:b bytesPerRow:(NSUInteger)w*4];});}
    return T[at];
}
// 海上值班（watch.h）：原程序先画后台图、再整张拷到前台图。底子抽空以后后台图是干净透明的，前台图还留着旧画，所以送出去的一律用后台图。
extern _Atomic int lbGlass;static _Atomic int lbDraws[64];
static id<MTLTexture> lbBare(id<MTLTexture> t){             // 平静的一帧里只有两次整屏：后台→前台、前台→屏幕，趁这时认出谁是谁
    static uint64_t was;static int n;static __weak id<MTLTexture> a,b,x,y;          // 弱引用：城里睡下时画布会放掉，只记地址的话，新画布碰巧落在旧地址上就会交出一张死图
    uint64_t f=atomic_load(&g_cur_frame);int glass=atomic_load(&lbGlass);
    if(f!=was){if(!glass&&n==2&&x!=y)a=x,b=y;was=f;n=0;}if(++n==1)x=t;else if(n==2)y=t;
    return glass&&a&&t==b?a:nil;
}
static id<MTLTexture> lbPanel(id<MTLTexture> t){
    static int part;static uint64_t frame;
    {static uint64_t f;uint64_t now=atomic_load(&g_cur_frame);if(now!=f)f=now,atomic_store(&lbDraws[now%64],0);atomic_fetch_add(&lbDraws[now%64],1);}
    int w=(int)t.width,h=(int)t.height;if(t.pixelFormat!=MTLPixelFormatRGBA8Unorm)return nil;
    if(w==1918&&h==1078)return lbBack();
    if(w==1920&&h==1080){id<MTLTexture> bare=lbBare(t);if(bare)return bare;}
    if(w==700&&h==88)return lbCard(1);if(w!=708||h!=936||!atomic_load(&lbPanelVer[0]))return nil;
    uint64_t f=atomic_load(&g_cur_frame);if(f!=frame){frame=f;part=0;}
    return part++%2?lbCard(0):town_clear();
}
extern _Atomic int lbGiftVer[2];extern void lb_gift_copy(int,void*);extern int lb_pic(uint64_t serial,int pack);
static id<MTLTexture> lbGift(uint64_t serial){              // 剧情里的宝物卡片、得到东西时的小图：gift.h 画的，按贴图来历认
    const int k=lb_pic(serial,LB_GIFT)>=0?0:lb_pic(serial,LB_GIFTPIC)>=0?1:-1;if(k<0)return nil;static id<MTLTexture> T[2][3];static int seen[2],at[2];const int n=k?300:660,ver=atomic_load(&lbGiftVer[k]);
    if(ver!=seen[k]){seen[k]=ver;at[k]=(at[k]+1)%3;if(!T[k][at[k]]){MTLTextureDescriptor *d=[MTLTextureDescriptor texture2DDescriptorWithPixelFormat:MTLPixelFormatRGBA8Unorm width:n height:n mipmapped:NO];d.storageMode=MTLStorageModeShared;T[k][at[k]]=[g_dev newTextureWithDescriptor:d];res_add(T[k][at[k]]);}
        void *b=malloc(n*n*4);lb_gift_copy(k,b);[T[k][at[k]] replaceRegion:MTLRegionMake2D(0,0,n,n) mipmapLevel:0 withBytes:b bytesPerRow:n*4];free(b);}
    return T[k][at[k]];
}
