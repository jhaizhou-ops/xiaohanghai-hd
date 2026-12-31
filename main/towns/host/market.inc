// The plaza is the game's own menu. Its state is read from memory (lb_plaza)
// and drives only the art. No inputs or transactions are issued by this layer.
#include "../ports/assets.inc"
#include "../ports/coast/stalls.inc"
// 重绘人物走一个周期在画面上迈多远：图集参数表第 role 行第 4 项的后两个字节，骨架单位的一百倍。
static float strideOf(id<MTLTexture> sheet,int role,float size){
    unsigned char v[4];
    pack_cell(sheet,4,role,v);
    return (v[2]*256+v[3])*.01f*1.82f*size;
}
#include "passer.inc"
static id<MTLComputePipelineState> marketScene;
static int marketVariant=-1;                              // 当前布局，-1 用里斯本 / 北方三城自己的画
// 游戏的广场是一张挖了椭圆洞的皮面盖在旧店铺上，信息板、对话框再盖在皮面上。整幅广场我们自己画：
// 皮面连同它底下的旧店铺都换成透明，只留对话框。还回空表示这一张不归广场管。
static id<MTLTexture> marketBackdrop(uint64_t serial){
    TownShot *s=town_shot();LBPlaza z;
    if(!s||s->plaza||town->market<1)return nil;
    static LBPlaza kept;static uint64_t until;const uint64_t now=s->frame;   // 离开时原程序先清掉状态，那一帧却还画着皮面：刚离开的两帧照旧当广场
    if(lb_plaza(&z)){kept=z;until=now+2;}else if(now<=until&&now+2>=until)z=kept;else return nil;
    if(lb_pic(serial,LB_SCREEN)==LB_HIDE){s->plaza=1;s->stalls=z;}
    return town_clear();
}
// 广场上的主角各港共用一套。读了别人的档就换一套；还没出图的先由拉斐尔顶着
static BOOL captainOpen(Town *town){
    static const char *const NAME[]={"rafael","hodram","lilu","huamei","saeki","udin","tiya"};
    const int who=lb_hero();if(town->captain&&town->captainWho==who)return YES;
    char at[80];snprintf(at,sizeof at,"../../towns/ports/crowd/%s.pack",who>0&&who<7?NAME[who]:*NAME);
    town_drop(town,town->captain);town->captain=crowdSheet(town,access(at,R_OK)?*NAME:NAME[who>0&&who<7?who:0]);town->captainWho=who;return town->captain!=nil;
}
static BOOL market_open(Town *town){
    if(town->market)return town->market>0;
    town->market=-1;
    if(!marketScene){
        NSError *er=nil;
        id<MTLLibrary> lib=town_lib("plaza",&er);
        marketScene=lib?town_pipe(lib, @"praca", &er):nil;
        if(!marketScene){MLOG("[square] compile %s",er.description.UTF8String);return NO;}
    }
    captainOpen(town);
    if(!(town->errands=town_pack(town,"../../towns/assets/errands.pack")))MLOG("[square] missing errands");
    if(!town->city){                                      // 里斯本的广场是自己的画
        town->marketWall=town_pack(town,"../../towns/square/praca.pack");
        town->marketSigns=town_pack(town,"../../towns/assets/shops.pack");
    }
    if(!town->captain||(!town->city&&(!town->marketWall||!town->marketSigns))){MLOG("[square] missing art");return NO;}
    town->market=1;
    MLOG("[square] art ready");return YES;
}
// 里斯本和北方三城的画里货品是画死的，店铺和开局一致才用；其余一律按当前店铺取布局。
static BOOL paintedSquare(unsigned city,const LBPlaza *z){
    static const struct{int port,n;unsigned char goods[4];}painted[]={
        {11,4,{21,6,49,52}},{2,3,{34,3,66}},{7,2,{36,20}},{0,3,{28,2,49}},
    };
    for(unsigned i=0;i<sizeof painted/sizeof*painted&&!mappedPort(city);i++)if(painted[i].port==z->port&&painted[i].n==z->count){
        int j=0;while(j<z->count&&painted[i].goods[j]==z->goods[j])j++;
        return j==z->count;
    }
    return NO;
}
static BOOL northernSquare(unsigned city,int k){return (k>=0?counterTone(k):0)!=1&&(city!=PORT_LEGACY||k>=0);}      // 里斯本加盖后仍走自己的画法和主角
static void folkOf(unsigned city,int k,char name[40]){snprintf(name,40,"%sPlaza",!northernSquare(city,k)?"iberia":k>=0&&*counterAt(k)->wardrobe?counterAt(k)->wardrobe:"north");}
// 刚进城就把这座广场要的几张备上，不然头一回进广场在上屏那条线里现解，画面和手都停在那儿。只有 Windows 要：那边显卡不认手机贴图，
// 光人物一张就要解成 250 兆，停三四百毫秒；别处原样交给显卡，备不备都是四十毫秒，不去广场的倒要白占二十多兆
static void square_ahead(Town *town){
#ifdef _WIN32
    LBPlaza z;if(!lb_plaza_soon(&z))return;
    const int k=paintedSquare(town->city,&z)?-1:findCounterSet(&z);char name[96],folk[40];folkOf(town->city,k,folk);
    NSMutableArray *a=[NSMutableArray arrayWithObject:[NSString stringWithFormat:@"../../towns/ports/crowd/%s.pack",folk]];
    if(k>=0){facadeOf(k,name);[a addObjectsFromArray:@[[NSString stringWithFormat:@"../../towns/ports/%s.pack",name],@"../../towns/ports/coast/stalls.pack",[NSString stringWithFormat:@"../../towns/ports/coast/signs/%s.pack",k==COAST_ROWS?"kind0":counterAt(k)->key]]];}
    larder_fill(a);MLOG("[square] ahead P%02d goods %d %d %d %d %d",z.port,z.goods[0],z.goods[1],z.goods[2],z.goods[3],z.goods[4]);
#endif
}
// 一趟画两张：广场本身（人、货、光），和挂在上面的店招、菱形标记（透明底）。par 的后三个：这一步几帧、看得见的左右边
static BOOL market_draw(Town *town,unsigned slot,float *par,float cardLeft){
    unsigned city=(unsigned)par[20];
    unsigned k=(unsigned)marketVariant;
    int tone=marketVariant>=0?counterTone(marketVariant):0;
    BOOL north=northernSquare(city,marketVariant);
    const CounterSet *layout=NULL;
    if(marketVariant>=0){
        if(!counterOpen(town,k))return NO;
        layout=counterAt(k);
    }
    if(!captainOpen(town))return NO;
    // 店主和顾客在同一张当地图集里，只留当前这一张。
    char name[40];folkOf(city,marketVariant,name);
    if(strcmp(town->folkName,name)){
        town_drop(town,town->folk);*town->folkName=0;
        town->folk=crowdSheet(town,name);
        if(!town->folk)return NO;
        strcpy(town->folkName,name);
    }
    if(!town->marketPreview[slot])town->marketPreview[slot]=air_texture(town,1920,1080,MTLPixelFormatRGBA8Unorm,NULL);
    if(!town->marketBoards[slot])town->marketBoards[slot]=air_texture(town,1920,1080,MTLPixelFormatRGBA8Unorm,NULL);
    id<MTLTexture> clean=town->marketPreview[slot],dst=town->marketBoards[slot];
    if(!clean||!dst)return NO;
    @autoreleasepool{
        id<MTLComputeCommandEncoder> e=[gate_page() computeCommandEncoder];
        [e setTexture:clean atIndex:1];
        id<MTLTexture> boards=layout?town->boards:north?town->signs:town->marketSigns;
        [e setTexture:layout?town->facade:north?town->plate[3]:town->marketWall atIndex:2];
        [e setTexture:boards atIndex:3];
        [e setTexture:layout?town->stockSheet:boards atIndex:8];
        [e setTexture:town->folk atIndex:4];[e setTexture:dst atIndex:5];
        [e setTexture:town->captain atIndex:7];
        float scene[120]={0};
        memcpy(scene,par,24*sizeof(float));
        if(north){
            const PortSpec *spec=&portSpec[city];
            memcpy(scene+24,spec->centers,sizeof(spec->centers));
            memcpy(scene+28,spec->shelf,sizeof(spec->shelf));
            scene[32]=spec->baseline;
            scene[33]=spec->feet;
            scene[34]=spec->count;
        }
        if(layout){
            scene[20]=north?PORT_COAST:0;
            memcpy(scene+24,layout->centers,4*sizeof(float));scene[68]=layout->centers[4];
            for(int j=0;j<4;j++)scene[28+j]=layout->shelf;
            scene[32]=layout->sign;scene[33]=layout->feet;scene[34]=layout->stalls;
            memcpy(scene+36,layout->stock,4*sizeof(float));scene[70]=layout->stock[4];
            memcpy(scene+40,layout->secondary,4*sizeof(float));scene[71]=layout->secondary[4];
            scene[72]=par[24];scene[74]=tone;
            float gap=1200;for(unsigned j=1;j<layout->stalls;j++)gap=fminf(gap,layout->centers[j]-layout->centers[j-1]);
            scene[73]=fminf(1.f,(gap-10.f)/250.f);           // 店挨得近，招牌跟着收窄
            scene[75]=layout==&liveSet?fmaxf(0.f,layout->centers[layout->stalls-1]+liveHalf*.963f*scene[73]-cardLeft):0;   // 最右一块不压情报牌
            scene[44]=layout->offset;scene[45]=north?layout->plate+1:0;
            // Same harbour painting, different opening beat and local pairs.
            scene[46]=atoi(layout->key+1);
            memcpy(scene+48,layout->guests,sizeof layout->guests);
        }
        const BOOL plain=!north;                           // 里斯本自己的画法，地面窄一些
        const float lane[6]={plain?942:1004,plain?986:1034,plain?1:1.13f,plain?1.05f:1.17f,plain?960:985,plain?1.02f:1.105f};
        const int nth=layout?atoi(layout->key+1):city;_Static_assert(83+WALKERS*sizeof(Walker)/4<=120,"scene");
        scene[82]=ringWalk(town,(Walker*)(scene+83),plain?11:nth,plain?par[0]+scene[46]*3.753f:par[21],lane,par[25],par[26],plain?fminf(par[30],1230):par[30],par[4]);     // 里斯本右边是近处的房子，人到墙根为止
        ringPoint(scene+76,lane[4],lane[5],par[28],par[25]);
        scene[79]=par[29];scene[80]=ring.depth;scene[81]=ring.alpha;
        [e setBytes:scene length:sizeof(scene) atIndex:0];
        [e setComputePipelineState:own_pipe(@"plaza",@"praca",(float[]){scene[20],scene[45],scene[74],scene[34],scene[32]>0},5)?:marketScene];
        [e dispatchThreads:MTLSizeMake(1920,1080,1) threadsPerThreadgroup:MTLSizeMake(16,16,1)];
        [e endEncoding];
        ringFight(town,clean,plain?960:985,(plain?1.02f:1.105f)*129,plain?1230:par[27],plain,par[25]);
    }
    return YES;
}
