// 舰队怎么打（作者 2026-12-23 定）。开战双方各是一条长蛇阵：旗舰在队头，僚舰踩着它走过的航迹跟在后面，
// 第几条船就站第几格，沉了的位置空着——原版 95aa0 每拍把旗舰的位置压进队列，960c0 让第 i 条僚舰取第 8i 格。
// 玩家只掌舵旗舰；僚舰开战时各定一次战术，战中暂停可以下令，命令办完就回到开战定的战术。
// 起了逃意的船谁的话也不听，背着我方旗舰走（原版 d30b0）。走去哪里和朝谁开炮是两回事：炮照原版打射界里座位最靠前的（d4c70、ddc20），玩家点过名的先打点名的，见 battle50.h 的 aim97。
enum Way111 {Follow111=-1,Broad111=0,Close111=1,Dart111=3,Go111=4,Flee111=5};  // 0、1、3 同 Captain102::way
struct Plan111 {int way=Follow111,prey=2;};
Plan111 plan111[Ships];
int order111b[Ships]{};bool signed111=false;       // 各船上一仗定的打法（app/rules.h 的 order_pack，0 没定过）；这一仗布过阵没有
enum Call111 {None111,Move111,Fire111,Board111};
struct Order111 {int what=None111,foe=-1;V to{};float since=0,near=1e6f,nearAt=0;bool met=false;};
Order111 order111[Ships];
int line111[Ships]{0,1},head111[Ships]{0,1};      // 哪一队（0 归玩家指挥，1 敌方，2 来帮忙的友军，自己打自己的），这一队现在谁领头
int mark111[Ships]{1,0};                          // 朝谁走，没有是 -1
int prey129=-1;                                   // 玩家点了哪条敌船，旗舰自己追着打；-1 没点，玩家掌舵。见 chase129.inc
bool close130=false;                               // 点的那条：贴上去接舷，还是绕着她开炮。只管这一条，换了目标、撒了手就回到开炮
bool slack129=false;
int told129=0;float idle129=0,laid129=-99,seen129=0;              // 教怎么挑敌船：这一仗教过几回；自己掌着舵、没打响一轮，攒了几秒；上一张看到的那一轮、那时的钟
int aim129()const{return prey129>=0&&prey129<n&&!lost[prey129]?prey129:foe[0];}      // 画面上盯着谁：玩家点了谁就是谁，没点是炮口对着的那条
bool drawn111[Ships]{};                           // 打了就退：正在退
int beat111=0;
// 领头船走过的路，每两格一点
struct Trail111 {
 static constexpr int Size=512;static constexpr float step=2;
 V at[Size]{};int top=-1;
 void lay(V a){top=(top+1)%Size;at[top]=a;}
 void run(V now){for(float d=len(now-at[top]);d>=step;d-=step)lay(at[top]+(now-at[top])*(step/d));}
 V back(V now,V f,float lag)const{                // 从船头往回量 lag 的那一点；负数是它前头
   if(lag<=0||top<0)return now-f*lag;            // 开战第一拍编队先问、航迹后铺：还空着就照船头直着往后量
   const float rest=len(now-at[top]);if(lag<rest)return now+(at[top]-now)*(lag/rest);
   const float i=min((lag-rest)/step,float(Size-2));const int n=int(i);const V a=at[(top-n+Size)%Size],b=at[(top-n-1+Size)%Size];return a+(b-a)*(i-n);
 }
} trail111[Ships];
bool mine111(int k)const{return k>1&&!line111[k];}                              // 归玩家指挥的僚舰
bool heeds111(int k)const{return mine111(k)&&!lost[k]&&!shaken102[k]&&!result;}
// 前后两条船心离多远。原版顺风侧风时 21–43 格、合我们 31–65；这个数两条同大的船是 48，正在当中。
static float room111(float a,float b){return 18.f*(a+b)+12.f;}
float lag111(int k)const{
 float d=0;int last=head111[k];
 for(int j=last+1;j<=k;j++)if(line111[j]==line111[k]){d+=room111(b[last].scale,b[j].scale);last=j;}
 return d;
}
void seed111(int h){                               // 开战、换领头时：照各船现在的位置铺出一条航迹
 auto &t=trail111[h];V way[Ships];int m=0;way[m++]=b[h].at;for(int j=h+1;j<n;j++)if(line111[j]==line111[h])way[m++]=b[j].at;
 V tail=-b[h].f();if(m>1&&len(way[m-1]-way[m-2])>1)tail=simd_normalize(way[m-1]-way[m-2]);
 t.top=-1;t.lay(way[m-1]+tail*800.f);t.run(way[m-1]);for(int i=m-2;i>=0;i--)t.run(way[i]);
}
void column111(){
 if(n==2)return;
 if(!beat111)for(int k=0;k<n;k++)if(k==head111[k])seed111(k);
 for(int k=0;k<n;k++){
   const int h=head111[k];
   if(h==k){trail111[k].run(b[k].at);continue;}
   if(!walled(h)&&(!lost[h]||h<2))continue;       // 两位主将一沉就分出胜负，不用换人；炮台领不了队
   int next=-1;for(int j=0;j<n&&next<0;j++)if(line111[j]==line111[k]&&!lost[j]&&!shipless(j))next=j;
   if(next<0)continue;for(int j=0;j<n;j++)if(line111[j]==line111[next])head111[j]=next;seed111(next);
 }
}
int way111(int k)const{
 if(!k)return Broad111;
 if(fate102[k]==6||shaken102[k])return Flee111;
 if(k==head111[k])return captain[k].way;
 const auto &o=order111[k];
 if(o.what)return o.what==Move111?Go111:o.what==Board111&&!shipless(o.foe)?Close111:Broad111;
 return plan111[k].way;
}
int nearest111(int k)const{                       // 最近的敌船；原来找的那条让一点，免得来回换
 int best=-1;float least=1e6f;
 for(int j=0;j<n;j++){
   if(side[j]==side[k]||lost[j])continue;
   float d=len(b[j].at-b[k].at);if(j==(k?mark111[k]:foe[k]))d*=.72f;
   if(d<least){least=d;best=j;}
 }
 return best;
}
int choose111(int k)const{
 const int way=way111(k);if(way==Follow111||way==Go111||way==Flee111)return -1;
 if(k!=head111[k]&&order111[k].what)return order111[k].foe;
 const int prey=k==head111[k]?captain[k].prey:plan111[k].prey,flag=side[k]?0:1;
 if(!prey&&!lost[flag])return flag;
 if(prey!=1)return nearest111(k);
 int best=-1;for(int j=0;j<n;j++)if(side[j]!=side[k]&&!lost[j]&&(best<0||points102(j)<points102(best)))best=j;
 return best;
}
// 玩家点名要这条僚舰打谁：战中下过令的听令，开战时定过打法的照“先打谁”；只管跟着旗舰走的、去别处的，没点名，-1
int called111(int k)const{return !k&&prey129>=0&&!lost[prey129]?prey129:mine111(k)&&(order111[k].what||plan111[k].way!=Follow111)?choose111(k):-1;}
void done111(int k,const char *why){
 auto &o=order111[k];
 if(log)fprintf(stderr,"BACK111 %.3f %d %s 历时%.1f 回到战术%d/%d\n",clock,k,why,float(war)-o.since,plan111[k].way,plan111[k].prey);
 o={};enemySide[k]=0;
}
bool command111(int k,int what,int foe,V to){
 if(what==Board111&&foe>=0&&foe<n&&shipless(foe))what=Fire111;
 if(!heeds111(k)||((what==Fire111||what==Board111)&&(foe<0||foe>=n||side[foe]==side[k]||lost[foe])))return false;
 auto &o=order111[k];o={what,what==Move111?-1:foe,to,float(war),1e6f,float(war),false};enemySide[k]=0;
 if(log){const V at=what==Move111?to:b[foe].at;fprintf(stderr,"ORDER111 %.3f %d %s foe=%d to=%.1f,%.1f 距%.1f\n",clock,k,(const char*[]){"","去那里","炮击","接舷"}[what],o.foe,at.x-b[0].at.x,at.y-b[0].at.y,len(at-b[k].at));}
 return true;
}
// 玩家日志里记一行：开打时每条僚舰照什么打，往后变了再记一行。布阵签的、战中下的令、令办完、起了逃意，都从这里看得出（内测 某位玩家）
int told111[Ships]{};
void telling111(){
 static const char *const Way[]={"跟着旗舰","侧舷对射","直冲接舷","","打了就退"},*const Prey[]={"旗舰","最弱的","最近的"},*const What[]={"","去点的那里","炮击","接舷"};
 for(int k=2;k<n;k++){
   if(!mine111(k)||lost[k])continue;const auto &o=order111[k];const auto &l=plan111[k];
   const int now=shaken102[k]?1:o.what?2+o.what+8*(o.foe+1):128+(l.way+1)+8*l.prey;if(now==told111[k])continue;told111[k]=now;
   char s[96];if(shaken102[k])snprintf(s,sizeof s,"起了逃意，不听令");else if(o.what)snprintf(s,sizeof s,"听令：%s%s",What[o.what],o.foe<0?"":o.foe==1?"敌旗舰":" 别的敌船");
   else snprintf(s,sizeof s,l.way==Follow111?"%s":"%s，先打%s",Way[l.way+1],Prey[l.prey]);
   fprintf(stderr,"[海战] %.0f 秒 第 %d 条 %s（耐久 %d 水手 %d，离旗舰 %.0f）\n",clock,k-1,s,points102(k),men[k],len(b[k].at-b[0].at));
 }
}
void parting111(){                                 // 打完那一刻各船在哪、怎么样
 for(int k=0;k<n;k++)if(mine111(k)||!k){
   char who[24]="旗舰";if(k)snprintf(who,sizeof who,"第 %d 条",k-1);
   fprintf(stderr,"[海战] %.0f 秒 收场 %d %s 耐久 %d 水手 %d，打了 %d 炮中 %d 炮%s，离旗舰 %.0f\n",clock,result,who,points102(k),men[k],hp[k].fired,hp[k].hits,!lost[k]?"":fate102[k]==6?" 逃走了":fate102[k]==4?" 被俘":" 沉了",len(b[k].at-b[0].at));
 }
 fprintf(stderr,"[炮] 收场：显卡算错、用自己算的炮口打了 %d 炮，炮管打歪照打 %d 炮，船姿当平浮 %d 回，作废一共 %d 回\n",own120,bent120,flat120,blocked);
}
void minding111(){                                 // 命令办到哪一步了
 if(result)return;telling111();
 for(int k=2;k<n;k++){
   auto &o=order111[k];if(!o.what)continue;
   if(lost[k]){o={};continue;}
   if(shaken102[k]){done111(k,"起了逃意");continue;}
   if(o.what==Move111){
     const float d=len(o.to-b[k].at);if(d<o.near-4){o.near=d;o.nearAt=float(war);}
     if(d<16)done111(k,"到了");else if(float(war)-o.nearAt>20)done111(k,"过不去");
     continue;
   }
   if(lost[o.foe]){done111(k,fate102[o.foe]==6?"目标逃走":fate102[o.foe]?"目标被俘":"目标沉没");continue;}
   if(!o.met&&(o.what==Fire111?bears97(k,o.foe):alongside102(k,o.foe))){o.met=true;if(log)fprintf(stderr,"MEET111 %.3f %d %s %d 历时%.1f\n",clock,k,o.what==Fire111?"炮口对上":"贴上",o.foe,float(war)-o.since);}
 }
}
// 踩着航迹走：量出自己在航迹上走到哪里，朝前头一点的那一格开；落后就快些，靠前就慢些。
V follow111(int k,V self)const{
 const int h=head111[k];const auto &t=trail111[h];const V now=b[h].at,f=b[h].f();const float want=lag111(k),lead=len(b[h].vel);
 float mine=want,off=1e6f;for(float s=max(-40.f,want-70);s<want+150;s+=3){const float d=len(t.back(now,f,s)-self);if(d<off){off=d;mine=s;}}
 if(off>45){                                       // 离队远了，先抄近路回自己那一格
   V to=t.back(now,f,want)-self;const float d=len(to);to+=b[h].vel*min(6.f,d/12.f);return simd_normalize(to)*(1.25f*lead+1.f);
 }
 const V to=t.back(now,f,mine-(18.f+.5f*off))-self;
 return to*(clamp(lead+.2f*(mine-want),.8f,1.25f*lead+1.f)/max(.1f,len(to)));
}
// 打了就退：一轮刚打出去、还得装上好一会儿，又没退够远，就接着退
bool spent111(int k,float d)const{
 float left=1e6f;for(int i=0;i<ship(k).count;i++)if(mountedG(k,i))left=min(left,portG[k][i].ready-float(war));
 return left<1e6f&&left>.4f*reload(k)&&d<near102(k)*1.875f;
}
float canvas111[Ships]{1,1,1,1,1,1,1,1,1,1};      // 自己照打法走的僚舰张几成帆：全帆、半帆，和旗舰一样两令
// 自己照打法走的僚舰往 desired 那边去：离得远，挑一个照眼下的风走过去最快的航向；近了就直着去，斜着绕一趟反而越走越远。
// 要掉大半个头，先收半帆，不然满帆冲出去再回来，就是三四百格（内测 某位玩家）
V seek111(int k,float yaw,V desired,float d){
 const float to=atan2f(desired.y,desired.x);float go=to;
 if(d>150*lens102()){float best=way112(k,to)*1.08f;for(int i=-8;i<=8;i++){const float h=to+i*pi/18,s=way112(k,h)*cosf(h-to)*(1+.12f*cosf(h-yaw));if(i&&s>best)best=s,go=h;}}
 if(cosf(yaw-go)<.2f)canvas111[k]=.5f;
 return nose(go);
}
// 逆风顶不上去，转成斜着走。只剩敌船和友军在用
static V tack111(V desired,V wind){
 const float speed=len(wind);if(speed<=.1f)return desired;
 const V w=wind/speed;if(dot(simd_normalize(desired),w)>=-.43f)return desired;
 const V beam=across(w);return beam*(dot(beam,desired)>0?1.f:-1.f)-.34f*w;
}
