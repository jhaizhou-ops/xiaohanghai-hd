// 排局：给两个人和一串攻防，排出每一格两人用哪张图、站在哪、什么时候碰上。24 格一秒。
// 世界坐标的单位是 720p 像素，甲板正中是 0，脚下是 0，往上为正；每米 177 像素。
#pragma once
#include <array>
#include <functional>
#include <map>
#include <memory>
#include <string>
#include <vector>
namespace bout{
constexpr double SCALE=1.13,FOOT=469,STAND=379,PX=177;       // 素材放多大；素材里脚底那一行、锚点那一列
struct Man;
struct Foot{double x,low;};
struct Key{                                                  // 一段动作
 std::string name,base;const Man*man;bool clip,walks;double r0,r1;      // clip：位移画在素材里，起止锚点；walks：身子跟着重心脚走
 int step,reel,cross;std::vector<int> air,plant;double pace=0;             // pace：跑起来每格走多远； 换脚那格，-1 不是冲步；踉跄到哪格；两腿交错那格；腾空的格；踩地的格
 std::vector<int> id;                                        // 每格在代价表里排第几，-1 不在
 std::vector<std::array<double,3>> swing;                   // 把刀抡回来的那几格：第几格、刀尖在素材的哪里。没有的人是空的
 std::vector<double> body,sole,gait;std::vector<std::vector<Foot>> feet;};
struct Cell{const Key*k=nullptr;int n=0;bool operator==(const Cell&o)const{return k==o.k&&n==o.n;}};
typedef std::vector<Cell> Seq;
struct Trace{double alpha,p[6];};
struct Sweep{double alpha=0,x=0,y=0;std::vector<std::array<double,2>> turn;};      // 刀抡过去的一片薄光：绕哪一点，一路转过的角度和半径，刀在最后一个上
struct Leg{double x,push,lift;};
struct Pose:Cell{double x=0,root=0,lean=0,shade=0,alpha=1,up=0,spin=0,foot=FOOT,scale=SCALE;int flip=-1;std::vector<Trace> trace;std::vector<Leg> legs;Sweep sweep;};
struct Exchange{int side;char attack,response;bool blocked()const{return attack==response;}};
struct Event{int n,side,hold;const char*what;char attack;bool lock;Cell hit;double x,y;};      // what：recoil 命中，clash、bind 交刃，slip 闪开
struct Frame{Pose actor[2];double deck=0;const char*event=nullptr;char attack=0;int attacker=0,at=0,fell=-1;double x=0,y=0,cam[4]={0,1,0,0};std::vector<double> dust;double hush=0;bool spark=false;double sx=0,sy=0;};
// 奥义插在排好的过招中间：放招的人照编排走，挨招的人戒备、举刀来挡却落空、僵住、跪倒
struct Act{std::string key;int n=0;double x=0,alpha=1,up=0,lean=0,spin=0,foot=FOOT,scale=SCALE;int flip=-1;bool away=false;};      // 某一格的姿势。x 从放招的人站的地方量起；key 对手的不带后缀，hurt 是他挨打后仰的那一格
struct Scene{
 int before,side,total;bool last;                            // 在第几招之前放，等于招数就是收尾；谁放；几格；last 放完就收场，不归位
 double land,room,reach;int cut,calm,kneel;std::vector<int> meet;      // 落点：离敌人多远，0 是原地不动但至少隔 room；落点离船舷至少 reach；出手、倒下、跪定；对手哪几格举刀来挡
 std::function<double(int k,double gap,Act&self,Act&foe)> pose;
 std::shared_ptr<const Man> guest;};                         // 这身衣服没画奥义的，幻境里借这一位的动作，在甲板上还是他自己      // 第 k 格：填好 self，对手有改动就改 foe；返回对手晃多少
struct Played{int start,total,side;bool last;double home,foe,land,deck,deck2;int cut,calm;};      // 演在哪：两人站的地方、落点；甲板从哪挪到哪
std::shared_ptr<const Man> load(const std::string&path,std::string*why);      // 读一个人的表：melee/moves/名.pack
struct Fight;                                                // 打到分出胜负、还没收尾的一局
struct Stage{double rail=715,view=872;};                     // 脚底、镜头离甲板正中的极限
std::shared_ptr<Fight> fight(const Man&a,const Man&b,const Stage&s,const std::vector<Exchange>&chain,bool fall,int late=0,const std::vector<Scene>&scenes={},int twin=0);      // fall：最后一下把人打倒；late：晚几格动手
// 一招一段现接：每一步复制一份往下排，原来那份不动，几条岔路可以同时留着
std::shared_ptr<Fight> face(const Man&a,const Man&b,const Stage&s,const Exchange&first);      // 站好，隔多远照这一招
std::shared_ptr<Fight> strike(const Fight&f,const Exchange&e,bool open=false);      // 接着打一招，到碰上、定格完。open：还可能用 parry 改
std::shared_ptr<Fight> parry(const Fight&f,int from);        // 刚排的这一招，从第 from 格起改成被架住
std::shared_ptr<Fight> perform(const Fight&f,const Scene&s); // 接着放一次奥义
std::shared_ptr<Fight> kneel(const Fight&f);                 // 挨最后一下的人先跪住，下一招来了再站起来
std::shared_ptr<Fight> linger(const Fight&f,int n);          // 都不动手，再等 n 格
bool runs(const Man&m);                                      // 有没有跑步的素材
std::shared_ptr<Fight> enter(const Fight&f,int side,double far);      // 从自己背后至少 far 像素远的地方跑到眼下站的位置，停住戒备
std::shared_ptr<Fight> leave(const Fight&f,int side,double far);      // 转身往背后跑出去；跪着的先站起来。对手停在原样
std::shared_ptr<Fight> topple(const Fight&f);                // 挨最后一下的人倒下，赢的接获胜动作
std::shared_ptr<Fight> divert(const Fight&f,int from,const Exchange&e,int least,bool open=false,double*rough=nullptr);      // 假动作：刚排的这一招，举到第 from 格半路转成另一招。rough：接得多不顺，越大越跳
int cue(const Fight&f);                                      // 最后一招在第几格碰上
struct Build{double x,top,bladeX,bladeY;};                   // 某一格的身形：两脚正中，头顶多高，刀的正中
Build build(const Fight&f,int side,int n);
int now(const Fight&f);                                      // 排到了第几格
double opening(const Man&a,const Man&b,const Stage&s,const Exchange&e);      // 拿这一招开场，两人隔多远
int last(const Fight&f);                                     // 最后一次碰上在第几格
const std::vector<Played>&played(const Fight&f);
int length(const Fight&f);                                   // 自然收尾到第几格
std::vector<Frame> settle(const Fight&f,int total,std::vector<Event>*events=nullptr);      // 收尾到第 total 格：站着的收势，倒下的不起来
const std::string&tag(const Man&m);                          // 他的动作名都带着的后缀
std::array<int,2> marks(const Man&m);                         // 跪倒那段里，膝盖着地、刀尖拄地各是第几格
int missing();                                               // 表里没有、只好当成接不上的，正常是 0
}
