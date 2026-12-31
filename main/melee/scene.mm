// 白刃战这个场景：进场给 MeleeEnter，离场交 MeleeLeave。规矩见 交接/接口.md 第三、四、五节。
// 怎么打在 spar（单挑）、brawl（全员一对一），怎么画在 melee、board，声音在 ear；这里只管一场接一场、把输入递过去、把结果交回去。
#import "../app/shell.h"
#include "../app/options.h"
#include "board.h"
#include "ear.h"
#include "vista.h"
#include "../roster105.h"
#include <mutex>
using namespace std;
__attribute__((used)) static const void*const emit[]={(const void*)&melee_call,(const void*)&melee_judge};      // 这两个写在 rules.h 里；这里落成实体，只包含 scenes.h 的也链接得到
static NSString*root(){return shell_path(@"");}
// 贴上以前先读好的：两个人的动作表、音效。只占内存。拿着不放，开场时就不用再读
static mutex gate;static vector<shared_ptr<const bout::Man>> early;static unsigned turn=0;
bool melee_staged(const MeleeEnter*e){return show::boards(root(),e->type[0]);}
void melee_plan(const MeleeEnter*e){
 unsigned me;{lock_guard<mutex> l(gate);me=++turn;early.clear();}if(!e||!melee_staged(e))return;const auto t=melee::tale(*e);const int a=e->mine[t.duelist<0?e->me:t.duelist].id,b=e->lord.id,hero=e->mine[e->me].id;NSString*home=root();
 dispatch_async(dispatch_get_global_queue(QOS_CLASS_UTILITY,0),^{string why;foley::open(string(home.UTF8String)+"/melee/sfx",&why);for(int id:{a,b})if(auto m=show::man(home,show::figure(id,hero),&why)){lock_guard<mutex> l(gate);if(me==turn)early.push_back(m);}});}
struct Next{mutex gate;shared_ptr<spar::Duel> duel;bool done=false;};      // 群战打着时在后台备的那局单挑
@interface MeleeScene:NSObject<Scene>
// 离线出片用
-(void)film:(float)hand;                                     // 声音不接喇叭，改由 pull 来取；hand 是手动打的把握（0–1），负数就自动打
-(BOOL)settled;                                              // 该排的排完了，眼下和下一格都画得了
-(void)pull:(float*)stereo count:(int)n;                     // 往下混 n 个采样
@end
@implementation MeleeScene{
 @public Stock*stock;MeleeEnter enter;melee::Tale tale;
 @private shared_ptr<brawl::Brawl> crowd;shared_ptr<spar::Duel> duel;unique_ptr<board::Board> board;unique_ptr<Ear> ear;shared_ptr<Next> coming;
 id<MTLTexture> plate,spare;shared_ptr<atomic<int>> brush;id<MTLRenderPipelineState> lay;      // plate 是正摆着的一格；spare 是下一格，brush 说它画到哪了：0 没动笔，1 正画，2 画好了
 double owed,light,think,meet,air;float skill;int frame,mode;bool begun,fresh,calm,done,filming;
}
static int bust(int id){return id>=0&&id<People105?face105[id].bust:-1;}
static NSString*title(int id){return id>=0&&id<People105?@(face105[id].name):@"";}
-(bool)open:(string*)why{
 auto d=[MTLRenderPipelineDescriptor new];auto lib=shell_library(@"melee");d.vertexFunction=[lib newFunctionWithName:@"fullV"];d.fragmentFunction=[lib newFunctionWithName:@"plainF"];d.colorAttachments[0].pixelFormat=MTLPixelFormatBGRA8Unorm;if(!(lay=shell_render(d)))return false;
 light=0;if(!(board=board::open(stock.device,root(),title(enter.mine[tale.duelist<0?enter.me:tale.duelist].id),title(enter.lord.id),bust(enter.mine[tale.duelist<0?enter.me:tale.duelist].id),bust(enter.lord.id),why)))return false;
 if(enter.mode!=MELEE_DUEL&&!(crowd=brawl::open(stock.device,root(),enter,tale,why)))return false;
 if(!crowd&&!(duel=[self next:why]))return false;ear=ear_open(true,.8f+.9f*enter.swell);if(crowd&&tale.duelist>=0)[self fetch];return true;}
