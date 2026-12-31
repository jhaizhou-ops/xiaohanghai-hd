// 海上操作界面的摆放：每一件是一个图层，内容变了才在后台重画一次，不占海面的帧。画法在 instruments.m。
static NSString *word(const std::string& s){return [NSString stringWithUTF8String:s.c_str()];}
template<int N> static void put97(char (&to)[N],NSString *s){strlcpy(to,(s?:@"").UTF8String,N);}
// 小海图底下的海岸：用航行时的同一份海深现算，羊皮纸配色与城里的海图一致
struct Coast97{passage::V at{1e9,0};int dug=0;CGImageRef image=nullptr;~Coast97(){CGImageRelease(image);}};
constexpr double miniStep=8,miniHalf=21,miniTall=19,miniSpare=11;   // 一格 8 点；半宽、半高、四周留出的格数
// 这块地上画什么：真实的山系画山，沙漠画沙，其余多半是树、少半是小丘。表同大海图（界面/海图/制图.py）
static int ground97(double x,double y,double luck){
    static const float range[][4]={{6,44,7.5,46},{7.5,46,10,46.7},{10,46.7,13,47.2},{13,47.2,15.5,47},{-1.5,43,0.5,42.7},{0.5,42.7,2.5,42.5},{-6,43,-4.5,43},{-4,37.2,-2.5,37.4},{-5,40.3,-3.5,41},{8.7,44.4,11,44},{11,44,13.3,42.6},{13.3,42.6,14.6,41.3},{14.6,41.3,16,40},{15,45,17,43.9},{17,43.9,19.4,42.6},{19.4,42.6,20.8,41},{20.8,41,21.4,39.4},{18.5,49.2,21,49.3},{21,49.3,23.6,48.3},{23.6,48.3,25.4,46.8},{25.4,46.8,24,45.5},{24,45.5,22.5,45.2},{23,42.7,25.3,42.8},{-9,30.6,-6.5,31.8},{-6.5,31.8,-3.5,33},{-3.5,33,0,34.5},{0,34.5,4,35.6},{4,35.6,7,35.9},{5,23,6.5,23.6},{6.5,23.6,8,24.5},{16.5,20,18,21.4},{18,21.4,19,20},{36.5,7,38,9.5},{38,9.5,38.7,12.5},{38.7,12.5,39,14.5},{35.5,-1,36.8,-0.2},{36.8,-0.2,37.4,-3},{29.5,-1,29.3,-3.5},{29.3,-3.5,30.5,-8},{30.5,-8,34,-11},{29,-30,28.5,-28.5},{28.5,-28.5,30.4,-25.5},{20,-33.2,23,-33.4},{46.5,-16,47,-19},{47,-19,46.8,-22},{30,37,32.6,36.9},{32.6,36.9,35,37.6},{35,37.6,38,38.4},{38,38.4,41,39},{40,43.6,43,42.9},{43,42.9,46,42},{46,42,48,41},{45.5,37,47.5,34},{47.5,34,50.5,31.3},{50.5,31.3,53,29},{53,29,56,28},{50,36.3,52.5,35.9},{52.5,35.9,55,36.8},{38.5,24,40.5,21},{40.5,21,42.5,18},{42.5,18,44,15},{59,52,59,56},{59,56,60,60},{60,60,61.5,64.5},{7,60,9,62},{9,62,13,65},{13,65,16,67.5},{16,67.5,20,69},{70,35,74,35},{74,35,78,32},{78,32,82,30},{82,30,86,28.2},{86,28.2,90,28},{90,28,94,28.8},{94,28.8,97,29},{75,37,80,36},{80,36,86,36.4},{86,36.4,92,36},{92,36,97,36},{72,41,77,42},{77,42,82,43},{82,43,88,43.4},{85,49,89,49},{89,49,93,47},{93,47,98,46},{73.6,20,74.3,16},{74.3,16,75.5,13},{75.5,13,77,9.6},{80,17,83,18.6},{100,27,101,30},{101,30,103,32},{107,33.8,110,33.9},{111,26,114,25.4},{114,25.4,117,27},{104,20,106,17},{106,17,108,14.6},{98.4,17.5,98.8,14},{127.5,41.5,128.7,38.5},{128.7,38.5,129,36.6},{137,36.2,138.6,36},{140.6,39.6,141,41},{131.5,52,127,54},{127,54,121,56},{99,1.4,101,-1.6},{101,-1.6,103.5,-4.4},{114.5,1.4,116.4,3.6},{137,-4,141,-5},{141,-5,145,-6},{149,-36,151,-31},{151,-31,151,-26},{151,-26,146,-19},{-78,1,-78.4,-3},{-78.4,-3,-77,-9},{-77,-9,-74,-13.6},{-74,-13.6,-69.6,-16},{-69.6,-16,-67,-21},{-67,-21,-68.6,-27},{-68.6,-27,-70,-33},{-70,-33,-71.4,-40},{-71.4,-40,-72.6,-47},{-75.6,2,-74,5.4},{-74,5.4,-72.6,8},{-65,5,-61,4.6},{-44,-20,-43,-17},{-83,35.4,-80.4,38},{-80.4,38,-77,41},{-77,41,-73,44},{-105,38,-107,42},{-107,42,-111,46},{-111,46,-115,50},{-115,50,-121,55},{-121,55,-128,60},{-119,37,-121,41},{-121,41,-121.6,46},{-106,28,-104.6,24},{-104.6,24,-103,20.6},{-99.6,24.6,-98,21},{-98,17.6,-93,16},{-90,15,-86,13.6},{-151,63,-146,62}};
    static const float sand[][4]={{0,23,17,5},{20,26,9,4},{12,17.5,14,2.5},{47,20,5,3},{45,28,4,2.4},{59,40,5,2.4},{72,27,2,1.6},{103,42,8,2.4},{84,39,5,1.5},{22,-23,3.5,3},{126,-24,9,4},{56,33,3,1.6}};
    double lo=remainder((x*16-20000)*.009,360),la=(10000-y*16)*.009;
    for(auto &q:range){const double ax=q[2]-q[0],ay=q[3]-q[1],t=std::clamp(((lo-q[0])*ax+(la-q[1])*ay)/(ax*ax+ay*ay),0.,1.);if(hypot(lo-q[0]-ax*t,la-q[1]-ay*t)<.95)return SM_PEAK;}
    for(auto &q:sand)if(pow((lo-q[0])/q[2],2)+pow((la-q[1])/q[3],2)<1)return SM_SAND;
    return luck<.3?SM_HILL:SM_TREE;
}
static CGImageRef coastline97(const passage::Ocean &water,passage::V mid){
    using namespace passage;
    const int w=int(2*(miniHalf+miniSpare)*miniStep),h=int(2*(miniTall+miniSpare)*miniStep);
    NSMutableData *pixels=[NSMutableData dataWithLength:w*h*4];uint8_t *base=(uint8_t*)pixels.mutableBytes;const auto *sea=&water;
    dispatch_apply(8,dispatch_get_global_queue(QOS_CLASS_UTILITY,0),^(size_t band){
        for(int j=h*int(band)/8;j<h*int(band+1)/8;j++)for(int i=0;i<w;i++){
            double d=sea->shore({mid.x+(i+.5-w/2)*cell/miniStep,mid.y+(j+.5-h/2)*cell/miniStep},false)*miniStep/cell;   // 离岸多少点，陆地为负
            double land=1-smooth(-.8,.8,d),rim=1-smooth(.8,2.3,fabs(d)),shoal=d>0?exp(-d/15):0,edge=d<0?exp(d/9):0,ring=0,grain=2.2*sin(i*.31+j*.07)*sin(j*.23);
            const double wave[4][2]={{6.5,.62},{12.5,.46},{20,.32},{29,.2}};for(auto &q:wave)ring+=q[1]*exp(-(d-q[0])*(d-q[0])/1.1);       // 等深水纹，大海图上那几道，离岸越远越淡
            const double a[3]={238,223,180},b[3]={172,139,99},c[3]={52,33,20},e[3]={84,56,30},g[3]={200,165,112};uint8_t *o=base+(j*w+i)*4;
            for(int k=0;k<3;k++){double s=b[k]-16*shoal;s+=(e[k]-s)*min(1.,ring);double l=a[k]+(g[k]-a[k])*.55*edge,v=s+land*(l-s)+grain;v+=(c[k]-v)*rim*.94;o[2-k]=uint8_t(clamp(v,0.,255.));}o[3]=255;
        }
    });
    CGDataProviderRef p=CGDataProviderCreateWithCFData((__bridge CFDataRef)pixels);CGColorSpaceRef s=CGColorSpaceCreateWithName(kCGColorSpaceSRGB);
    CGImageRef m=CGImageCreate(w,h,8,32,w*4,s,(CGBitmapInfo)kCGImageAlphaNoneSkipFirst|kCGBitmapByteOrder32Little,p,NULL,true,kCGRenderingIntentDefault);CGColorSpaceRelease(s);CGDataProviderRelease(p);
    // 陆上的山、树、沙，外海的浪：钉在真实的经纬上，船走远了重画也还在原处
    std::vector<SVMark> mark;const double gap=4.7,cx=mid.x/cell,cy=mid.y/cell;const int left=int(floor((cx-miniHalf-miniSpare)/gap)),up=int(floor((cy-miniTall-miniSpare)/gap));
    for(int v=up;v<=up+int(2*(miniTall+miniSpare)/gap)+1;v++)for(int u=left;u<=left+int(2*(miniHalf+miniSpare)/gap)+1;u++){
        const int wrap=int(2500/gap);unsigned s=unsigned(((u%wrap)+wrap)%wrap)*73856093u^unsigned(v)*19349663u;s=(s^s>>13)*1274126177u;s^=s>>16;const auto pick=[&](int k){return double(s>>k&255)/255;};
        const double x=(u+.5+(pick(0)-.5)*.62)*gap,y=(v+.5+(pick(8)-.5)*.62+(u&1?.25:-.25))*gap,d=water.shore({x*cell,y*cell},false)*miniStep/cell;const float px=float((x-cx)*miniStep+w/2.),py=float((y-cy)*miniStep+h/2.),z=float(.86+.3*pick(16));
        if(d<-13)mark.push_back({px,py,z,ground97(x,y,pick(20))});else if(d>40&&pick(20)<.55)mark.push_back({px,py,z,SM_WAVE});
    }
    CGImageRef full=sv_terrain(m,mark.data(),int(mark.size()));CGImageRelease(m);return full;
}
static CGRect coastRect97(passage::V mid,float x,float y){
    double w=2*(miniHalf+miniSpare)*miniStep,h=2*(miniTall+miniSpare)*miniStep;
    return CGRectMake(remainder(mid.x/passage::cell-x,2500.)*miniStep-w/2,(mid.y/passage::cell-y)*miniStep-h/2,w,h);
}
struct Slot97{CALayer *layer;std::string key;bool busy=false,again=false;double angle=1e9;};      // angle：图层已经转到几度

