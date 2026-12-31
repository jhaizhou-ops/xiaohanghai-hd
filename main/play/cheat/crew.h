// 金手指里改船员的那一页：左边还是船长桌，坐着船上的人；右边纸上八样，照原版哪种等级带着哪三项长，分成两组。由 page.h 引入，规则在 rules.h
// 拉动的只是草稿：换个人，前一位的先留着；按「就这样」一起生效，按返回全都不改
static int cfAt,cfWho,cfN,cfId[LB_PEOPLE],cfWant[LB_PEOPLE][CF_ALL],cfWas[LB_PEOPLE][CF_ALL];
static NSString *const CFNAME[CF_ALL]={@"战斗等级",@"体力",@"敏捷",@"魅力",@"航海等级",@"智力",@"精神",@"运气"};
static LBPerson *(^const cfFolk)(int)=^LBPerson*(int i){static LBPerson none;LBPerson *p=who(cfId[i]);return p?p:&none;};
static int cfLeast(int i){return i==CF_WAR||i==CF_SEA?0:1;}
static int cfEdited(int k){return memcmp(cfWant[k],cfWas[k],sizeof cfWas[k])!=0;}
static int cfMany(void){int n=0;for(int k=0;k<cfN;k++)n+=cfEdited(k);return n;}
static void cfLoad(void){const int at=cfN?cfId[cfWho]:-1;cfN=cheat_folk(cfId,cfWas,LB_PEOPLE);memcpy(cfWant,cfWas,sizeof cfWant);cfWho=0;for(int i=0;i<cfN;i++)if(cfId[i]==at)cfWho=i;}
static CGFloat cfPitch(void){return phone?80:78;}
static CGRect cfRow(int i){return CGRectMake(PA-12,238+i*cfPitch()+(i>=CF_SEA)*14,PB-PA+24,cfPitch()-6);}
static void cfRowDraw(int i){
    const CGRect r=cfRow(i);const int on=i==cfAt,v=cfWant[cfWho][i],was=cfWas[cfWho][i],lv=i==CF_WAR||i==CF_SEA,least=cfLeast(i);const CGFloat y=CGRectGetMidY(r),x0=PA+232,x1=PA+430;
    if(on)hrGroove(r,1);else rule(PA,CGRectGetMaxY(r)+3,PB,CGRectGetMaxY(r)+3,HEX(0x8a6030,.25),1);spot(r,HIT_PICK,i);
    text(CFNAME[i],lv?PA+6:PA+34,y+10,KAI,lv?31:28,on?WINE:INK,L_);
    spot(CGRectMake(x0-8,r.origin.y,x1-x0+16,r.size.height),HIT_SHIP,i);
    for(int d=0;d<2;d++){const CGFloat x=d?x1+47:x0-47;const int can=d?v<100:v>least;CGContextSaveGState(cx);if(!can)CGContextSetAlpha(cx,.35);slip(CGRectMake(x-26,y-26,52,52),0);text(d?@"＋":@"－",x,y+11,KAI,32,WINE,C_);CGContextRestoreGState(cx);spot(CGRectMake(x-36,r.origin.y,72,r.size.height),HIT_SLOT,i*2+d);}
    const CGFloat at=x0+(x1-x0)*(v-least)/(100-least),old=x0+(x1-x0)*(was-least)/(100-least);box(CGRectMake(x0,y-3,x1-x0,6),3,HEX(0x5b3a1e,.3));box(CGRectMake(x0,y-3,at-x0,6),3,on?WINE:HEX(0x9b6d2c,1));if(v!=was)rule(old,y+9,old,y+20,HEX(0x5b3a1e,.7),2);boss(at,y,28);
    const CGFloat w=text(F(@"%d",v),PB-4,y+12,NUM,34,v!=was?WINE:INK,R_);if(v!=was)text(F(@"%d›",was),PB-10-w,y+10,NUM,21,SEPIA,R_);
}
static void cfPage(void){
    if(!cfN)return;LBPerson *p=cfFolk(cfWho);const int *want=cfWant[cfWho],*old=cfWas[cfWho];crewStage(cfWho,cfN,cfFolk);sceneTop(@"改船员",-1);onPaper(PG);vellum9(PG);
    const int lv=want[CF_WAR]+want[CF_SEA],was=old[CF_WAR]+old[CF_SEA];fit(zh(p->name),PA,176,BRUSH,50,INK,L_,300);of(cfWho,cfN);
    text(F(@"%@　等级 %d",*p->post?zh(p->post):@"待命",was),PA,216,KAI,24,SEPIA,L_);if(lv!=was)text(F(@"改成 %d",lv),PB,216,KAI,24,WINE,R_);
    for(int i=0;i<CF_ALL;i++)cfRowDraw(i);
    const int up=want[CF_WAR]>old[CF_WAR]||want[CF_SEA]>old[CF_SEA],down=want[CF_WAR]<old[CF_WAR]||want[CF_SEA]<old[CF_SEA];int hand=0;for(int i=0;i<CF_ALL;i++)hand|=i!=CF_WAR&&i!=CF_SEA&&want[i]!=old[i];
    fit(up&&hand?@"自己拉过的就是那个数，没碰过的跟着等级长。":up||!down?@"等级升上去，底下三项跟着长，长多少看运气。":@"等级退下来，底下三项不动。",PA,cfRow(CF_ALL-1).origin.y+cfPitch()+34,KAI,24,SEPIA,L_,PB-PA);
    offPaper();rail(1000);const int many=cfMany();word(toast);CGFloat x=1868;KEY(@"B",many?@"不改了":@"返回",B_)if(many)KEY(@"X",many>1?F(@"就这样，改 %d 个人",many):@"就这样",X_)if(!byTouch()&&cfN>1)KEY(@"R",@"换个人",TR)
}
static void cfNow(void){surface();nHit=0;CGContextSaveGState(cx);cfPage();CGContextRestoreGState(cx);hand();}
static int cfPut(int i,int v){                              // 把第 i 样拉到 v
    v=MAX(cfLeast(i),MIN(100,v));cfAt=i;dirty=1;if(cfWant[cfWho][i]==v)return 0;cfWant[cfWho][i]=v;if(toast)toast=nil;return 1;
}
static void cfPen(void){                                    // 按着滑条拖；按住加减号连着走
    static int was,row=-1,key=-1,told;static double since,last;float x,y;const int down=pen(&x,&y);const double t=now_();if(!down){was=0;row=key=-1;return;}
    if(!was){was=1;since=last=t;told=0;for(int i=nHit-1;i>=0;i--)if(CGRectContainsPoint(hit[i].r,CGPointMake(x,y))){if(hit[i].what==HIT_SHIP)row=hit[i].arg;else if(hit[i].what==HIT_SLOT)key=hit[i].arg;break;}}
    if(row>=0)for(int i=0;i<nHit;i++)if(hit[i].what==HIT_SHIP&&hit[i].arg==row){const CGRect r=hit[i].r;const CGFloat e=r.size.width*8/214,u=(x-r.origin.x-e)/(r.size.width-2*e);if(cfPut(row,(int)lround(cfLeast(row)+MAX(0,MIN(1,u))*(100-cfLeast(row))))&&t-last>.06)last=t,lb_sound(SE_MOVE);return;}
    if(key>=0&&t-since>.4&&t-last>(t-since>1.6?.02:.06)){last=t;if(cfPut(key/2,cfWant[cfWho][key/2]+(key&1?1:-1))&&++told%3==1)lb_sound(SE_MOVE);}
}
static int cfPress(unsigned b){                             // 1 是翻回去
    if(!b)return 0;dirty=1;if(b&(B_|PLUS)){lb_sound(SE_BACK);return 1;}
    if(b&(UP|DOWN)){cfAt=(cfAt+(b&UP?CF_ALL-1:1))%CF_ALL;lb_sound(SE_MOVE);}if(b&(LEFT|RIGHT)&&cfPut(cfAt,cfWant[cfWho][cfAt]+(b&RIGHT?1:-1)))lb_sound(SE_MOVE);
    if(b&(TL|TR)&&cfN>1){cfWho=(cfWho+(b&TR?1:cfN-1))%cfN;toast=nil;lb_sound(SE_PAGE);}
    if(b&X_&&cfMany()){NSString *one=nil;int n=0;for(int k=0;k<cfN;k++)if(cfEdited(k)&&cheat_remake(cfId[k],cfWant[k]))n++,one=zh(cfFolk(k)->name);cfLoad();if(n){cuCheer();say(n>1?F(@"%d 个人都改好了。",n):F(@"%@改好了。",one));}}
    return 0;
}
static void cfRun(void){
    cfN=0;cfLoad();cfAt=0;toast=nil;if(!cfN)return;const int om=mode,of=focus;mode=focus=0;glide[0]=cfWho;nHit=0;lb_pad();dirty=1;int go=0,k=0;double since=0,last=0;unsigned held=0;
    do{
        float x,y;const unsigned b=lb_pad(),d=lb_held()&(LEFT|RIGHT);const double t=now_();
        @autoreleasepool{
            if(k&&b)go=cfPress(b);
            if(d!=held)held=d,since=last=t;else if(k&&d&&!b&&t-since>.4&&t-last>(t-since>1.6?.02:.06)){last=t;if(cfPut(cfAt,cfWant[cfWho][cfAt]+(d&RIGHT?1:-1)))lb_sound(SE_MOVE);}
            if(k&&!go&&tapOn(&x,&y))for(int i=nHit-1;i>=0;i--)if(CGRectContainsPoint(hit[i].r,CGPointMake(x,y))){
                const int w=hit[i].what,a=hit[i].arg;if(w==HIT_KEY)go=cfPress(a);else if(w==HIT_ROW){if(a!=cfWho)cfWho=a,toast=nil,lb_sound(SE_MOVE);}else if(w==HIT_PICK){cfAt=a;lb_sound(SE_MOVE);}else if(w==HIT_SLOT&&cfPut(a/2,cfWant[cfWho][a/2]+(a&1?1:-1)))lb_sound(SE_MOVE);dirty=1;break;}
            if(k&&!go)cfPen();
            if(toast&&(mach_absolute_time()-toastAt)/24000000.>2.6){toast=nil;dirty=1;}
            if(dirty&&!go){dirty=0;painted(!k,^{cfNow();});}
        }
        k++;
    }while(!go&&turnOver());
    mode=om;focus=of;toast=nil;dirty=1;
}
