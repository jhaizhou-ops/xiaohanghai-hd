// Goods and store order are data, separate from the painted geography.
// Duplicate stock keys may share a layout if they have identical offerings.
#include "coast/index.h"
#include "coast/kinds.h"
#include "rows/rows.h"
static CounterSet liveSet;                                // 店铺和开局不同时现拼的一份，编号 COAST_ROWS
static const GrownRow *liveRow;                          // 加盖过店面的那张底图，NULL 用原来的
static int livePort,liveCount,liveGoods[5],liveKind[5];static unsigned liveSerial;   // 每现拼一份加一
static float liveHalf;                                    // 最右一块招牌的半宽
static const CounterSet *counterAt(int k){return k==COAST_ROWS?&liveSet:counterSets+k;}
static id<MTLTexture> liveBoards(Town *town){              // 招牌加“离开广场”，从通用招牌按行拷
    id<MTLTexture> t=town_pack(town,"../../towns/ports/coast/signs/kind0.pack");
    for(int j=0;t&&j<liveCount;j++){                      // 第 4 行是“离开广场”，第五家店放第 5 行
        int k=liveKind[j];char path[64];snprintf(path,sizeof path,"../../towns/ports/coast/signs/kind%d.pack",k/4);
        size_t n=0;uint8_t *d=pack_bytes(path,&n);
        if(!d||n!=260*504*4){pack_drop(d);town_drop(town,t);return nil;}
        const uint8_t *a=d+260*4*84*(k%4)+260*4*42+3;for(int x=130;j==liveCount-1&&x<260;x++)if(a[x*4]>40)liveHalf=x-130;
        [t replaceRegion:MTLRegionMake2D(0,84*(j==4?5:j),260,84) mipmapLevel:0 withBytes:d+260*4*84*(k%4) bytesPerRow:1040];
        pack_drop(d);
    }
    return t;
}
// 没有自己门面的港口：开局没有广场的九个，和画里货品画死的四个（店铺变了时用），借同地区的一套。
static int likePort(int port){
    static const unsigned char like[][2]={{0,6},{2,5},{7,4},{11,13},{86,65},{87,19},{88,3},{89,55},{90,6},{92,24},{94,57},{95,59},{96,64}};
    for(unsigned i=0;i<sizeof like/2;i++)if(like[i][0]==port)return like[i][1];
    return port;
}
static const char *leaf(const char *f){const char *a=strrchr(f,'/');return a?a+1:f;}
static const GrownRow *grown(const char *base,int n){
    for(unsigned i=0;i<sizeof grownRows/sizeof*grownRows;i++)if(grownRows[i].stalls==n&&!strcmp(grownRows[i].base,base))return grownRows+i;
    return NULL;
}
// 同一座广场随店数变：比原画多，用这栋楼自己加盖了店面的那张；比原画少，用后面几间上了门板的那张（ports/rows）。
// 店铺和开局完全一致时仍用原画。返回 -1 表示这座广场画不出来。
static int findCounterSet(const LBPlaza *z){
    int n=z->count;
    if(n<1||n>5)return -1;
    for(int j=0;j<n;j++)if(z->goods[j]>=105||z->kind[j]<0||z->kind[j]>18)return -1;
    const char *city=z->port==11?"lisbon":z->port==2?"ams":z->port==7?"sto":z->port==0?"lon":NULL;
    const CounterSet *own=NULL;int at=likePort(z->port);
    for(int k=0;k<COAST_ROWS&&!own;k++)if(atoi(counterSets[k].key+1)==at){
        own=counterSets+k;
        BOOL same=at==z->port&&(int)own->stalls==n;
        for(int j=0;same&&j<n;j++)same=(int)own->stock[j]==wareOf[z->goods[j]];
        if(same)return k;
    }
    if(!own)return -1;
    if(liveSet.key&&livePort==z->port&&liveCount==n&&!memcmp(liveGoods,z->goods,n*sizeof(int)))return COAST_ROWS;
    const GrownRow *row=city?grown(city,n):NULL;
    if(!row&&(int)own->stalls!=n){
        row=grown(leaf(own->facade),n);
        if(!row)return -1;
    }
    static char key[8];snprintf(key,sizeof key,"P%02d",z->port);
    liveSet=*own;liveSet.key=key;liveRow=row;livePort=z->port;liveCount=n;memcpy(liveGoods,z->goods,n*sizeof(int));memcpy(liveKind,z->kind,n*sizeof(int));liveSerial++;
    if(row){
        liveSet.facade=row->base;liveSet.stalls=n;liveSet.shelf=row->shelf;liveSet.sign=row->sign;liveSet.feet=row->feet;liveSet.offset=row->offset;
        if(row->tone)liveSet.wardrobe="";
        memcpy(liveSet.centers,row->centers,sizeof row->centers);memcpy(liveSet.guests,row->guests,sizeof row->guests);
    }
    for(int j=0;j<n;j++){liveSet.stock[j]=wareOf[z->goods[j]];liveSet.secondary[j]=sideOf[wareOf[z->goods[j]]];}
    MLOG("[square] live %s on %s%s, %d shops",key,liveSet.facade,row?" grown":"",n);
    return COAST_ROWS;
}
static int counterTone(int k){return k==COAST_ROWS&&liveRow?liveRow->tone:0;}   // 1 里斯本 2 阿姆斯特丹 3 斯德哥尔摩 4 伦敦：沿用那张原画的光色
static void facadeOf(unsigned k,char name[96]){
    if(k==COAST_ROWS&&liveRow)snprintf(name,96,"rows/%s_%d",liveRow->base,liveRow->stalls);
    else snprintf(name,96,"coast/%s",counterAt(k)->facade);
}
// 眼前这座广场的底图和招牌各留一张，换了店面就换掉
static BOOL counterOpen(Town *town,unsigned k){
    if(k>COAST_ROWS)return NO;
    const CounterSet *layout=counterAt(k);char name[96],path[156];
    if(k==COAST_ROWS)snprintf(name,sizeof name,"live%u",liveSerial);else snprintf(name,sizeof name,"%s",layout->key);
    if(strcmp(name,town->boardsName)){
        town_drop(town,town->boards);*town->boardsName=0;
        snprintf(path,sizeof path,"../../towns/ports/coast/signs/%s.pack",layout->key);
        town->boards=k==COAST_ROWS?liveBoards(town):town_pack(town,path);
        if(!town->boards)return NO;
        strcpy(town->boardsName,name);
    }
    facadeOf(k,name);
    if(strcmp(name,town->facadeName)){
        town_drop(town,town->facade);*town->facadeName=0;
        snprintf(path,sizeof path,"../../towns/ports/%s.pack",name);
        town->facade=town_pack(town,path);
        if(!town->facade)return NO;
        strcpy(town->facadeName,name);
    }
    if(!town->stockSheet)town->stockSheet=town_pack(town, "../../towns/ports/coast/stalls.pack");
    return town->stockSheet!=nil;
}