enum{SN_SHEET,SN_HORN,SN_LOSS,SN_LAY,SN_COIN,SN_SEAL,SN_FOLD,SN_ALL};   // 战报的声音：铺纸、得胜号角、战败乐句、放图、金币、火漆、收纸
#include "hudcost.h"
static const char *const part97[SV_PARTS]={"日志","海图","罗盘面","航向针","船","帆","风","纸条","手势字","图解","航线图","工具","设置","屋子","地契","工地","升级","全幅画","全幅字","图上船","调帆圈","海图底","海图纸","喊话","小艇","牌子0","牌子1","牌子2","牌子3","牌子4","牌子5"};
// 图层上的样子变了才设：一样的值再设一遍，系统也照样去找动画、算一遍
static void veil97(CALayer *l,BOOL off){if(l.hidden!=off)l.hidden=off;}
static void fade97(CALayer *l,float v){if(l.opacity!=v)l.opacity=v;}
template<class Slot>void turn97(Slot &s,double a,CALayer *on=nil){if(fabs(a-s.angle)<2e-4)return;s.angle=a;(on?:s.layer).transform=CATransform3DMakeRotation(-a,0,0,1);}
#include "../../../play/landmark/vista.h"
#include "../../../play/landmark/ruins.h"
enum{SPOT_CITY,SPOT_CAMP,SPOT_PEAK,SPOT_SITE,SPOT_WONDER};     // 同 play/landmark/sign.h
static int seaTell;                                       // 海图要的那一份（sv_seas）换过几回，变了就重画
@interface PilotHUD:NSView{
@public
    std::unique_ptr<passage::Pilot> snapshot;
    BOOL chart,quay,held,calm,plate;SVGuide guide;     // plate：图解
    std::string foeName;            // 附近不止一支时，纸条上说的是哪一家的
    std::vector<Sea::Mark104> near104;                         // 附近的船队
    int fled;double fledAt;BOOL fledHere;                      // 打散的残船还看得见几条、多远；原程序还记着她（海盗），小海图上已经画了小船，不再打叉
    std::vector<passage::V> omens104;                            // 漩涡、暗礁这些在哪：原版俯视的海面上看得见，记到小海图上
    BOOL menu,bare,cycle;           // 设置页；赏景（收起面板）；昼夜自己走
    float dusk;                     // 天色：0 白天 1 深夜
    int hot;                        // 指着哪一处，编号同 sv_hot
    SVCue cue;CGPoint cueAt;double cueEnd;   // 手势旁的小字，写在哪、到几时
    SVCall hail,boat;CGPoint hailAt,boatAt;BOOL hailOn,boatOn,land;SVCall door[6];CGPoint doorAt[6];int doors,homeStage;BOOL plotted;std::string homeName;BOOL room;SVRoom parlour;BOOL deed,building,ranked,vista;SVSight sight;SVDeed page;SVWork work;SVRank rank;   // 瞭望手的话、岸边的提示；At 是牵线指着的那一点
    int aboard,needed;              // 全舰队的水手
    BOOL lamp;                      // 靠着的、这会儿按得进的这座城，地下黑市的灯亮着（play/lantern/sea.inc）
    char routeSay[4][160];          // 自动航行走不通时，船上的人怎么说
    BOOL slow;double slowAt;        // 提一句“老电脑”画质，一辈子只说一回
    BOOL probe;                     // 够得着岸，能派人上去探索
    int raid;                       // 点过的那座城攻得动：港号加一
    BOOL spy;                       // 眼前那支船队，内核里有它的底细，望远镜看得
    int lost;                       // 写不出经纬度的缘故：1 没有测量员 2 测量术不够（原版 c9260，见 link.h 的 blind）
    char omen[80];                  // 正闹着什么：坏血病、老鼠、暴风雨……原版侧栏上一直写着
    int dues,ready;                 // 手上还没办完的几件、几件去了就能办（core_due）
    BOOL diary;                     // 日志摊得开：城里那头在后台醒着
    BOOL leaps,leapDry,asea;        // 金手指的瞬间移动开着；海图上刚点的是陆地，在 seaAt；海图上选中的是一处海面，不是名册上那座港
    passage::V seaAt;int seaTick;char seaName[64];      // 那处海面；第几回点的；叫什么
    long long gold;                 // 身上的钱，没有账是 -1
    int hour;                       // 天上这会儿几点
    int times;                      // 倍速选的这一档，在这条船上是平常的几倍
    int hull,fame,company;          // 船型号；哪艘终极船；约好的僚舰
    float wind,gain,yard;           // 风吹去的方向（海图上）、风力、帆桁相对船身的角度
    SVTrim trim;float yardBest;double hauled;BOOL lent,gripped;      // 自己调帆（trim120.inc）；自动会摆的角度；帆刚拨过，写吃风几成到几时；这一程借给水手管
    float metre;                    // 海面上一个单位合多少米，随旗舰船型变，和海战里的“相距”同一把尺
    NSString* capturePath,*townMessage;
    double landing;                 // 自己开到跟前、这就进城：从几时起。靠上到进城只有一秒，港务页不摊开，不然闪一下（内测 某位玩家）
    int pendingWrites;
    NSInteger selected;int listTop,listAt;                    // 海图名册：手指拖到从第几行看起，那时选着第几行。选了别的就跟着选中的那页走
    std::vector<int> links;                                   // 名册上一行一项：港、补给站、名胜奇观的号，或者 SEA_HEAD＋第几片海，那是一组的题头，选不中
    int sail;                                                 // 海图上正看着几号舰队，加一
    double pending97;                                         // 离屏出图要放大几倍
    double turn,inkedTurn;int turnKey;                           // 世界图往东转了几格（0 是欧洲在当中），记号是照转多少画的；上回是为谁转的
    float zoom,tx,ty,inked[3];int inkedArea,floorArea;           // 海图放大几倍、挪了多少；记号那一层是照多少画的、画的是哪片海；底图是哪片海
    int area,lastArea;BOOL drift,slim;                             // 海图翻在哪片海：0–6，7 全世界，8 太平洋；上回看的那片；选中的在七海之外，临时翻到了全世界
    BOOL leapsShown;
    int cachedSelection,good,goodAt;                          // good：点着特产的第几格，加一；goodAt：是哪座港的
    std::vector<passage::V> points;
    Slot97 slot[SV_PARTS];
    CALayer *bowl,*gusts;
    std::shared_ptr<Coast97> coast;
    SVReport tale;BOOL told;double toldAt;   // 战报；told 时它独占画面，toldAt 是从几时起一件件摆上来
    void (^covered)(void);                                  // 战报的纸落定时叫一次
    CALayer *veil,*leaf[SR_PARTS];
    AVAudioPlayer *sound[SN_ALL];int bill;BOOL hush;float loud;   // hush：海战里按 M 静了音，战报也不出声
}
-(void)tell:(const SVReport&)r hush:(BOOL)quiet;
-(BOOL)telling;                     // 还没摆完
-(BOOL)unpaged;                     // 海面上什么页都没翻开
-(void)hasten;
-(void)fold;
-(void)openChart;-(void)face:(SVChart*)c;-(void)layChart;-(void)grow:(double)by at:(CGPoint)u;-(void)grow:(double)by;-(CGPoint)inkAt:(CGPoint)u;-(void)drag:(CGPoint)d;-(void)look:(int)id;-(void)nextSail;-(void)wholeChart;-(void)turn:(int)a;-(void)choose:(NSInteger)k;-(void)step:(int)by;-(int)listFrom:(int)rows;-(int)seaOf:(int)i;-(passage::V)placeOf:(int)i;
-(void)say:(NSString*)text at:(CGPoint)c mark:(float)v of:(int)marks;
-(void)haul;
-(void)primeDisplay;
-(void)read:(Sea&)sea;
-(CGImageRef)still:(Screen)on scale:(double)k CF_RETURNS_RETAINED;
-(void)mine;                         // 主线程上问位置之前先说清是这一块画布
-(Screen)screen;                    // 眼下的画布，见 app/screen.h
@end
// 海面上这一处在哪片海：船在哪儿、补给站和名胜归哪片，都问它
static int seaHere(const passage::Pilot &n,passage::V p){
    double port[97][2];signed char home[97];for(int i=0;i<97;i++){const passage::V q=n.sea.ports[i].road;port[i][0]=q.x/passage::cell*16;port[i][1]=q.y/passage::cell*16;home[i]=n.home[i]>=0?n.home[i]:sv_areaAt(q.x/passage::cell,q.y/passage::cell);}
    return sv_seaHere(p.x/passage::cell,p.y/passage::cell,port,home);
}
// 存档没写成，纸条上说一声：1 别的缘故 2 空间满了；0 又存上了，收掉
static int unsaved;static double unsavedAt;static void sayUnsaved(int what){if(!what&&unsaved==4)return;if(what==-3){if(unsaved==3)unsaved=0;return;}unsaved=what;unsavedAt=0;}      // -3：画不动捏的船那句，城里已经说过了。4：手机岸上不画房子和树，一次开机说一回，存上档了也不收
@implementation PilotHUD
STAGE_LAYER
#if TARGET_OS_IPHONE
-(UIView*)hitTest:(CGPoint)p withEvent:(UIEvent*)e{return nil;}
#else
-(NSView*)hitTest:(NSPoint)point{return nil;}
#endif
-(BOOL)wantsUpdateLayer{return YES;}
-(BOOL)unpaged{return !chart&&!menu&&!plate&&!bare&&!told&&!room&&!deed&&!building&&!ranked&&!vista;}
-(void)mine{const Screen on=self.screen;sv_screen(&on);}
-(Screen)screen{static const char *const as=getenv("HUD_SCREEN");if(as)return screen_named(as);NSSize z=self.bounds.size;NSEdgeInsets e=self.safeAreaInsets;double k=self.window?self.window.backingScaleFactor:2;return screen_make(int(z.width*k),int(z.height*k),z.width,z.height,e.left,e.top,e.right,e.bottom,STAGE_FINGER);}
static std::array<float,CANALS> dugShown{-1,-1};static std::array<float,CANALS> dugOf(Sea &sea){std::array<float,CANALS> d{};for(int i=0;i<CANALS;i++)if(const int k=Sea::canalMark(i);k>=0&&sea.nav.charted[k])d[i]=passage::Ocean::dug>>i&1?2:roundf(min(sea.sights[k].done,WONDER_DUG)*20)/20;return d;}      // 两条运河各挖到几成，半成一跳：海图上的水道跟着画
-(void)read:(Sea&)sea{
    const bool ours=sea.home.on&&sea.nav.last==sea.home.site;homeStage=!ours?0:getenv("HOMEPORT")?1+max(0,min(4,int(ceil(sea.home.now/20)))):sea.home.mine?sea.home.level:0;plotted=ours&&!sea.home.mine;
    if(homeStage){CoreBooks b;core_books(&b);homeName=b.homeName;}      // 单看一座城（HOMEPORT）时按钟点算第几级
    if(!snapshot||leapsShown!=leaps||snapshot->big!=sea.nav.big||snapshot->home!=sea.nav.home||snapshot->shut!=sea.nav.shut||snapshot->discovered!=sea.nav.discovered||snapshot->charted!=sea.nav.charted||snapshot->ruin!=sea.nav.ruin||snapshot->hearth!=sea.nav.hearth||dugShown!=dugOf(sea)){
        static_assert(CHART_SITES+MARKN<=SV_SPOTS);SVPort list[SV_SPOTS];memset(list,0,sizeof list);leapsShown=leaps;dugShown=dugOf(sea);
        for(int i=0;i<CHART_SITES;i++){auto &p=sea.nav.sea.ports[i];put97(list[i].id,word(p.id));put97(list[i].name,word(p.name));list[i].x=p.road.x/passage::cell;list[i].y=p.road.y/passage::cell;list[i].kind=leaps&&i<97&&!sea.nav.shut[i]?0:sea.nav.unseen(i)?-1:i>=97;list[i].seen=sea.nav.discovered[i]||(i<97&&sea.nav.home[i]<0);if(i<97)list[i].big=sea.nav.home[i]>=0&&sea.nav.big[i];list[i].area=i<97&&sea.nav.home[i]>=0?sea.nav.home[i]:seaHere(sea.nav,p.road);if(i<97&&sea.nav.ruin[i]>0)strlcpy(list[i].ruin,RUIN_NAME[sea.nav.ruin[i]-1],sizeof list[i].ruin);}
        if(const int h=sea.nav.hearth;h>=97&&h<CHART_SITES){CoreBooks b;core_books(&b);if(*b.homeName)put97(list[h].name,@(b.homeName));list[h].kind=0;list[h].seen=list[h].big=list[h].own=1;}      // 自家的大本营：写自己起的名字，画成自家的城
        for(int k=0;k<MARKN;k++){auto &q=list[CHART_SITES+k];const MarkAt &m=MARKS[k];const char *name=m.wonder>=0?WONDER[m.wonder].name:"";int kind=m.wonder>=0?SPOT_WONDER:SPOT_SITE;for(int s=0;s<SIGHTS;s++)if(!strcmp(SIGHT[s].key,m.name)){name=SIGHT[s].name;if(s<9)kind=SPOT_PEAK;}if(k==Sea::endMark(0))name="冰里的船";if(k==Sea::endMark(1))name="无名礁";      // sights.h 头九处是山
            strlcpy(q.name,name,sizeof q.name);q.x=m.x;q.y=m.y;q.seen=1;for(int i=0;i<CANALS;i++)if(k==Sea::canalMark(i)){const MarkAt &e=MARKS[Sea::canalMark(i,1)];q.dug=dugShown[i];q.ex=e.x;q.ey=e.y;}q.area=seaHere(sea.nav,passage::Pilot::markAt(k));q.kind=sea.nav.charted[k]?kind:-1;}
        NSData *all=[NSData dataWithBytes:list length:sizeof list];dispatch_async(sv_desk(),^{sv_ports((const SVPort*)all.bytes,CHART_SITES+MARKN);});
    }
    snapshot=std::make_unique<passage::Pilot>(sea.nav);
    near104=sea.marks104();fled=sea.fledFar104()?0:sea.fled104();foeName=fled?sea.remnant104():sea.who104();fledAt=fled?sea.range97*sea.sea97:0;fledHere=fled&&std::any_of(near104.begin(),near104.end(),[&](auto &q){return q.id==sea.foe104.id;});omens104.clear();if(!sea.nav.berthed)for(auto &q:sea.omen104.spots)if(!q.gone)omens104.push_back(q.at);
    cycle=sea.dayLength>0;times=sea.times120();hour=int(sea.displayHour+24)%24;hull=Muster::catalogue[sea.caravel];fame=int(sea.fameAt(0));company=int(sea.wanted97.size());gain=sea.windGain;metre=sea.p.stow.z;wind=-sea.wind;yard=sea.shownTrim();[self readTrim:sea];gold=sea.ledger103?sea.gold103:-1;
    float light=sea.p.skyTime.y*(1-.35f*sea.p.climate.y);dusk=round((1-clamp(light,0.f,1.f))*10)/10;
    aboard=needed=0;for(int k=0;k<=sea.fleet98();k++){auto c=sea.crew100(k);aboard+=c.current;needed+=c.required;}
}
-(void)readTrim:(Sea&)sea{
    auto &t=sea.trim120;auto &n=sea.nav;const bool gone=t.hand&&(n.automatic||n.seeing())&&!n.berthed;trim={t.hand,t.live,int(lroundf(t.share*20)),t.low,t.high};yardBest=Sea::Trim120::turn(t.best);const CGSize z=CGSizeMake(self.screen.w,self.screen.h);
    if(gone&&!lent)[self say:@"这一程水手替你调帆" at:CGPointMake(z.width/2,z.height*.36) mark:0 of:0];else if(lent&&!gone&&t.live)[self say:@"帆交还给你了" at:CGPointMake(z.width/2,z.height*.36) mark:0 of:0];lent=gone;
    if(!t.live||CACurrentMediaTime()>hauled)return;[self mine];double r;const CGPoint o=sv_dial(&r);const int part=int(lroundf(t.share*10));static NSString *const N[]={@"零",@"一",@"二",@"三",@"四",@"五",@"六",@"七",@"八",@"九"};
    [self say:sea.windGain<.2f?@"没有风":t.low+t.high>=120?@"顶着风　帆怎么摆都一样":part>9?@"吃满了风":[NSString stringWithFormat:@"吃风%@成",N[part]] at:CGPointMake(o.x,o.y-r-62*sv_scale()) mark:t.share of:10];
}
-(void)haul{hauled=CACurrentMediaTime()+.25;self.needsDisplay=YES;}
-(void)primeDisplay{[self updateLayer];}

