// 拿硬币 be160：+0x170 几枚，+0x178 起一枚一个指针；每枚 +0xd0 状态，+0xd8、+0xe0 原来散在哪。+0x204 轮到自己。窗口在原函数的栈上，出来就没了
static signed char nimWho[NIM_MOST];static float nimHome[NIM_MOST][2];
#define NIM(i) (*(uint8_t**)(denView+0x178+(i)*8))
void nim_read(NimState *s){s->n=*(int*)(denView+0x170);s->mine=denView[0x204];for(int i=0;i<s->n;i++){s->state[i]=*(int*)(NIM(i)+0xd0);s->x[i]=nimHome[i][0];s->z[i]=nimHome[i][1];}}
static void nimFrame(void){
    if(!denView)return;static int was[NIM_MOST],lit,taken[2];const int n=*(int*)(denView+0x170),mine=denView[0x204];
    if(!den.n){den.n=n+1;lit=-1;taken[0]=taken[1]=0;for(int i=0;i<n;i++){DenPiece *p=den.p+i;p->skin=den_rnd(i+n,3)<.5f?SKIN_GOLD:SKIN_SILVER;p->alpha=0;was[i]=0;den_go(i,GO_STAY,1.6f+.15f*(i%5),1.2f,3.3f,0,0);}den.p[n].skin=SKIN_BOTH;}   // 钱先攥在他手里
    int hand[2]={0,0};
    for(int i=0;i<n;i++){const int s=*(int*)(NIM(i)+0xd0),up=den.focus==i&&s<3;const float x=nimHome[i][0],z=nimHome[i][1];
        if(s==2&&was[i]!=2)nimWho[i]=!mine;const int w=nimWho[i],k=s==2?hand[w]++:0;
        if(s!=was[i]){
            if(s<2){den.p[i].alpha=1;den_go(i,GO_HOP,x,0,z,was[i]?0:.05f*i,was[i]?.5f:.95f);}
            else if(s==2)den_go(i,GO_HOP,w?1.0f+k*1.02f:-1.05f+k*1.05f,0,w?2.55f:-2.05f,0,w?.7f:.5f);          // 自己拿的摆到跟前，他拿的挪到他手边
            else{const int t=taken[w]++;den_go(i,GO_HOP,(w?5.6f:-6.3f)+.05f*sinf(t*2.4f),t*.0705f,(w?2.45f:-2.0f)+.05f*cosf(t*1.7f),.08f*k,.6f);}   // 收走的一枚枚码起来，谁拿了几枚看得见
            was[i]=s;
        }else if(s==1&&up!=(lit==i))den_go(i,GO_HELD,x,up?.2f:0,z,0,0);
    }
    lit=den.focus;
}
static void nimShow(uint8_t *v){                           // 位置照原程序随机撒的，只把压着的推开
    const int n=*(int*)(v+0x170);
    for(int i=0;i<n;i++){const uint8_t *c=*(uint8_t**)(v+0x178+i*8);nimHome[i][0]=(*(int64_t*)(c+0xd8)-912)/96.f*1.05f;nimHome[i][1]=.75f+(436-*(int64_t*)(c+0xe0))/96.f*.55f;nimWho[i]=0;}
    for(int k=0;k<200;k++)for(int i=0;i<n;i++){for(int j=0;j<n;j++)if(j!=i){const float x=nimHome[i][0]-nimHome[j][0]+(i-j)*1e-4f,z=nimHome[i][1]-nimHome[j][1],d=hypotf(x,z)+1e-4f,m=1.13f;if(d<m){nimHome[i][0]+=x/d*(m-d)*.3f;nimHome[i][1]+=z/d*(m-d)*.3f;}}
        nimHome[i][0]=fmaxf(-5.2f,fminf(5.2f,nimHome[i][0]));nimHome[i][1]=fmaxf(-.9f,fminf(1.75f,nimHome[i][1]));}
}
static int nimToss(int n){                                 // 掷硬币定谁先：不到一半是自己先，正面朝上
    const int r=CALL(int,0x8c4e0,int)(n),c=den.n-1;DEN_EDIT{den.p[c].alpha=1;den.p[c].turn=r>=50;den_go(c,GO_TOSS,0,0,-1.9f,0,1.15f);}
    for(int i=0;i<52&&lb_pump();i++);DEN_EDIT den.p[c].alpha=0;return r;
}
// 对手拿完、自己拿定，原程序都要等每枚“正在挪”（+0xe8）清掉。那是硬币自己的拍子清的，撤下来就不走了，替它数：+0x110 第几拍，+0x114 一共几拍
static void nimBeat(void *m){if(denView)for(int i=0,n=*(int*)(denView+0x170);i<n;i++){uint8_t *c=NIM(i);if(c[0xe8]&&++*(int*)(c+0x110)>=*(int*)(c+0x114))c[0xe8]=0;}CALL(void,0x171a00,void*)(m);}
static void nimHide(void *dlg){DEN_EDIT denView=NULL;CALL(void,0x16c110,void*)(dlg);}