-(shared_ptr<spar::Duel>)next:(string*)why{return spar::open(stock.device,root(),enter,tale.duelist,tale.dice,enter.type[0],why);}
-(void)fetch{                                                // 赢了敌提督本人，接着和他单挑：群战打着的时候就在后台备好
 auto q=coming=make_shared<Next>();auto dev=stock.device;const auto e=enter;const int who=tale.duelist;const unsigned dice=tale.dice;
 dispatch_async(dispatch_get_global_queue(QOS_CLASS_USER_INITIATED,0),^{string why;auto d=spar::open(dev,root(),e,who,dice,e.type[0],&why);if(!d)NSLog(@"接着的单挑演不了：%s",why.c_str());lock_guard<mutex> l(q->gate);q->duel=d;q->done=true;});}
-(void)film:(float)h{filming=true;skill=h;mode=-1;ear=ear_open(false,.8f+.9f*enter.swell);}
-(BOOL)settled{if(duel)return begun?duel->settled():duel->ready();if(!begun)return crowd->ready();if(crowd->look().mode!=brawl::DONE)return crowd->settled();if(!coming)return true;lock_guard<mutex> l(coming->gate);return coming->done;}
-(void)pull:(float*)stereo count:(int)n{ear->pull(stereo,n);}
-(void)play:(double)dt{                                      // 替玩家打：想一会儿，轮到自己随便点一处，他出刀时照把握点中或点偏
 auto&l=duel->look();if(l.mode!=mode)mode=l.mode,think=.3+.25*fabs(sin(frame*12.9));think-=dt;
 if(think<0){if(l.mode==spar::ASK){auto&z=l.zone[frame%3];duel->tap(z.x,z.y);}else if(l.mode==spar::CALL)duel->tap(0,0);else if(l.mode==spar::TELL)duel->tap(fabs(sin(frame*78.2))<skill?l.blade.x:l.blade.x-200,l.blade.y);}frame++;}
-(void)resize{for(id<MTLTexture> t in @[plate?:(id)NSNull.null,spare?:(id)NSNull.null])if((id)t!=NSNull.null)[stock drop:t];plate=spare=nil;}
-(void)hush:(BOOL)on{calm=on;}
-(void)input:(SceneInput)i{
 const bool two=option_get(OPTION_MELEE_FAST),hand=option_get(OPTION_MELEE_AUTO);auto pass=[&]{if(duel)duel->skip();else crowd->skip();};
 if(duel&&meet<board::MEET){if(begun&&(i.kind==INPUT_DOWN||(i.kind==INPUT_KEY&&!i.again)))meet=max(meet,board::PART);return;}      // 亮相时点一下就收
 if(i.kind==INPUT_DOWN){
  switch(board->touch(*shell_screen(),i.x,i.y)){case board::AUTO:option_set(OPTION_MELEE_AUTO,!hand);return;case board::FAST:option_set(OPTION_MELEE_FAST,!two);return;case board::SKIP:pass();return;default:break;}
  if(duel){auto w=duel->world({i.x/shell_screen()->w,i.y/shell_screen()->h});duel->tap(w.x,w.y);}
 }else if(i.kind==INPUT_KEY&&!i.again)switch(i.key){         // 上劈、左右扫、下挑；n 自动，2 倍速，3 跳过
  case 'n':if(duel)option_set(OPTION_MELEE_AUTO,!hand);break;case '2':option_set(OPTION_MELEE_FAST,!two);break;case '3':pass();break;
  case '\r':case ' ':if(duel){const int m=duel->look().mode;if(m==spar::RUSH||m==spar::TELL||m==spar::CALL)duel->press('C');}break;      // 他出刀时点他的刀、放斩
  case 0xF700:if(duel)duel->press('B');break;case 0xF701:if(duel)duel->press('A');break;case 0xF702:case 0xF703:if(duel)duel->press('C');break;}}