// ---------- 看得见的数 ----------
-(SVSea)seaNow{
    static double parted;using namespace passage;auto &n=*snapshot;SVSea s;memset(&s,0,sizeof s);
    auto tenth=[](double v){return float(round(v*10)/10);};
    s.hull=hull;s.day=1+int(n.time/90.);s.hour=hour;s.zoom=n.gear;s.automatic=n.automatic;s.berthed=n.berthed;s.fixed=n.cameraRig.roam;s.held=held;s.land=land;
    s.blocked=!n.blocked?0:n.sea.distance(n.pos)<keel+2?1:2;s.from=n.last;s.to=n.goal;if(n.pinned&&!n.berthed&&n.goal<0&&n.landmark<0){s.pin=1;s.px=n.pin.x/cell;s.py=n.pin.y/cell;}s.via=n.via;s.legs=n.plannedLegs;s.leg=n.plannedLegs+1-int(n.legs.size());s.off=n.lastGap>720?2:n.lastGap>180?1:0;
    s.rate=max(1,times);
    s.all=-1;if(n.automatic){double t=n.voyageLength();s.left=tenth(n.remaining()/cell);s.sailed=tenth(n.sailed()/cell);s.all=t<0?-1:tenth(t/cell);}
    if(n.landmark>=0&&!n.berthed){s.to=CHART_SITES+n.landmark;if(n.seeing()||n.swing){s.automatic=1;s.via=s.to;s.legs=s.leg=1;s.left=s.all=tenth((n.rail&&n.bound?n.remaining():n.reckon)/cell);s.sailed=tenth(n.sailed()/cell);}}
    s.water=n.water();s.food=n.food();s.tired=n.fatigue();s.crew=aboard;s.need=needed;
    auto degree=[](double v,double zero){double d=trunc((v/cell*16-zero)*.009);return float(((d+(v/cell*16<zero?-.5:.5))/.009+zero)/16);};s.x=degree(n.pos.x,20000);s.y=degree(n.pos.y,10000);
    s.fled=fled;s.foes=fled?fled:n.sight<1e8?n.foes:0;s.hunting=n.chased?2:n.hunting;s.mates=company;s.sight=s.foes?int((fled?fledAt:n.sight)/.699*metre+.5):0;strlcpy(s.foe,s.foes>0?foeName.c_str():"",sizeof s.foe);
    double off=fabs(remainder(wind-n.course,2*M_PI))*180/M_PI;s.wind=gain<.2f?5:off<32?0:off<76?1:off<106?2:off<150?3:4;s.knots=int(lround(n.shownKnots()));s.set=int(lround(n.sail*100));s.resume=!n.automatic&&!n.berthed&&!n.legs.empty()&&n.authorized(n.legs);if(n.landmark>=0&&!n.berthed&&!n.riding()&&!n.swing&&!n.crewGate)s.resume=1;
    s.dock=n.berthed?-1:n.door;s.docking=s.dock<0?0:n.bound&&n.harbour==s.dock?2:n.canDock()&&!n.outward?0:1;s.lamp=lamp&&s.dock>=0;
    if(n.notice.rfind("已出港",0)!=0)parted=0;else if(!parted)parted=CACurrentMediaTime();      // 出港的条子看过就收
#ifdef PLAIN_GPU
    if(mac_own_just())sayUnsaved(3);                      // Intel Mac 停了不用重开，当场退成底船，当场说
#endif
#ifdef PORT_GAME
    static bool bareSaid;if(!bareSaid&&!unsaved&&!n.berthed&&gpu_shore_bare())bareSaid=true,sayUnsaved(4);
#endif
    if(unsaved&&!unsavedAt)unsavedAt=CACurrentMediaTime();if(unsaved&&CACurrentMediaTime()-unsavedAt>20)unsaved=0;
    const bool stale=parted&&CACurrentMediaTime()-parted>9;
    NSString *note=!n.notice.empty()&&!stale?word(n.notice):!s.foes&&n.nearby>=0&&n.nearby!=n.last&&n.nearby!=n.door&&n.discovered[n.nearby]?[@"发现" stringByAppendingString:word(n.sea.ports[n.nearby].name)]:@"";
    if(!n.berthed)strlcpy(s.omen,omen,sizeof s.omen);s.unsaved=unsaved;s.lost=lost;s.spy=spy;s.raid=raid;s.probe=probe;s.slow=slow;s.leap=leaps&&n.bound&&n.landmark<0&&rel(n.mark,n.pos).len()>(n.harbour<0?30:passage::Pilot::Offer);put97(s.note,[note stringByReplacingOccurrencesOfString:@" · " withString:@"　"]);return s;
}
-(SVMenu)menuNow{
    SVMenu m;memset(&m,0,sizeof m);m.full=display_full();m.steady=steadyView;m.drag=display_drag();m.cycle=cycle;m.hand=hand_fixed();m.book=diary;display_fine_say(m.look,sizeof m.look);return m;
}
-(SVHelm)helmNow{
    auto &n=*snapshot;SVHelm h;memset(&h,0,sizeof h);auto turn=[](double a,double by){return float(round(remainder(a+M_PI_2,2*M_PI)/by)*by);};
    h.head=turn(n.course,.0175);h.want=turn(n.order,.0175);h.wind=turn(wind,.0175);h.yard=yard;h.trim=trim;h.best=yardBest;h.set=round(n.sail*20)/20;h.gain=int(lround(gain*100));h.hull=hull;h.still=n.berthed;return h;
}
-(SVMini)miniNow{
    using namespace passage;auto &n=*snapshot;SVMini m;memset(&m,0,sizeof m);m.lost=lost;auto snap=[](double v){return float(round(v/cell*miniStep)/miniStep);};
    m.x=snap(n.pos.x);m.y=snap(n.pos.y);m.step=miniStep;m.towns=0;for(int i=0;i<CHART_SITES;i++)m.towns+=!n.unseen(i);m.via=n.landmark>=0?CHART_SITES+n.landmark:n.automatic?n.via:n.goal;for(bool b:n.charted)m.towns+=b;for(auto r:n.ruin)m.towns+=(r>0)*200;m.head=float(round(remainder(n.course+M_PI_2,2*M_PI)/.035)*.035);
    if(n.automatic){for(size_t i=n.wp;i<n.path.size()&&m.track<SV_PATH;i++){m.px[m.track]=n.path[i].x/cell;m.py[m.track++]=n.path[i].y/cell;if(rel(n.path[i],n.pos).len()>60*cell)break;}}
    else if(n.seeing()&&n.rail){for(double u=n.run;u<n.rail->length()&&m.track<SV_PATH-1;u+=24){const V p=n.rail->at(u).at;m.px[m.track]=float((p.x-floor(p.x/period)*period)/cell);m.py[m.track++]=float(p.y/cell);if(u-n.run>60*cell)break;}}
    else if(n.landmark>=0&&!n.berthed){const V p=Pilot::viewAt(n.landmark);m.px[0]=p.x/cell;m.py[0]=p.y/cell;m.track=1;}
    else if(n.pinned&&!n.berthed&&n.goal<0){m.px[0]=n.pin.x/cell;m.py[0]=n.pin.y/cell;m.track=m.pin=1;}
    else if(n.goal>=0&&!n.berthed){auto &p=n.sea.ports[n.goal].road;m.px[0]=p.x/cell;m.py[0]=p.y/cell;m.track=1;}
    for(auto &q:near104)if(m.near<3){const int k=m.near++;if(q.front)m.lead=k+1;m.nx[k]=float(round(q.at.x/cell*4)/4);m.ny[k]=float(round(q.at.y/cell*4)/4);m.tie[k]=q.tie;m.na[k]=std::isnan(q.head)?9:float(round(remainder(q.head+M_PI_2,2*M_PI)/.26)*.26);}
    m.fled=n.foes<0?2:fled?1:0;m.foes=n.foes<0?1:fled?fledHere?0:min(fled,9):m.near?0:min(n.foes,9);for(int j=0;j<m.foes;j++){m.fx[j]=snap(n.foeAt[j].x);m.fy[j]=snap(n.foeAt[j].y);}
    for(auto &q:omens104)if(m.omens<7){m.ox[m.omens]=snap(q.x);m.oy[m.omens++]=snap(q.y);}return m;
}
-(SVBerth)berthNow{
    auto &n=*snapshot;SVBerth b;memset(&b,0,sizeof b);b.port=n.last;b.town=townSlots[n.last];b.supply=n.last>=97;b.home=homeStage;if(homeStage){CoreBooks k;core_books(&k);b.dev=k.homeDev;b.arms=k.homeArms;}b.plot=!homeStage&&plotted;strlcpy(b.name,homeName.c_str(),sizeof b.name);b.gold=gold;b.lamp=lamp;
    put97(b.say,[townMessage stringByReplacingOccurrencesOfString:@"   ·   " withString:@"　"]);if(unsaved&&unsaved!=4)put97(b.say,sv_unsaved(unsaved));return b;
}
#include "map.inc"


