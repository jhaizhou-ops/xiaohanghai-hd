// 移硬币 1b910：五枚从左到右放在 +0x268；每枚 +0x80 原来的号（单双就是正反），+0x88 在第几格（-4…8），+0x30 原来的横坐标（不显示就不会变）。
// +0x258 选中哪一对，+0x260、+0x264 左右各能跨过几枚，+0x290 动作还剩几拍
static int coinLit;
#define COIN(i) (*(uint8_t**)(denView+0x268+(i)*8))
void coin_read(CoinState *s){
    for(int i=0;i<5;i++){s->id[i]=*(int*)(COIN(i)+0x80);s->slot[i]=*(int*)(COIN(i)+0x88);}
    s->pair=*(int*)(denView+0x258);s->left=*(int*)(denView+0x260);s->right=*(int*)(denView+0x264);s->busy=*(int*)(denView+0x290)>=0;
}
static void coinFrame(void){                               // 讲玩法时原程序直接改格号、弹选框；这里照着摆。选框的横坐标就抄自它框住的那一对的头一枚
    if(!denView||dOn)return;static int was[5],lit;const uint8_t *box=*AT(uint8_t**,0x5496a8)+0x268;int now=-1;
    if(coinLit)for(int i=0;i<4;i++)if(*(int64_t*)(COIN(i)+0x30)==*(int64_t*)(box+0x30))now=i;
    if(!den.n){den.n=5;for(int i=0;i<5;i++){const int k=*(int*)(COIN(i)+0x80);was[k]=99;den.p[k].skin=k&1?SKIN_SILVER:SKIN_GOLD;den.p[k].alpha=1;}lit=-1;}
    for(int i=0;i<5;i++){const int k=*(int*)(COIN(i)+0x80),s=*(int*)(COIN(i)+0x88),up=now>=0&&(i==now||i==now+1);
        if(was[k]!=s)den_go(k,was[k]==99?GO_STAY:GO_HOP,s-2,0,0,0,.55f);
        else if(up!=(lit>=0&&(i==lit||i==lit+1)))den_go(k,GO_HELD,s-2,up?.32f:0,0,0,0);
        was[k]=s;}
    lit=now;
}
static void coinShow(uint8_t *v){(void)v;denBeat=0x290;DEN_EDIT den.lesson=1;}
static void coinMark(uint8_t *box,int64_t *r,int a,void *b,int64_t c){CALL(void,0x41e0,void*,void*,int,void*,int64_t)(box,r,a,b,c);denOut(box);*(int64_t*)(box+0x30)=r[0];coinLit=1;}   // 讲玩法时的选框：只记框住谁
static void coinUnmark(void *box){coinLit=0;CALL(void,0x4200,void*)(box);}