-(void)draw:(SceneFrame)f{
 ear->loud(calm||shell_quiet()?0:shell_loud());
 const double dt=calm?0:f.dt;const bool two=option_get(OPTION_MELEE_FAST),automatic=filming?skill<0:option_get(OPTION_MELEE_AUTO);const Screen S=*shell_screen();
 if(!plate){brush=make_shared<atomic<int>>(0);auto d=[MTLTextureDescriptor texture2DDescriptorWithPixelFormat:f.to.pixelFormat width:S.pxW height:S.pxH mipmapped:NO];d.usage=MTLTextureUsageRenderTarget|MTLTextureUsageShaderRead;d.storageMode=MTLStorageModePrivate;plate=[stock texture:d name:@"白刃战画面"];if(!f.offline)spare=[stock texture:d name:@"白刃战下一格"];fresh=false;}
 if(*brush==2){*brush=0;swap(plate,spare);fresh=true;}      // 下一格画好了，换上
 if(!begun)begun=duel?duel->ready():crowd->ready();        // 开场的东西备齐了才动
 if(begun&&!done&&dt>0){
  vector<spar::Sound> heard;if(duel&&meet<board::MEET){const double was=meet;meet+=dt*(two?2:1);if(was<board::CROSS&&meet>=board::CROSS)duel->face(0);duel->hear(heard);}      // 亮相演完才开打
  else if(duel){if(filming&&!automatic)[self play:dt];duel->step(dt,automatic,two);if(static const bool tell=getenv("STICK_LOG");tell&&duel->look().mode!=mode){auto&l=duel->look();mode=l.mode;auto at=[&](spar::Spot q){return duel->place(q);};const auto b=at(l.blade),h=at(l.zone[1]),w=at(l.zone[2]),f=at(l.zone[0]);fprintf(stderr,"DUEL %.3f %d 招 %d 血 %d %d 刀 %.4f %.4f 头 %.4f %.4f 腰 %.4f %.4f 腿 %.4f %.4f\n",duel->frame(),l.mode,l.round,l.hp[0],l.hp[1],b.x,b.y,h.x,h.y,w.x,w.y,f.x,f.y);}duel->hear(heard);}else{crowd->step(dt,two);crowd->hear(heard);}ear->play(heard);
  if(!duel&&crowd->look().mode==brawl::DONE){auto q=coming;unique_lock<mutex> l;if(q)l=unique_lock<mutex>(q->gate);if(q&&!q->done);else if(q&&q->duel){light=0;duel=q->duel;crowd=nullptr;begun=fresh=false;meet=0;brush=make_shared<atomic<int>>(0);}else [self finish];}      // 单挑那局备不出来，就停在群战的结果
  else if(duel&&duel->look().mode==spar::DONE)[self finish];
 }
 // 背景和人每秒 24 格，界面每一刷叠一遍。新的一格另排一队慢慢画，画好才换上，上屏那一刷不等它；上一格还没画完就先不起下一格。出片时当场画完
 owed+=dt*24;if(begun&&(!fresh||owed>=1)&&*brush==0){
  id<MTLCommandBuffer> cb=f.offline?f.cb:[stock.queue commandBuffer];auto to=f.offline?plate:spare;bool good;
  owed=min(owed-floor(owed),1.);air+=dt>0?1/24.:0;Vista v;v.sway=vista::rock(air,enter.swell);v.time=air;v.seed=enter.seed;if(crowd&&S.w>0)crowd->inset=max(.045,max(S.left,S.right)/double(S.w));good=duel?duel->draw(cb,to,v):crowd->draw(cb,to,v);
  if(f.offline)fresh|=good;else{auto b=brush;if(good){*b=1;[cb addCompletedHandler:^(id<MTLCommandBuffer>){*b=2;}];}[cb commit];}}
 if(fresh)light=min(1.,light+f.dt/.28);auto p=[MTLRenderPassDescriptor new];p.colorAttachments[0].texture=f.to;p.colorAttachments[0].storeAction=MTLStoreActionStore;auto e=[f.cb renderCommandEncoderWithDescriptor:p];[e setRenderPipelineState:lay];[e setFragmentTexture:plate atIndex:0];[e drawPrimitives:MTLPrimitiveTypeTriangle vertexStart:0 vertexCount:3];      // 底和界面一趟画完，不来回倒整张画布
 if(duel&&meet<board::MEET)board->meet(e,f.to,*duel,S,automatic,two,meet,dt*(two?2:1),light);else if(duel)board->draw(e,f.to,*duel,S,automatic,two,dt,light);else board->draw(e,f.to,*crowd,S,two,dt,light);}
-(void)finish{                                               // 群战的结果早就定了；单挑手动打的跟着玩家走，水手按群战扣过以后的再扣
 done=true;ear->fade();MeleeLeave q=tale.leave;if(duel){MeleeLeave d{};duel->leave(&d,enter.crew[0],enter.crew[1]);if(enter.mode!=MELEE_DUEL){for(int k=0;k<2;k++){d.wins[k]=q.wins[k];d.crewLost[k]=min(enter.crew[k],d.crewLost[k]+5*q.wins[1-k]);}}q=d;}melee_over(&q);}
@end
id<Scene> melee_open(Stock*stock,const MeleeEnter*e,NSString**why){
 auto s=[MeleeScene new];s->stock=stock;s->enter=*e;s->tale=melee::tale(*e);string bad;if(!s->tale.leave.fought)bad="我方不到四个人，没打成";
 if(!bad.empty()||![s open:&bad]){if(why)*why=@(bad.c_str());return nil;}{lock_guard<mutex> l(gate);early.clear();}return s;}