// ---------- 战报 ----------
// 先压暗海面，纸落下来，再依次是结局、图和人、两军名册、缴获，最后盖上火漆。
static constexpr double enters97[SR_PARTS]={.25,.75,1.15,1.15,1.75,2.05,2.5,3.7},settled97=4.1;
// 战报的声音：何时起放，照上面的出场次序，让每条最响的一下落在画面上。录音出处见 ../sounds/README.md。
static constexpr double sounds97[SN_FOLD]={.15,.75,.75,1.0,2.35,3.82};
// 声音在自己这条队列上装、上面响：装一回三四十毫秒，手机上更久，不能让主线程等。装好了战报已经摊开，就从该响的那一刻接上
static dispatch_queue_t band97(){static dispatch_queue_t q=dispatch_queue_create("report.sound",dispatch_queue_attr_make_with_qos_class(DISPATCH_QUEUE_SERIAL,QOS_CLASS_USER_INITIATED,0));return q;}
-(void)tune{
    NSMutableArray *old=[NSMutableArray new];for(auto &p:sound)if(p){[old addObject:p];p=nil;}if(old.count)dispatch_async(band97(),^{for(AVAudioPlayer *p in old)[p stop];});      // 上一仗的不留：不然撤退时会跟着响上回得胜的号角
    const int mine=++bill;if(!hush)hush=getenv("DUEL_QUIET")!=nullptr;if(hush)return;
    static NSString *const names[SN_ALL]={@"sheet",@"horn",@"loss",@"lay",@"coin",@"seal",@"fold"};unsigned want=(1u<<SN_ALL)-1;const float v=loud;
    if(tale.result!=1)want&=~(1u<<SN_HORN);if(tale.result!=2)want&=~(1u<<SN_LOSS);if(!tale.gold)want&=~(1u<<SN_COIN);
    dispatch_async(band97(),^{
        NSMutableArray *got=[NSMutableArray new];
        for(int i=0;i<SN_ALL;i++){
            if(!(want>>i&1)){[got addObject:NSNull.null];continue;}
            NSError *e=nil;AVAudioPlayer *p=[[AVAudioPlayer alloc] initWithContentsOfURL:[NSURL fileURLWithPath:[NSString stringWithFormat:@"assets/report/%@.wav",names[i]]] error:&e];
            if(!p)NSLog(@"战报缺声音 %@ %@",names[i],e);p.volume=v;[p prepareToPlay];[got addObject:p?:(id)NSNull.null];
        }
        dispatch_async(dispatch_get_main_queue(),^{
            if(mine!=self->bill)return;for(int i=0;i<SN_ALL;i++)self->sound[i]=got[i]==NSNull.null?nil:got[i];
            if(self->told&&self->toldAt>0)[self ring];
        });
    });
}
-(void)ring{for(int i=0;i<SN_FOLD;i++)if(AVAudioPlayer *p=sound[i]){const double at=toldAt+sounds97[i];dispatch_async(band97(),^{[p playAtTime:p.deviceCurrentTime+max(0.,at-CACurrentMediaTime())];});}}
-(void)hushed{                                             // 提前摆完：还没响的不响了，只留火漆那一声
    const double t=CACurrentMediaTime()-toldAt;for(int i=0;i<SN_FOLD;i++)if(AVAudioPlayer *p=sound[i];p&&t<sounds97[i])dispatch_async(band97(),^{[p stop];if(i==SN_SEAL)[p play];});
}
-(void)tell:(const SVReport&)r hush:(BOOL)quiet{tale=r;hush=quiet;[self tune];told=YES;toldAt=0;hot=0;self.needsDisplay=YES;}
-(BOOL)crowned{return told&&tale.result==1&&!tale.prey.kind&&toldAt&&CACurrentMediaTime()>toldAt+sounds97[SN_HORN]+.1&&!sound[SN_HORN].playing;}   // 得胜的号角吹完了
-(BOOL)telling{return told&&(!toldAt||CACurrentMediaTime()<toldAt+settled97);}
-(void)hasten{if(!toldAt)return;[self hushed];toldAt=-1e9;for(CALayer *l in veil.sublayers)[l removeAllAnimations];[veil removeAllAnimations];}
-(void)fold{
    for(int i=0;i<=SN_FOLD;i++)if(AVAudioPlayer *p=sound[i])dispatch_async(band97(),^{if(i==SN_FOLD)[p play];else [p setVolume:0 fadeDuration:.45];});
    told=NO;hot=0;CALayer *v=veil;veil=nil;for(auto &l:leaf)l=nil;[CATransaction begin];[CATransaction setAnimationDuration:.45];[CATransaction setCompletionBlock:^{[v removeFromSuperlayer];}];v.opacity=0;[CATransaction commit];self.needsDisplay=YES;
}
-(void)lay:(int)i image:(id)m fit:(double)fit{
    [self mine];CGRect r=tale.prey.kind?sv_wallFrame(i):sv_reportFrame(i);double H=self.bounds.size.height;leaf[i].contents=m;leaf[i].bounds=CGRectMake(0,0,r.size.width*fit,r.size.height*fit);leaf[i].position=CGPointMake((r.origin.x+r.size.width/2)*fit,H-(r.origin.y+r.size.height/2)*fit);
}
-(void)drawTale{                                            // 窗口变了大小、指着火漆时重画；头一回还要排好出场
    static std::string drawn;static bool busy=false,again=false;double W=self.bounds.size.width,H=self.bounds.size.height;if(W<2||H<2)return;
    double fit=min(W/1920,H/1080),k=fit*(self.window?self.window.backingScaleFactor:2);const bool fresh=!veil;std::string key=to_string(W)+"|"+to_string(H)+"|"+to_string(k)+"|",full=key+to_string(hot);
    if(!fresh&&drawn==full)return;if(busy){again=true;return;}
    const bool all=fresh||drawn.compare(0,key.size(),key);
    if(fresh){
        [CATransaction begin];[CATransaction setDisableActions:YES];veil=[CALayer layer];veil.backgroundColor=[NSColor colorWithSRGBRed:.035 green:.025 blue:.02 alpha:.62].CGColor;veil.hidden=YES;[self.layer addSublayer:veil];
        for(auto &l:leaf){l=[CALayer layer];[veil addSublayer:l];}[CATransaction commit];
    }
    [CATransaction begin];[CATransaction setDisableActions:YES];veil.frame=self.bounds;[CATransaction commit];
    drawn=full;busy=true;auto page=std::make_shared<SVReport>(tale);int at=hot;const int steps=fresh&&(tale.prey.kind?tale.result==1:tale.gold!=0)?18:0;CALayer *on=veil;const Screen face=self.screen;
    dispatch_async(sv_desk(),^{
        sv_canvas(W/fit,H/fit);sv_reportScreen(face.w,face.h,face.left,face.top,face.right,face.bottom,face.ui);      // 手机上换手机排法
        sv_dusk(0);sv_hot(at);NSMutableArray *parts=[NSMutableArray new],*count=[NSMutableArray new];
        auto print=[&](int i,double u){CGImageRef m=page->prey.kind?sv_wall(page.get(),i,u,k):sv_report(page.get(),i,u,k);const id put=hudShare(m);CGImageRelease(m);return put;};      // 画好就放进共享内存，主线程提交时不用再整张拷一遍
        for(int i=0;i<SR_PARTS;i++)[parts addObject:all||i==SR_SEAL?print(i,1):NSNull.null];
        for(int i=0;i<=steps&&steps;i++)[count addObject:print(page->prey.kind?int(SW_GAIN):int(SR_TAKEN),1-pow(1-double(i)/steps,3))];
        dispatch_async(dispatch_get_main_queue(),^{
            busy=false;if(again){again=false;self.needsDisplay=YES;}if(self->veil!=on)return;
            [CATransaction begin];[CATransaction setDisableActions:YES];for(int i=0;i<SR_PARTS;i++)if(parts[i]!=NSNull.null)[self lay:i image:parts[i] fit:fit];
            if(fresh){on.hidden=NO;[self enterTale:count fit:fit];}[CATransaction commit];   // 露面和出场动画要同一次提交，分开会闪一下摆好的整张
        });
    });
}
-(void)enterTale:(NSArray*)count fit:(double)fit{
    if(auto then=covered){covered=nil;dispatch_after(dispatch_time(DISPATCH_TIME_NOW,int64_t((.25+enters97[SR_SHEET]+.7)*NSEC_PER_SEC)),dispatch_get_main_queue(),then);}
    toldAt=CACurrentMediaTime()+.25;                       // 留一点余地：声音在后台装，赶得上铺纸那一声
    if(getenv("STREAM_LOG"))fprintf(stderr,"TALE result=%d ships=%d\n",tale.result,tale.n);[self ring];double t0=[veil convertTime:toldAt fromLayer:nil];CAMediaTimingFunction *soft=[CAMediaTimingFunction functionWithControlPoints:.16 :.84 :.3 :1],*fall=[CAMediaTimingFunction functionWithName:kCAMediaTimingFunctionEaseIn];
    auto play=[&](CALayer *l,NSString *key,id from,id to,double at,double lasts,CAMediaTimingFunction *how){CABasicAnimation *a=[CABasicAnimation animationWithKeyPath:key];a.fromValue=from;a.toValue=to;a.beginTime=t0+at;a.duration=lasts;a.timingFunction=how;a.fillMode=kCAFillModeBackwards;[l addAnimation:a forKey:key];};
    play(veil,@"opacity",@0,@1,0,.5,soft);
    for(int i=0;i<SR_PARTS;i++){
        CALayer *l=leaf[i];double at=enters97[i];
        if(i==SR_SEAL){play(l,@"opacity",@0,@1,at,.1,fall);play(l,@"transform.scale",@1.9,@1,at,.2,fall);continue;}   // 火漆是按下去的
        if(tale.prey.kind&&i==SW_PRIZE){play(l,@"opacity",@0,@1,at-.12,.1,fall);play(l,@"transform.scale",@1.55,@1,at-.12,.24,fall);continue;}   // 战利品是钉上去的
        play(l,@"opacity",@0,@1,at,i==SR_SHEET?.35:.6,soft);if(i==SR_SHEET&&!tale.prey.kind)play(l,@"transform.translation.y",@(70*fit),@0,at,.7,soft);else if(i==SR_TITLE)play(l,@"transform.scale",@1.12,@1,at,.6,soft);
    }
    if(count.count){CAKeyframeAnimation *a=[CAKeyframeAnimation animationWithKeyPath:@"contents"];a.values=count;a.calculationMode=kCAAnimationDiscrete;a.beginTime=t0+enters97[SR_TAKEN]+.1;a.duration=1;a.fillMode=kCAFillModeBackwards;[leaf[SR_TAKEN] addAnimation:a forKey:@"count"];}
}

