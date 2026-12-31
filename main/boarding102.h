// The rest of the original's rules of battle: who commands, ships that touch,
// rams, hands who strike their colours, and flagships that run. One of the
// original's units of length is 2.325 metres, one of its ticks .11 s of the battle's own clock, `war`.
struct Captain102 {int gunnery=0,fight=0,luck=0,way=0,prey=0,steer=0,lead=0,who=-1;}; // way: 0 broadside, 1 close and board, 3 dart in and away; prey: 0 flagship, 1 weakest, 2 nearest
Captain102 captain[Ships];
int need102[Ships]{};bool beak102[Ships]{};
int fate102[Ships]{};                 // of a ship out of it: 0 sunk, 4 in the other side's hands, 6 got away
bool aided102[Ships]{};              // 友军接舷打光水手俘下的，不是我们自己俘的（原版 d39b0 打的记号）。自己投降的不分，都归玩家
bool shaken102[Ships]{},rammed102[Ships]{};
float grip102[Ships]={-9,-9,-9,-9,-9,-9,-9,-9,-9,-9};int held102[Ships]{};
enum Word102 {Struck102=1,Away102,Brawl102,Rammed102,Slid102,Stems102};           // 没有人说的那几件：炮台降旗、敌船逃走、全员对决的胜负，撞角撞实、滑开、迎头顶上使不上劲。别的都有人说，见 talk119.h
int word102=0,wordShip102=0,ramBite102=0;float wordAt102=-99;
int tick102=0;unsigned die102=0x2f6e2b1u;
int cast102(int n){die102=die102*1664525u+1013904223u;return int((die102>>16)%unsigned(n));}
bool sinking(int k)const{return lost[k]&&!fate102[k]&&!shipless(k);}
int points102(int k)const{return hp[k].hull<=0?0:max(1,int(ceilf(stout101(k)*hp[k].hull*.01f-.01f)));}
// Guns bear from 30 units out to the reach of the piece and what the gunner adds.
float closest102()const{return 30*span102;}
float reach102(int k)const{return span102*(shore102[clamp(gun57[k],0,5)]+laying102(captain[k].gunnery));}
float near102(int k)const{return span102*.8f*shore102[clamp(gun57[k],0,5)];}
bool ranged102(int k,float range,float slack=0)const{return range>=closest102()-slack&&range<=reach102(k)+slack;}
// Settled with the beaten flagship still on the water: there is no sinking to
// watch before the result is given.
bool afloat102()const{return !beast&&(result==1||result==2)&&!sinking(result==1);}
// 打完几秒出那行大字：海怪沉下去要八秒，船沉要十七秒，俘获和逃走不用等
float told120()const{return beast&&result==1?8.f:afloat102()?3.2f:result==3?0.f:17.f;}
// Hove to: beaten, or the fight is done. One who has got away keeps going.
bool idle102(int k)const{return fate102[k]!=6&&(result||lost[k]);}
bool runs102(int k)const{return fate102[k]==6||(k&&shaken102[k]);}
bool charges102(int k)const{return k&&way111(k)==Close111&&mark111[k]>=0&&!shipless(mark111[k])&&!result&&!lost[k];}
void say102(int what,int k){word102=what;wordShip102=k;wordAt102=clock;}
void quit102(int k,int fate){
 lost[k]=true;fate102[k]=fate;for(auto &st:portG[k])st.due=-1;
 if(fate==6&&k!=1)say102(Away102,k);
 if(log)fprintf(stderr,"FATE102 %.4f %d %s hull=%d men=%d\n",clock,k,fate==6?"away":"taken",points102(k),men[k]);
}
// Below a quarter of her timbers, or of the hands she needs, she thinks of running.
void waver102(int k,bool timbers){
 if(shaken102[k]||lost[k]||shipless(k))return;
 if(timbers?stout101(k)*hp[k].hull*.01f>=stout101(k)/4:men[k]>=need102[k]/4)return;
 shaken102[k]=true;if(log)fprintf(stderr,"SHAKEN102 %.4f %d %s\n",clock,k,timbers?"hull":"men");
}
// 魔鬼像不分敌我，耐久归零时留 1；提督像耐久和水手都留 1，但玩家自己那一队不算（935a0、93690）。
bool last103(int k,bool timbers)const{const int f=fit103[k].figure;return (f==Afloat103&&timbers)||(f==Envoy103&&line111[k]);}
// 怪鱼像：我方或友军有一条船装着、敌方没有海怪，开战时敌船各掉一成水手，五分之一机会全都起逃意；剧情引出来的仗不会逃（d8f04）。
bool tale103=false;
void dread103(){
 bool grim=false;for(int k=0;k<n;k++)grim|=!side[k]&&fit103[k].figure==Grim103;
 if(!grim||beast)return;
 const bool flee=!tale103&&!cast102(5);
 for(int k=1;k<n;k++)if(side[k]&&!shipless(k)&&!lost[k]){
   const int gone=men[k]/10;men[k]-=gone;fallen[k]+=gone;toll[k]=gone;mourned[k]=clock;waver102(k,false);if(flee)shaken102[k]=true;
   if(log)fprintf(stderr,"DREAD103 %d -%d = %d%s\n",k,gone,men[k],flee?" flees":"");
 }
}
// How far apart two hulls lie, boxed at the waterline; less than nothing if
// they run into each other.
float flare102[Ships]{};              // 比旧船的半宽 5.1 多出多少，一倍大的船算。玩家捏的照图纸（moored.inc 的 wide112），连边上的窄船和桨，海面每拍写进来；旧船是 0
float gap102(int i,int j,V drift={})const{
 const V gap=b[j].at+drift-b[i].at,f=b[i].f(),g=b[j].f();float most=-1e6f;
 for(V axis:{f,across(f),g,across(g)}){
   auto half=[&](V h,int k){return b[k].scale*(17.8f*fabsf(dot(h,axis))+(5.1f+flare102[k])*fabsf(dot(across(h),axis)));};
   most=max(most,fabsf(dot(gap,axis))-half(f,i)-half(g,j));
 }
 return most;
}
float bearing102(int i,int j)const{const V d=b[j].at-b[i].at;return wrap(atan2f(d.y,d.x)-b[i].yaw);}      // 那条船在我船头哪边，0 是正前方
bool alongside102(int i,int j)const{return gap102(i,j)<=2.6f;}
// 贴过就算。原版的船能叠着，碰上了要好几拍才错开，总轮得到判一回接舷（一圈 60 拍）；我们的船身是实的，斜着一碰一秒多就滑开，
// 有四成还没轮到就分开了，玩家看着是“只会撞开”（内测 某位玩家）。所以碰过的记下是第几拍，一圈以内轮到谁，照样判谁：
// 碰上一瞬间，两条船正好各轮到一回，和原版叠着的一圈一样多。只补到判满一回（连着三拍）：贴久了已经判过的，滑开以后不再送。
// 分开满一秒又撞上，算新的一回。离得超过一条船长（大的那条）就不算了：原版判贴着，两船当中本来就能隔 19 到 35 个单位（12d700）。撞角不等轮次：船头一顶上当场就判，见 ram102。
int seen102[Ships][Ships]{};          // 最近一回碰着是第几拍，加一；0 没碰过
int had102[Ships][Ships]{};           // 这一回相碰，轮到前一条船时已经判了几拍
enum{Round102=60};
float reachover102(int i,int j)const{return 35.6f*max(b[i].scale,b[j].scale);}
bool lately102(int i,int j)const{return seen102[i][j]&&tick102+1-seen102[i][j]<Round102;}
bool beside102(int i,int j)const{return alongside102(i,j)||(lately102(i,j)&&had102[i][j]<3&&gap102(i,j)<=reachover102(i,j));}
void touch102(){
 for(int i=0;i<n;i++)if(!side[i]&&able102(i))for(int j=0;j<n;j++)if(side[j]&&able102(j)&&len(b[j].at-b[i].at)<40*(b[i].scale+b[j].scale)&&alongside102(i,j)){
   if(log&&seen102[i][j]!=tick102+1)fprintf(stderr,"TOUCH102 %.4f %d %d tick=%d bow=%.0f stem=%.0f\n",clock,i,j,tick102,bearing102(i,j)*180/pi,wrap(b[j].yaw-b[i].yaw-pi)*180/pi);
   if(tick102+1-seen102[i][j]>10)had102[i][j]=had102[j][i]=0;
   seen102[i][j]=seen102[j][i]=tick102+1;ram102(i,j);
 }
}
// 只有我方会撞（df4e0、df630）。原版等轮到这条船才判：它的船能叠着，等得起。我们的船身是实的，船头顶上去一秒多就滑成并排，
// 再去看船头朝哪已经晚了：四十局船头顶上的，十八局整场没判过撞角（内测 某位玩家“装了像没效果”）。所以顶上那一刻就判，一场仍只一回
// Once in a fight, bow on to a ship that is not bow on to her: one chance in
// ten. The other loses four fifths of what the rammer has left, she one fifth.
void ram102(int k,int j){
 const V gap=b[j].at-b[k].at;
 if(fabsf(wrap(atan2f(gap.y,gap.x)-b[k].yaw))>pi/4||!beak102[k]||rammed102[k])return;
 rammed102[k]=true;
 const bool stem=fabsf(wrap(b[j].yaw-b[k].yaw-pi))<=.775f,home=!stem&&!cast102(10);
 const int have=points102(k),had=points102(j);
 if(log&&!home)fprintf(stderr,"RAM102 %.4f %d %d %s 我 %d 敌 %d\n",clock,k,j,stem?"head-on":"slides",have,had);
 if(!home){say102(stem?Stems102:Slid102,j);return;}      // 原版没撞实什么也不说，玩家只当撞角没用；说一声
 const P v=lift(b[k].f()*70.f,-3.f);
 const V side=b[j].side(),in=b[k].at+b[k].f()*(17.8f*b[k].scale)-b[j].at;
 const float x=clamp(dot(in,b[j].f())/b[j].scale,-14.f,14.f),hand=dot(in,side)>0?1.f:-1.f;
 for(int i=0;i<5;i++){
   const float at=clamp(x+(i-2)*.9f,-15.f,15.f),y=.35f+.62f*(i%3);
   const P local{at,y,hand*beam54(j,at,y)};
   land(j,Ball{P{},v,k,0,i?0.f:float(have-have/5)},local,place51(j,local),false);
 }
 hp[k].hull=max(0.f,hp[k].hull-100.f*(have/5)/stout101(k));chip115(k,have);hp[k].hit=.52f;waver102(k,true);
 if(log)fprintf(stderr,"RAM102 %.4f %d %d home 我 %d→%d 敌 %d→%d\n",clock,k,j,have,points102(k),had,points102(j));
 say102(Rammed102,j);ramBite102=had-points102(j);if(!k)kick=.42f;speak119(Ram119,voice119(k,6));
}
void fell102(int k,int by,int dead){
 dead=min(dead,men[k]-int(last103(k,false)));if(dead<=0)return;
 men[k]-=dead;fallen[k]+=dead;toll[k]=dead;mourned[k]=clock;waver102(k,false);
 if(log)fprintf(stderr,"BOARD102 %.4f %d<-%d -%d = %d\n",clock,k,by,dead,men[k]);
}
#include "blaze117.h"
bool able102(int k)const{return !shipless(k)&&!lost[k]&&hp[k].hull>0&&men[k]>0;}
#include "solorules105.inc"
#include "talk119.h"
#include "wound118.h"
// 原版的混战（d36c8–d3f34）：疲劳按 200 减着算；我旗舰先看冲锋队长，一个最强的打头，次强的和甲板主管们帮一半，
// 没有就主角自己上；僚舰看船长，敌船都看提督。船首像只算我方的。各人眼下的剑术在 solo105.all，单挑受了伤这里也跟着弱。
float hold114=0;int clash114[Ships]{};float clashAt114[Ships]{};      // 还要停多久；各船判过几次混战，画面照它演
int tired111[3]{},lookout111=0;       // 我方、敌方、友军开战时的疲劳；了望手的命中力，不能上的算 0
bool sniped111=false;
int blows111(int k){
 const int line=line111[k];const auto &all=solo105.all;const int spry=200-clamp(tired111[line]+(line<2?solo105.tired[line]:0),0,200);
 int v=captain[k].fight;if(all.any&&line==1)v=all.lord.blade();if(all.any&&!k)v=all.hands[all.me].blade();
 v=spry*v/2000;
 if(!k&&all.any){
   int best=0,second=0;bool party=false;
   for(auto &d:all.hands)if(d.post==7){party=true;if(d.hp>0){const int s=d.blade();if(s>best)second=best,best=s;else second=max(second,s);}}
   for(auto &d:all.hands)if(d.post==2&&d.hp>0)second+=d.blade();
   if(party)v=spry*best/1200;v+=spry*second/2000;
 }
 v+=cast102(3)+1;if(!side[k]&&fit103[k].figure==King103)v+=v/5;v+=v*good(k,GD_DRUM)/100;return v>>1;
}
void meet102(int k,int j){
 if(side[k])swap(k,j);                 // 不管轮到谁，都从我方这条船算起；撞角也只有我方会撞（df4e0、df630）
 if(log)fprintf(stderr,"MEET102 %.4f %d %d tick=%d since=%d gap=%.2f bow=%.0f stem=%.0f beak=%d hull=%d\n",clock,k,j,tick102,tick102+1-seen102[k][j],gap102(k,j),bearing102(k,j)*180/pi,wrap(b[j].yaw-b[k].yaw-pi)*180/pi,int(beak102[k]),points102(k));
 if(!able102(k)||!able102(j))return;
 // 贴上敌旗舰，先是了望手找他们的提督（d3b10–d3bc0），再是单挑，都没成才混战
 if(!k&&j==1&&lookout111>=151&&cast102(2000)<=lookout111/10){
   sniped111=true;if(log)fprintf(stderr,"SNIPE111 %.4f %d\n",clock,lookout111);
   quit102(1,4);speak119(Shot119,post119(7),1);return;
 }
 if(dare105(k,j))return;
 const int mine=blows111(k),his=blows111(j);
 grip102[k]=grip102[j]=float(war);held102[k]=j;held102[j]=k;
 fell102(j,k,mine);fell102(k,j,his);
 hold114+=.15f;clash114[k]++;clash114[j]++;clashAt114[k]=clashAt114[j]=clock;     // 原版判一次，全场停 0.15 秒放拼刀（d3280）
 for(int s:{j,k})if(!men[s]){quit102(s,4);aided102[s]=s==j&&line111[k]==2;fell119(s,s==j?k:j,false);}
}
// 两轮之间也算还在打：贴着没分开就是
bool grappled102(int k)const{return float(war)-grip102[k]<7&&!lost[k]&&!lost[held102[k]]&&alongside102(k,held102[k]);}
// Muskets along both rails while two crews are at it.
void rails102(int k){
 if(!(grappled102(k)||(float(war)-grip102[k]<1.4f&&!lost[k]&&!lost[held102[k]]&&lately102(k,held102[k])&&gap102(k,held102[k])<=reachover102(k,held102[k])))||cast102(5)<2)return;      // 错开了才轮到判的，隔着水对射
 const int j=held102[k];
 const float x=(draw84()*2-1)*12.f,hand=dot(b[j].at-b[k].at,b[k].side())>0?1.f:-1.f;
 const float y=ship(k).deck+1.15f;
 const P at=place51(k,P{x,y,hand*beam54(k,x,ship(k).deck*.9f)});
 V out=b[j].at+b[j].f()*(x*.6f)-at.xz;out/=max(.1f,len(out));
 const P dir=simd_normalize(lift(out,-.05f+.1f*draw84()));
 for(int i=0;i<2;i++)puff84(Powder84,at+dir*(.3f+.4f*i),lift(b[k].vel*.8f,.4f)+dir*(3.5f+3.f*i),.8f+.6f*draw84(),.10f+.05f*i,.34f+.22f*draw84(),.46f);
 flare84(at+dir*.35f,.34f,24.f);
}
// Any but a flagship: hull below half and too few hands to work her.
void yield102(int k){
 if(!able102(k)||2*points102(k)>=stout101(k)||men[k]>=need102[k])return;
 if((need102[k]-men[k])*50/max(1,need102[k])<cast102(100))return;
 quit102(k,4);fell119(k,-1,true);
}
void rounds102(){
 touch102();
 for(;tick102<int(float(war)/.11f)&&!solo105.called;tick102++){
   if(log)for(int i=0;i<n;i++)for(int j=i+1;j<n;j++)if(!sinking(i)&&!sinking(j)&&!walled(j))
     if(float g=gap102(i,j);g<-.2f)fprintf(stderr,"FOUL102 %.2f %d %d %.2f\n",clock,i,j,-g);
   const int k=tick102/3%20;                     // 轮到一条船就连判三次，二十条轮一圈是 60 拍（cdf1c、df4e0）
   if(log&&k<n&&able102(k))for(int j=0;j<n;j++)if(side[j]!=side[k]&&able102(j)&&lately102(k,j)&&had102[k][j]<3&&!beside102(k,j))fprintf(stderr,"FAR102 %.4f %d %d tick=%d gap=%.1f\n",clock,k,j,tick102,gap102(k,j));
   if(k<n&&able102(k))for(int j=0;j<n;j++)if(side[j]!=side[k]&&able102(j)&&beside102(k,j)){had102[k][j]++;meet102(k,j);break;}
   for(int s=0;s<n;s++)rails102(s);
   for(int s=2;s<n;s++)yield102(s);
   if(tick102%12==11)burn117();
   if(tick102==20)for(int s=1;s<n;s++)if(line111[s]==2){speak119(Aid119,post119(1),s);break;}
 }
 // Out of the original's field, measured from our flagship.
 if(!field111)stake111();
 // 打港口时港口是战场当中，我旗舰、敌旗舰谁出去都算脱离（d5280 那半支看 1cc8）；平常从我旗舰量
 const int hub=hub120();auto out=[&](int k){return wide116(b[k].at-b[hub].at)>=field111;};
 for(int k=1;k<n;k++)if(!lost[k]&&shaken102[k]&&out(k))quit102(k,6);
 if((!lost[1]&&!walled(1)&&out(1))||(hub&&out(0)))adrift102=true;if(adrift102&&beast&&fish.leaving&&!departed){departed=true;if(log)fprintf(stderr,"GONE128 %.2f\n",clock);}      // 白鲸自己要走的，船快，它还没潜下去就拉开了：照样算它走了
}
bool adrift102=false;
float field111=0;               // 战场多大。原版 192 格；开战摆得比它还远时跟着放大，一开场不能就算脱离
void stake111(){keel116=windward112;const int hub=hub120();field111=max((legendOf(fit103[1].flags)==LG_KING?384:192)*span102,1.25f*max(wide116(b[1].at-b[hub].at),wide116(b[0].at-b[hub].at)));}      // 太平洋等着的那一位不会让人稀里糊涂走散：战场大一倍
int hub120()const{return shore104.on?shore104.seat:0;}
// 战场是方的，横竖照开战那一刻的方向量：镜头转了，边不跟着转
float keel116=0;float wide116(V gap)const{const float a=keel116-windward112,c=cosf(a),s=sinf(a);return max(fabsf(c*gap.x-s*gap.y),fabsf(s*gap.x+c*gap.y));}