// ---------- 摆进图层 ----------
-(void)unveil{                                              // 画铺好了才亮出来，慢慢推近；字晚一步浮上来
    CALayer *a=slot[SV_VIEW].layer,*b=slot[SV_SAID].layer;if([a animationForKey:@"near"])return;const double now=[a convertTime:CACurrentMediaTime() fromLayer:nil];
    auto go=[&](CALayer *l,NSString *what,double from,double to,double wait,double secs,NSString *key){CABasicAnimation *m=[CABasicAnimation animationWithKeyPath:what];m.fromValue=@(from);m.toValue=@(to);m.beginTime=now+wait;m.duration=secs;m.fillMode=kCAFillModeBoth;m.removedOnCompletion=NO;m.timingFunction=[CAMediaTimingFunction functionWithName:kCAMediaTimingFunctionEaseOut];[l addAnimation:m forKey:key];};
    go(a,@"opacity",0,1,0,.7,@"light");go(a,@"transform.scale",1,1.045,0,18,@"near");go(b,@"opacity",0,1,1,.8,@"light");
}
-(void)part:(int)i data:(NSData*)data paint:(CGImageRef(^)(const void*,double))draw{
    double W=self.bounds.size.width,H=self.bounds.size.height;if(W<2||H<2)return;
    double fit=min(W/1920,H/1080),k=fit*(self.window?self.window.backingScaleFactor:2);auto &s=slot[i];const Screen on=self.screen;static const bool as=getenv("HUD_SCREEN");if(as)k=on.pxW/on.w;      // HUD_SCREEN=2868x1320@956：在电脑上按手机的排法和像素量
    std::string key((const char*)data.bytes,data.length);key.append((const char*)&on,sizeof on);key.push_back(char(hand_turns()));key.push_back(char(gripped));key+="|"+to_string(W)+"|"+to_string(H)+"|"+to_string(k);double dim=i==SV_LOG||i==SV_MINI||i==SV_SELF||i==SV_ROSE||i==SV_SHIP||i==SV_BAND||i==SV_SAIL||i==SV_WIND||i==SV_NOTE||i==SV_TOOLS?dusk:0;key+="|"+to_string(dim);int at=i==SV_LOG||i==SV_NOTE||i==SV_CTOP||(i==SV_CHART&&area==7)||i==SV_TOOLS||i==SV_MENU||i==SV_DEED?hot:0;key+="|"+to_string(at);
    if(key==s.key)return;if(s.busy){s.again=true;return;}s.key=key;s.busy=true;
    dispatch_async(sv_desk(),^{
        sv_screen(&on);sv_dusk(dim);sv_hot(at);CGImageRef m=hudDraw(part97[i],[&]{return draw(data.bytes,k);});CGRect r=sv_frame(i);const id put=i==SV_WIND?(__bridge id)m:hudShare(m);      // 风那一层还要量图有多高，照旧
        dispatch_async(dispatch_get_main_queue(),^{
            [self mine];auto &s=self->slot[i];[CATransaction begin];[CATransaction setDisableActions:YES];
            s.layer.contents=put;s.layer.bounds=CGRectMake(0,0,r.size.width*fit,r.size.height*fit);if(i<SV_HAIL)s.layer.position=CGPointMake((r.origin.x+r.size.width/2)*fit,H-(r.origin.y+r.size.height/2)*fit);
            if(i==SV_WIND)[self blow:fit];if(i==SV_CUE)[self placeCue:fit];if(i==SV_CHART){const SVChart *c=(const SVChart*)data.bytes;self->inked[0]=c->zoom;self->inked[1]=c->tx;self->inked[2]=c->ty;self->inkedArea=c->area;self->inkedTurn=c->turn;[self layChart];}if(i==SV_FLOOR){self->floorArea=((const SVChart*)data.bytes)->area;[self layChart];}if(i==SV_CHART||i==SV_FLOOR||i==SV_CTOP)s.layer.hidden=!self->chart;if(i==SV_VIEW)[self unveil];[CATransaction commit];CGImageRelease(m);
            s.busy=false;if(s.again){s.again=false;self.needsDisplay=YES;}
        });
    });
}
-(void)blow:(double)fit{                                    // 风：罗盘里的一层，匀速往下风移，移满一个循环接上
    gusts.hidden=gain<.2f;                                  // 没有风，罗盘上不画风纹
    CALayer *w=slot[SV_WIND].layer;[self mine];double all;sv_dial(&all);fit*=all/sv_dialAt[2];double r=(sv_dialAt[2]-21)*fit,full=sv_dialAt[2]*2*fit;CGSize z=CGSizeMake(full,full*CGImageGetHeight((CGImageRef)w.contents)/CGImageGetWidth((CGImageRef)w.contents));
    bowl.bounds=CGRectMake(0,0,r*2,r*2);bowl.cornerRadius=r;bowl.position=w.position;w.bounds=CGRectMake(0,0,z.width,z.height);double top=r+full/2,loop=z.height-full;w.position=CGPointMake(r,top-z.height/2);
    CABasicAnimation *a=[CABasicAnimation animationWithKeyPath:@"position.y"];a.fromValue=@(top-z.height/2);a.toValue=@(top-z.height/2+loop);a.duration=loop/fit/(40+64*gain);a.repeatCount=HUGE_VALF;[w removeAllAnimations];[w addAnimation:a forKey:@"blow"];
}
-(void)say:(NSString*)text at:(CGPoint)c mark:(float)v of:(int)marks{
    static const bool trail=getenv("NPC_LOG");if(trail)fprintf(stderr,"SAY104 %s\n",text.UTF8String);
    memset(&cue,0,sizeof cue);put97(cue.text,text);cue.at=round(v*240)/240;cue.marks=marks;cueAt=c;cueEnd=CACurrentMediaTime()+1.1;self.needsDisplay=YES;
}
-(void)placeCue:(double)fit{
    const double H=self.bounds.size.height,W=self.bounds.size.width/fit,u=sv_scale();CALayer *l=slot[SV_CUE].layer;const double x=clamp(double(cueAt.x),240*u,W-240*u)*fit;double y=H-clamp(double(cueAt.y),60*u,H/fit-60*u)*fit;
    if(u>1.25)for(int k:{SV_LOG,SV_TOOLS}){const CALayer *o=slot[k].layer;const CGRect r=o.frame;const double w=l.bounds.size.width/2,h=l.bounds.size.height/2;if(o.opacity>0&&o.contents&&x-w<CGRectGetMaxX(r)&&x+w>r.origin.x&&y+h>r.origin.y&&y-h<CGRectGetMaxY(r))y=r.origin.y-h;}      // 宽屏手机上，左上的航程纸伸过了正中：写到它底下去
    l.position=CGPointMake(x,y);
}
-(void)hang:(int)i call:(const SVCall&)c at:(CGPoint)a on:(BOOL)on{   // 牵线的字跟着船和岸走
    CALayer *l=slot[i].layer;double H=self.bounds.size.height,fit=min(self.bounds.size.width/1920,H/1080);CGPoint o=sv_callAt(&c);CGRect r=sv_frame(i);
    CGPoint to=CGPointMake((a.x-o.x+r.size.width/2)*fit,H-(a.y-o.y+r.size.height/2)*fit);BOOL jump=!l.opacity||hypot(l.position.x-to.x,l.position.y-to.y)>200;[CATransaction begin];[CATransaction setDisableActions:jump];if(on)l.position=to;[CATransaction commit];
}
// 底图和记号按眼下放大多少摆好。记号那层是照刚才的样子画的，差的那一截先整层挪、整层推，补画好了自然归位
-(void)layChart{
    if(!chart||!slot[SV_FLOOR].layer)return;const Screen on=self.screen;const double H=self.bounds.size.height,fit=min(self.bounds.size.width/1920,H/1080);const float z=max(1.f,zoom);
    [CATransaction begin];[CATransaction setDisableActions:YES];const CGRect r=sv_chartRect(&on,z,tx,ty);CALayer *f=slot[SV_FLOOR].layer,*m=slot[SV_CHART].layer;
    const CGRect b=area==7?CGRectOffset(sv_worldRect(&on,z,tx,ty),sv_chartSlide(&on,0,turn,z),0):r;f.bounds=CGRectMake(0,0,b.size.width*fit,b.size.height*fit);f.position=CGPointMake(CGRectGetMidX(b)*fit,H-CGRectGetMidY(b)*fit);f.opacity=floorArea==area;      // 换了一片海、底图还没跟上，先别露旧的
    const CGRect a=sv_chartRect(&on,max(1.f,inked[0]),inked[1],inked[2]);const double k=r.size.width/a.size.width,w=on.w,h=on.h;m.bounds=CGRectMake(0,0,w*fit,h*fit);m.opacity=inkedArea==area;
    const double x=r.origin.x-a.origin.x*k+(area==7?sv_chartSlide(&on,inkedTurn,turn,z):0),y=r.origin.y-a.origin.y*k;m.transform=CATransform3DMakeScale(k,k,1);m.position=CGPointMake((x+w*k/2)*fit,H-(y+h*k/2)*fit);[CATransaction commit];
}
// 捏完、拖完那一下，记号跟着图层先到了位，能点的范围还是上一张的：照眼前看到的位置换回去
-(CGPoint)inkAt:(CGPoint)u{
    if(inkedArea!=area)return u;const Screen on=self.screen;if(area==7)u.x-=sv_chartSlide(&on,inkedTurn,turn,max(1.f,zoom));const CGRect r=sv_chartRect(&on,max(1.f,zoom),tx,ty),a=sv_chartRect(&on,max(1.f,inked[0]),inked[1],inked[2]);const double k=a.size.width/r.size.width;return CGPointMake(a.origin.x+(u.x-r.origin.x)*k,a.origin.y+(u.y-r.origin.y)*k);
}
-(void)updateLayer{
    if(!snapshot)return;HudStep cost("摆图层");gripped=trim.hand&&CACurrentMediaTime()<hauled+1;sv_dialHold(gripped);[self mine];
    if(!slot[0].layer){
        static const int order[]={SV_LOG,SV_ROSE,SV_WANT,SV_SHIP,SV_BAND,SV_SAIL,SV_WIND,SV_MINI,SV_SELF,SV_TOOLS,SV_NOTE,SV_PLATE,SV_CUE,SV_HAIL,SV_BOAT,SV_DOOR,SV_DOOR+1,SV_DOOR+2,SV_DOOR+3,SV_DOOR+4,SV_DOOR+5,SV_RANK,SV_WORK,SV_DEED,SV_VIEW,SV_SAID,SV_MENU,SV_FLOOR,SV_CHART,SV_CTOP,SV_ROOM};
        for(int i:order){CALayer *l=[CALayer layer];slot[i].layer=l;if(i!=SV_WIND){[self.layer addSublayer:l];continue;}bowl=[CALayer layer];bowl.masksToBounds=YES;bowl.opacity=.9;[bowl addSublayer:l];[self.layer addSublayer:bowl];}
    }
    if(capturePath)[self capture];
    const BOOL bare=self->bare||deed||building||ranked||vista;       // 大本营那一页开着、正盖着城的时候，别的都收起来
    BOOL port=snapshot->berthed&&!landing;SVSea s=[self seaNow];SVHelm h=[self helmNow];
    static int spread=-1;if(spread!=port)fprintf(stderr,"[港务页] %s\n",(spread=port)?"摊开":"收着");
    if(chart){                                              // 三层各看各的数，变了才重画：捏、拖只动图层，记号跟着补画；翻名册不碰图
        const SVChart c=[self chartNow];auto of=[](const SVChart &q){return [NSData dataWithBytes:&q length:sizeof q];};
        SVChart f;memset(&f,0,sizeof f);f.area=c.area;if(c.area>6)f.tick=c.tick;SVChart m=c;m.at=m.count=m.first=m.nth=m.all=m.book=m.group=0;memset(m.row,0,sizeof m.row);memset(m.far_,0,sizeof m.far_);SVChart t=c;t.zoom=c.zoom>1.001?2:1;t.tx=t.ty=0;t.turn=0;t.path=0;memset(t.px,0,sizeof t.px);memset(t.py,0,sizeof t.py);
        [self part:SV_FLOOR data:of(f) paint:^(const void *p,double k){return sv_chart_floor((const SVChart*)p);}];[self part:SV_CHART data:of(m) paint:^(const void *p,double k){return sv_chart_marks((const SVChart*)p,k);}];
        [self part:SV_CTOP data:of(t) paint:^(const void *p,double k){return sv_chart_top((const SVChart*)p,k);}];[self layChart];
    }else for(int i:{SV_FLOOR,SV_CHART,SV_CTOP})if(slot[i].layer.contents){slot[i].layer.contents=nil;slot[i].key.clear();}
    if(deed)[self part:SV_DEED data:[NSData dataWithBytes:&page length:sizeof page] paint:^(const void *p,double k){return sv_deed((const SVDeed*)p,k);}];
    else if(slot[SV_DEED].layer.contents){slot[SV_DEED].layer.contents=nil;slot[SV_DEED].key.clear();}
    if(building)[self part:SV_WORK data:[NSData dataWithBytes:&work length:sizeof work] paint:^(const void *p,double k){return sv_work((const SVWork*)p,k);}];
    if(ranked)[self part:SV_RANK data:[NSData dataWithBytes:&rank length:sizeof rank] paint:^(const void *p,double k){return sv_rank((const SVRank*)p,k);}];
    if(vista){[self part:SV_VIEW data:[NSData dataWithBytes:&sight length:sizeof sight] paint:^(const void *p,double k){return sv_plate_art((const SVSight*)p,k);}];[self part:SV_SAID data:[NSData dataWithBytes:&sight length:sizeof sight] paint:^(const void *p,double k){return sv_plate_words((const SVSight*)p,k);}];}
    else for(int i:{SV_VIEW,SV_SAID})if(slot[i].layer.contents){slot[i].layer.contents=nil;slot[i].key.clear();[slot[i].layer removeAllAnimations];}
    if(room)[self part:SV_ROOM data:[NSData dataWithBytes:&parlour length:sizeof parlour] paint:^(const void *p,double k){return sv_room((const SVRoom*)p,k);}];
    else if(slot[SV_ROOM].layer.contents){slot[SV_ROOM].layer.contents=nil;slot[SV_ROOM].key.clear();}
    [CATransaction begin];[CATransaction setDisableActions:YES];veil97(slot[SV_ROOM].layer,!room);veil97(slot[SV_VIEW].layer,!vista);veil97(slot[SV_SAID].layer,!vista);veil97(slot[SV_DEED].layer,!deed);veil97(slot[SV_WANT].layer,port);veil97(slot[SV_MINI].layer,port);veil97(slot[SV_SELF].layer,port);veil97(slot[SV_NOTE].layer,port||plate||menu||told||(bare&&!s.blocked&&!s.foes));veil97(slot[SV_MENU].layer,!menu||chart);for(int i:{SV_FLOOR,SV_CHART,SV_CTOP})veil97(slot[i].layer,!chart);veil97(slot[SV_PLATE].layer,!plate||chart);
    [self placeCue:min(self.bounds.size.width/1920,self.bounds.size.height/1080)];
    double pace=calm?0:1;if(bowl.speed!=pace){if(calm){double t=[bowl convertTime:CACurrentMediaTime() fromLayer:nil];bowl.speed=0;bowl.timeOffset=t;}else{double t=bowl.timeOffset;bowl.speed=1;bowl.timeOffset=bowl.beginTime=0;bowl.beginTime=[bowl convertTime:CACurrentMediaTime() fromLayer:nil]-t;}}
    [CATransaction setDisableActions:NO];[CATransaction setAnimationDuration:.12];[CATransaction setAnimationTimingFunction:[CAMediaTimingFunction functionWithName:kCAMediaTimingFunctionLinear]];   // 十分之一秒读一次数，中间匀着转过去
    turn97(slot[SV_WANT],snapshot->order+M_PI_2);turn97(slot[SV_SHIP],snapshot->course+M_PI_2);turn97(slot[SV_SELF],snapshot->course+M_PI_2);turn97(slot[SV_BAND],snapshot->course+M_PI_2+yardBest);turn97(slot[SV_SAIL],snapshot->course+M_PI_2+yard);turn97(slot[SV_WIND],wind+M_PI_2,bowl);
    [self hang:SV_HAIL call:hail at:hailAt on:hailOn];[self hang:SV_BOAT call:boat at:boatAt on:boatOn];for(int i=0;i<doors;i++)[self hang:SV_DOOR+i call:door[i] at:doorAt[i] on:YES];
    [CATransaction setAnimationDuration:.4];for(int i:{SV_LOG,SV_MINI,SV_SELF,SV_TOOLS,SV_ROSE,SV_WANT,SV_SHIP,SV_SAIL})fade97(slot[i].layer,!bare&&!told);fade97(slot[SV_BAND].layer,!bare&&!told&&trim.hand);
    if(!bowl.speed)[CATransaction setDisableActions:YES];fade97(bowl,bare||told?0:.9);[CATransaction setDisableActions:NO];      // 停船时风那一层的钟也停着，淡出会定在半路，直接收
    fade97(slot[SV_HAIL].layer,hailOn&&!chart&&!menu&&!plate&&!told);fade97(slot[SV_BOAT].layer,boatOn&&!chart&&!menu&&!plate&&!told);for(int i=0;i<6;i++)fade97(slot[SV_DOOR+i].layer,i<doors&&!chart&&!menu&&!plate&&!told&&!bare);fade97(slot[SV_WORK].layer,building);fade97(slot[SV_RANK].layer,ranked);
    [CATransaction setAnimationDuration:.45];fade97(slot[SV_CUE].layer,!chart&&!told&&CACurrentMediaTime()<cueEnd);
    [CATransaction commit];
    static int snap=getenv("HUD_SNAP")?atoi(getenv("HUD_SNAP")):-1;if(snap>=0&&!snap--){      // 验图层：HUD_SNAP=第几遍，把窗口里真叠出来的和离屏整张画的各存一张，两张该一样
        const double z=self.window?self.window.backingScaleFactor:2;CGContextRef c=CGBitmapContextCreate(NULL,size_t(self.bounds.size.width*z),size_t(self.bounds.size.height*z),8,0,CGColorSpaceCreateWithName(kCGColorSpaceSRGB),(CGBitmapInfo)kCGImageAlphaPremultipliedFirst|kCGBitmapByteOrder32Little);
        CGContextScaleCTM(c,z,z);[self.layer renderInContext:c];CGImageRef m=CGBitmapContextCreateImage(c),q=[self still:self.screen scale:self.screen.pxW/self.screen.w];[stage_png(m) writeToFile:@"/tmp/hud_layers.png" atomically:YES];[stage_png(q) writeToFile:@"/tmp/hud_still.png" atomically:YES];CGImageRelease(m);CGImageRelease(q);CGContextRelease(c);fprintf(stderr,"HUDSNAP 存好\n");
    }
    if(told)[self drawTale];
    if(chart)return;
    auto data=[](const void *p,size_t n){return [NSData dataWithBytes:p length:n];};
    struct Page{SVSea s;SVBerth b;};Page page;memset(&page,0,sizeof page);page.s=s;auto &log=page.s;log.rate=0;log.held=log.zoom=log.fixed=log.blocked=log.foes=log.hunting=log.mates=log.sight=log.dock=log.docking=log.lamp=log.hull=0;memset(log.note,0,sizeof log.note);if(port)page.b=[self berthNow];int in=port;
    // 只有写在纸上的才算变了：手机上那张小日志没有里程，别为它重画；经纬度是取整了的，过一度才变，测量不出来时不写
    log.spy=log.raid=log.probe=log.slow=log.leap=log.unsaved=0;log.tired=log.tired<20?0:log.tired<50?20:50;if(port)log.wind=log.knots=log.set=0;else{if(sv_finger())log.set=0;if(!log.automatic||sv_tight())log.via=log.leg=log.legs=0,log.left=log.sailed=0;if(sv_tight()){log.off=log.resume=log.automatic=0,log.all=-1;if(log.lost)log.x=log.y=0;}}
    SVTools tool;memset(&tool,0,sizeof tool);tool.rate=s.rate;tool.automatic=snapshot->gear>0&&snapshot->clock()>snapshot->cruise()*1.05;tool.held=s.held;tool.fixed=s.fixed;tool.log=diary;if(diary&&!plate)tool.dues=dues,tool.ready=min(ready,dues);tool.hand=trim.on;SVMenu set=[self menuNow];
    SVSea note;memset(&note,0,sizeof note);note.blocked=s.blocked;note.dock=s.dock;note.docking=s.docking;note.lamp=s.lamp;note.land=s.land;note.foes=s.foes;note.fled=s.fled;note.hunting=s.hunting;note.sight=s.sight;memcpy(note.foe,s.foe,sizeof note.foe);note.spy=s.spy;note.raid=s.raid;note.probe=s.probe;note.slow=s.slow;note.leap=s.leap;note.berthed=port;note.unsaved=s.unsaved;memcpy(note.note,s.note,sizeof note.note);
    [self part:SV_LOG data:data(&page,sizeof page) paint:^(const void *p,double k){auto &g=*(const Page*)p;return sv_log(&g.s,in?&g.b:NULL,k);}];
    [self part:SV_NOTE data:data(&note,sizeof note) paint:^(const void *p,double k){return sv_note((const SVSea*)p,k);}];
    struct{float wind;int hold;}rose={h.wind,trim.hand&&!s.berthed};[self part:SV_ROSE data:data(&rose,sizeof rose) paint:^(const void *p,double k){return sv_rose(*(const float*)p,((const int*)p)[1],k);}];
    [self part:SV_WANT data:data("want",4) paint:^(const void*,double k){return sv_want(k);}];
    if(*cue.text)[self part:SV_CUE data:data(&cue,sizeof cue) paint:^(const void *p,double k){return sv_cue((const SVCue*)p,k);}];
    if(hailOn)[self part:SV_HAIL data:data(&hail,sizeof hail) paint:^(const void *p,double k){return sv_call((const SVCall*)p,SV_HAIL,k);}];
    if(boatOn)[self part:SV_BOAT data:data(&boat,sizeof boat) paint:^(const void *p,double k){return sv_call((const SVCall*)p,SV_BOAT,k);}];
    for(int i=0;i<doors;i++)[self part:SV_DOOR+i data:data(door+i,sizeof *door) paint:^(const void *p,double k){return sv_call((const SVCall*)p,SV_DOOR,k);}];
    if(plate)guide.omen=*s.omen!=0,[self part:SV_PLATE data:data(&guide,sizeof guide) paint:^(const void *p,double k){return sv_plate((const SVGuide*)p,k);}];
    [self part:SV_TOOLS data:data(&tool,sizeof tool) paint:^(const void *p,double k){return sv_tools((const SVTools*)p,k);}];
    if(menu)[self part:SV_MENU data:data(&set,sizeof set) paint:^(const void *p,double k){return sv_menu((const SVMenu*)p,k);}];
    [self part:SV_SHIP data:data(&hull,sizeof hull) paint:^(const void *p,double k){return sv_ship(*(const int*)p,k);}];
    struct Cloth{float set;SVTrim t;};Cloth cloth;memset(&cloth,0,sizeof cloth);cloth.set=h.set;if(trim.hand)cloth.t.hand=1,cloth.t.share=trim.share;SVTrim band=trim;band.on=band.share=0;
    [self part:SV_SAIL data:data(&cloth,sizeof cloth) paint:^(const void *p,double k){auto &c=*(const Cloth*)p;return sv_sail(c.set,&c.t,k);}];
    if(trim.hand)[self part:SV_BAND data:data(&band,sizeof band) paint:^(const void *p,double k){return sv_band((const SVTrim*)p,k);}];
    [self part:SV_WIND data:data(&h.gain,sizeof h.gain) paint:^(const void *p,double k){return sv_wind(*(const int*)p,k);}];
    SVMini m=[self miniNow];m.head=9;auto held_=coast;auto atlas=snapshot->atlas;if(!held_)held_=coast=std::make_shared<Coast97>();
    [self part:SV_SELF data:data("self",4) paint:^(const void*,double k){return sv_self(k);}];
    [self part:SV_MINI data:data(&m,sizeof m) paint:^(const void *p,double k){auto &m=*(const SVMini*)p;[PilotHUD chart:held_ on:*atlas near:m];return sv_mini(&m,held_->image,coastRect97(held_->at,m.x,m.y),k);}];
}
+(void)chart:(std::shared_ptr<Coast97>)c on:(const passage::Ocean&)water near:(const SVMini&)m{    // 船走出留边才重画海岸
    passage::V at{m.x*passage::cell,m.y*passage::cell};auto d=passage::rel(at,c->at);double spare=(miniSpare-1)*passage::cell;
    if(c->image&&fabs(d.x)<spare&&fabs(d.y)<spare&&c->dug==passage::Ocean::dug)return;CGImageRelease(c->image);c->at=at;c->dug=passage::Ocean::dug;      /* 运河通了、换了档：水道跟着变 */c->image=coastline97(water,at);
}
-(CGImageRef)still:(Screen)on scale:(double)k{            // 同一套数据叠成一张，出图和自检用。k：画布一个单位画几个像素
    SVSea s=[self seaNow];SVHelm h=[self helmNow];auto m=std::make_shared<SVMini>([self miniNow]);auto c=std::make_shared<SVChart>();if(chart)*c=[self chartNow];SVBerth b=[self berthNow];BOOL page=chart,port=s.berthed;
    auto shore=std::make_shared<Coast97>();auto atlas=snapshot->atlas;SVCue say=cue;const BOOL help=plate;SVGuide how=guide;how.omen=*omen&&!snapshot->berthed;__block CGImageRef out;
    double dim=page||help||menu?0:dusk;int at=hot,clean=bare;BOOL open=menu;SVMenu set=[self menuNow];dispatch_sync(sv_desk(),^{sv_dusk(dim);sv_hot(at);[PilotHUD chart:shore on:*atlas near:*m];out=sv_still(&s,&h,m.get(),shore->image,coastRect97(shore->at,m->x,m->y),port?&b:NULL,page?c.get():NULL,&say,open?&set:NULL,help?&how:NULL,clean,&on,k);});
    const BOOL knob=!port&&self.unpaged&&on.tap>0;if((!doors&&!knob)||page||help||open)return out;const size_t W=CGImageGetWidth(out),H=CGImageGetHeight(out);CGColorSpaceRef hue=CGColorSpaceCreateWithName(kCGColorSpaceSRGB);CGContextRef pen=CGBitmapContextCreate(NULL,W,H,8,0,hue,kCGImageAlphaPremultipliedLast);CGColorSpaceRelease(hue);CGContextDrawImage(pen,CGRectMake(0,0,W,H),out);CGImageRelease(out);
    for(int i=0;i<doors;i++){const SVCall c=door[i];__block CGImageRef tag;dispatch_sync(sv_desk(),^{tag=sv_call(&c,SV_DOOR,k);});const CGPoint o=sv_callAt(&c);const CGRect r=sv_frame(SV_DOOR);CGContextDrawImage(pen,CGRectMake((doorAt[i].x-o.x)*k,H-(doorAt[i].y-o.y+r.size.height)*k,r.size.width*k,r.size.height*k),tag);CGImageRelease(tag);}
    if(knob){__block CGImageRef m;const Screen q=on;dispatch_sync(sv_desk(),^{m=sv_moor(&q,0,k);});const CGRect r=sv_moorBox(&on);CGContextDrawImage(pen,CGRectMake(r.origin.x*k,H-CGRectGetMaxY(r)*k,r.size.width*k,r.size.height*k),m);CGImageRelease(m);}      // 停泊钮在窗口里是另一层，这里补上
    out=CGBitmapContextCreateImage(pen);CGContextRelease(pen);return out;
}
-(void)capture{
    NSString *file=capturePath;capturePath=nil;CGImageRef m=[self still:self.screen scale:self.screen.pxW/self.screen.w];++pendingWrites;
    dispatch_async(dispatch_get_global_queue(QOS_CLASS_UTILITY,0),^{
        @autoreleasepool{NSData *png=stage_png(m);CGImageRelease(m);if(![png writeToFile:file atomically:YES])abort();}
        dispatch_async(dispatch_get_main_queue(),^{--self->pendingWrites;});
    });
}
@end
// 图解要指着船身：船在画布上哪里，和 gesture.inc 的 glass 一个算式；八个单位一格，免得浪一晃就重画
static SVGuide guideNow(Sea &sea,double W,double H){
    auto &p=sea.p;const double size=sea.unit(sea.caravel),x=W/2+MIDDLE_H*1.015*p.focus.x/p.distance,y=(H-MIDDLE_H)/2+MIDDLE_H*(p.horizon+(p.eye-3*size)*1.015/p.distance);
    return {float(8*round(x/8)),float(8*round(y/8)),sea.nav.berthed,0};
}
// 离屏出图：HUD_OUT=文件，HUD_SEE=helm|haul|berth|dock|plate|sky|menu|bare|chart:港号|globe:港号，与窗口里同一套画法
void stillHUD(Sea &sea,int w,int h,float points){       // points：按手机、平板的样子出，画面有多少点宽；0 是 Mac
    const char *file=getenv("HUD_OUT");if(!file)return;PilotHUD *v=[PilotHUD new];const char *see=getenv("HUD_SEE")?:"";int id=11;auto &n=sea.nav;
    if(!strcmp(see,"berth")){n.berthed=true;n.automatic=false;n.speed=n.sail=0;}
    if(const char *w=getenv("HUD_DO")){                      // 纸条上摆哪几样：p 探索 f 旁边有船队 s 看得了底细 d 港口锚地 D 离锚地还远 l 瞬间移动 h 正追着，连着写
        n.manual();v->probe=strchr(w,'p')!=nullptr;v->spy=strchr(w,'s')!=nullptr;v->leaps=strchr(w,'l')!=nullptr;if(strchr(w,'f'))n.foes=5,n.sight=700;n.hunting=strchr(w,'h')!=nullptr;n.notice.clear();
        if(strchr(w,'d'))n.door=n.nearby=n.last;if(strchr(w,'D'))n.door=n.last,n.nearby=-1;if(v->leaps)n.bound=true,n.mark=n.pos+passage::V{2000,0};}
    if(getenv("HUD_LOST"))v->lost=max(1,atoi(getenv("HUD_LOST")));      // 1 没带测量员 2 测量术不够
    if(!strcmp(see,"helm")||!strcmp(see,"haul"))n.manual();if(!strcmp(see,"haul"))sv_dialHold(1);      // haul：手正按着罗盘转帆，要配 TRIM=1
    if(!strcmp(see,"dock"))n.door=n.harbour=n.last,n.bound=true;      // 正驶进锚地：纸条上话最长的一种
    if(getenv("HUD_HOT"))v->hot=atoi(getenv("HUD_HOT"));
    if(getenv("HUD_RAID"))v->raid=atoi(getenv("HUD_RAID"))+1;if(getenv("HUD_AWAY"))n.nearby=-1;      // 当成还没到锚地
    if(getenv("HUD_NOTE"))n.notice=getenv("HUD_NOTE");
    if(getenv("HUD_SPOTS")){n.charted.fill(true);for(int i=0;i<97;i++)n.ruin[i]=i%9==2?1+i%24+(i%24==1):0;if(const int k=atoi(getenv("HUD_SPOTS"));k>0)n.landmark=k-1;}      // 名胜全标上；给个数就当正往第几处去
    if(sscanf(see,"chart:%d",&id)==1||sscanf(see,"globe:%d",&id)==1)n.discovered[id]=true;
    [v read:sea];
    if(sscanf(see,"deed:%d:%d",&v->page.site,&v->page.level)==2){auto &q=v->page;static const char *const P[6]={"纳尔维克","卡里比布","鳕角","孟特维的亚","塔希提","海南"};q.gold=getenv("DEED_GOLD")?atoll(getenv("DEED_GOLD")):120000;q.owed=q.level?6000:0;strlcpy(q.place,P[q.site],sizeof q.place);strlcpy(q.name,q.level?"望海城":P[q.site],sizeof q.name);
        char z[60];snprintf(z,sizeof z,"%dx%d@%f",w,h,points);const Screen on=screen_named(z);__block CGImageRef m;const bool work=getenv("DEED_WORK");v->work=SVWork{120,getenv("DEED_NIGHT")!=nullptr,0,"立架上梁"};v->rank=SVRank{"集镇","望海城　每月税 2000 → 5000"};
        dispatch_sync(sv_desk(),^{sv_screen(&on);const double k=w/on.w;if(!work){m=sv_deed(&v->page,k);return;}CGContextRef c=CGBitmapContextCreate(NULL,w,h,8,0,CGColorSpaceCreateWithName(kCGColorSpaceSRGB),kCGImageAlphaPremultipliedLast);for(int part:{SV_WORK,SV_RANK}){CGImageRef q=part==SV_WORK?sv_work(&v->work,k):sv_rank(&v->rank,k);const CGRect r=sv_frame(part);CGContextDrawImage(c,CGRectMake(r.origin.x*k,h-(r.origin.y+r.size.height)*k,r.size.width*k,r.size.height*k),q);}m=CGBitmapContextCreateImage(c);});[stage_png(m) writeToFile:@(file) atomically:YES];return;}
    if(int have=0;sscanf(see,"room:%d:%d:%d",&v->parlour.site,&have,&v->parlour.table)>=2){v->parlour.have=have;v->parlour.look=getenv("ROOM_LOOK")?atoi(getenv("ROOM_LOOK")):-1;if(const char *g=getenv("ROOM_PROOF")){static const char *const S[7]={"北海","地中海","非洲","印度洋","东南亚","东亚","新大陆"},*const N[7]={"狩猎之神乌勒尔的弓箭","肯毕西斯的王冠","阿克斯姆王的金印","吠陀本集","库德里的永久护符","秦始皇的长信宫灯","水晶头骨"};for(int i=0;i<7;i++){auto &q=v->parlour.proof[i];strlcpy(q.sea,S[i],sizeof q.sea);if(g[i]=='1'||g[i]=='2')q.item=149+i,q.day=g[i]=='1'?400+i*77:0,strlcpy(q.name,N[i],sizeof q.name);}}put97(v->parlour.name,@"望海居");if(const char *g=getenv("ROOM_GONE")){char m[32]="";sscanf(g,"%d:%31s",&v->parlour.gone,m);strlcpy(v->parlour.mate,m,sizeof v->parlour.mate);}char z[60];snprintf(z,sizeof z,"%dx%d@%f",w,h,points);const Screen on=screen_named(z);__block CGImageRef m;dispatch_sync(sv_desk(),^{sv_screen(&on);m=sv_room(&v->parlour,w/on.w);});[stage_png(m) writeToFile:@(file) atomically:YES];CGImageRelease(m);return;}
    if(int a=0,b=0,c=0,d=0;getenv("HUD_CREW")&&sscanf(getenv("HUD_CREW"),"%d,%d,%d,%d",&a,&b,&c,&d)==4)v->aboard=a,v->needed=b,v->snapshot->weary=c,v->snapshot->casks=v->snapshot->bread=d;      // 水手几名、要几名、疲劳、水粮几天
    if(!strcmp(see,"berth"))v->hot=36;if(!strcmp(see,"plate"))v->plate=YES;if(!strcmp(see,"menu"))v->menu=YES;if(!strcmp(see,"bare"))v->bare=YES;if(getenv("HUD_FIXED"))v->snapshot->cameraRig.fixed=true;if(getenv("HUD_HELD"))v->held=YES;if(!strcmp(see,"sky")){put97(v->cue.text,@"多云涌浪");v->cue.at=2/6.;v->cue.marks=6;}
    if(sscanf(see,"chart:%d",&id)==1||sscanf(see,"globe:%d",&id)==1){if(getenv("HUD_LEAP"))v->leaps=YES;if(getenv("HUD_QUAY"))v->quay=YES;if(getenv("SEAS_KEEP"))sv_seas([](LBSeas*){return false;});[v openChart];if(const auto at=std::find(v->links.begin(),v->links.end(),id);at!=v->links.end())[v choose:at-v->links.begin()];if(see[0]=='g')[v turn:7];if(const char *q=getenv("HUD_SAIL")){v->sail=atoi(q)+1;}if(double x,y;getenv("HUD_SEA")&&sscanf(getenv("HUD_SEA"),"%lf,%lf",&x,&y)==2){v->asea=YES;v->seaAt=passage::V{x,y}*passage::cell;strlcpy(v->seaName,"一处海面",sizeof v->seaName);}if(getenv("HUD_SLIM"))[v fold:YES];if(const char *q=getenv("HUD_ZOOM"))v->pending97=atof(q);}      // HUD_SLIM：右边那张纸收着；HUD_ZOOM=几倍：照着选中的那处放大；HUD_SAIL=几号舰队：看它的牌子
    if(int what=0;sscanf(see,"view:%d",&what)==1){v->sight=vistaOf(what,getenv("VIEW_FOUND")?atoi(getenv("VIEW_FOUND")):0,3);char z[60];snprintf(z,sizeof z,"%dx%d@%f",w,h,points);const Screen on=screen_named(z);__block CGImageRef m;      // 全幅画：view:第几张（编号见 vista.h）
        dispatch_sync(sv_desk(),^{sv_screen(&on);CGContextRef c=CGBitmapContextCreate(NULL,w,h,8,0,CGColorSpaceCreateWithName(kCGColorSpaceSRGB),kCGImageAlphaPremultipliedLast);for(int k=0;k<2;k++){CGImageRef q=k?sv_plate_words(&v->sight,w/on.w):sv_plate_art(&v->sight,w/on.w);CGContextDrawImage(c,CGRectMake(0,0,w,h),q);CGImageRelease(q);}m=CGBitmapContextCreateImage(c);CGContextRelease(c);});[stage_png(m) writeToFile:@(file) atomically:YES];CGImageRelease(m);return;}
    if(char name[60],note[160];sscanf(see,"rank:%59[^:]:%159[^\n]",name,note)==2){v->rank.low=1;put97(v->rank.name,@(name));put97(v->rank.note,@(note));char z[60];snprintf(z,sizeof z,"%dx%d@%f",w,h,points);const Screen on=screen_named(z);__block CGImageRef m;dispatch_sync(sv_desk(),^{sv_screen(&on);m=sv_rank(&v->rank,w/on.w);});[stage_png(m) writeToFile:@(file) atomically:YES];CGImageRelease(m);return;}      // 天上那行名号：rank:名字:底下一行
    char size[60];snprintf(size,sizeof size,"%dx%d@%f",w,h,points);const Screen on=screen_named(getenv("HUD_SCREEN")?:size);
    __block double unit=1;dispatch_sync(sv_desk(),^{sv_screen(&on);unit=sv_scale();});v->guide=guideNow(sea,on.w,on.h);int kinds[6];v->doors=signsNow(sea,NSMakeSize(on.w,on.h),unit,0,v->door,v->doorAt,kinds);
    if(v->pending97>1&&v->chart){const passage::V at=[v placeOf:v->links[v->selected]];const CGPoint u=sv_chartSpot(&on,v->area,v->turn,at.x/passage::cell,at.y/passage::cell,1,0,0);v->zoom=1;v->tx=v->ty=0;sv_chartGrow(&on,u.x,u.y,v->pending97,&v->zoom,&v->tx,&v->ty);sv_chartShow(&on,v->area,v->turn,at.x/passage::cell,at.y/passage::cell,&v->zoom,&v->tx,&v->ty);}
    if(getenv("MOOR_SWEEP"))dispatch_sync(sv_desk(),^{       // 走查：拇指在推舵那块地方挨处落，舵轮和铁锚叠不叠、舵轮挪开了多远。old 是不让位的老样子
        const double size=300*sv_scale();for(int omen=0;omen<3;omen++){const double roof=omen<2?sv_logFoot(omen):on.top+24*sv_scale();int all=0,old=0,bad=0,far=0;double most=0;sv_moorDown();const CGRect rest=sv_moorBox(&on);
            for(double y=on.h*.40;y<on.h-on.bottom;y+=12)for(double x=on.left;x<on.w*.40;x+=12){if(CGRectContainsPoint(CGRectInset(rest,-8,-8),CGPointMake(x,y)))continue;const CGPoint c=CGPointMake(clamp(x,size*.55,on.w-size),clamp(y,size,on.h-size*.55));
                auto over=[&](CGPoint q,CGRect b){return hypot(q.x-clamp(double(q.x),double(CGRectGetMinX(b)),double(CGRectGetMaxX(b))),q.y-clamp(double(q.y),double(CGRectGetMinY(b)),double(CGRectGetMaxY(b))))<size/2;};all++;old+=over(c,rest);
                const CGPoint q=sv_moorPart(&on,c,size/2,roof,on.h-size*.55);bad+=over(q,sv_moorBox(&on))||sv_moorBox(&on).origin.y<min(roof,double(rest.origin.y))-1;const double d=hypot(q.x-c.x,q.y-c.y);most=max(most,d);far+=d>size*.25;sv_moorDown();}
            fprintf(stderr,"[让位] %s：落指 %d 处，老样子叠 %d，现在叠 %d；舵轮自己挪过四分之一轮的 %d 处，最远 %.0f（轮径 %.0f）\n",omen==0?"航行":omen==1?"航行，挂着小签":"海战",all,old,bad,far,most,size);}});
    CGImageRef m=[v still:on scale:w/on.w];[stage_png(m) writeToFile:@(file) atomically:YES];CGImageRelease(m);
}
