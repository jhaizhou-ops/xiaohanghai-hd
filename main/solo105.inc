// 白刃战要海战帮的几样：停住的时间、推近的镜头、谁上场。背景是白刃战自己画的（melee/vista.h）
unsigned drawn116=~0u;                          // 整张画过的是哪一格
unsigned lit116=0;                             // 海战时间停住时：哪几条船的影子图还是好的
float push105=0;                               // 切进白刃战以前，镜头往两船相贴的地方推近几成（0–1），别的时候是 0
void close105(simd_float2 &at,float &eye)const{ // 镜头走过去：两船中间挪到画面正中，离得近一大半，俯角不变
 if(push105<=0)return;const auto mid=at+.5f*(lens111.focus[1]-lens111.focus[0]);const float near=1-.56f*push105;at+=simd_float2{-mid.x*push105,mid.y*(near-1)};eye*=near;}
unsigned frame105=0;float time105=0;          // 眼下画到哪一格，切走再回来接着用
// 造海的时候要看环境变量：哪型船、几点、在哪儿。各设各的，可环境变量全程序只有一份。
// 所以一次只造一片：设、造、还原都在造海那条线程上，拿着这把锁做完。航行那片海照原样的造，也拿着它，不会读到别人设的
using Env105=std::map<std::string,std::optional<std::string>>;            // 没有值的是要去掉的；没列的不动
struct Build105{
 struct Room{std::mutex gate;std::condition_variable news;int in=0;Env105 was;};
 static Room &one(){static Room *r=new Room;return *r;}
 // barge：占着的那条半天没动静，不等它（aboard97.inc 的 mind97）。它也许只是慢，过后还会收工：谁最后走谁还原，免得把后来这片海的环境抽走
 Build105(const Env105 &want={},bool barge=false){
  auto &r=one();std::unique_lock<std::mutex> l(r.gate);if(!barge)r.news.wait(l,[&]{return !r.in;});r.in++;
  for(auto &[k,v]:want){if(!r.was.count(k)){auto old=getenv(k.c_str());r.was[k]=old?std::optional<std::string>(old):std::nullopt;}put(k,v);}}
 ~Build105(){auto &r=one();{std::lock_guard<std::mutex> l(r.gate);if(--r.in)return;for(auto &[k,v]:r.was)put(k,v);r.was.clear();}r.news.notify_all();}
 Build105(const Build105&)=delete;
private:
 static void put(const std::string &k,const std::optional<std::string> &v){if(v)setenv(k.c_str(),v->c_str(),1);else unsetenv(k.c_str());}
};
void shadowRoom(){const int w=old_phone()?512:1024;clothDepth=makeLayer(w,MTLPixelFormatRGBA16Float);solidDepth=makeLayer(w,MTLPixelFormatR16Float);castMap=make(2*w,2*w,MTLPixelFormatDepth16Unorm);}      // 老手机的投影图边长减半
// 谁来单挑。单独开一场海战，没有航程可带：主角拉斐尔出战，对手照编号点名，本钱用开局数据
void alone105(){
 auto &a=fight->solo105.all;auto pick=[](const char *k,int d){auto v=getenv(k);return clamp(v?atoi(v):d,0,People105-1);};
 a={};a.hands={roster105[pick("SOLO_ME",0)]};a.lord=roster105[pick("SOLO_FOE",39)];if(auto v=getenv("SOLO_SEED"))fight->solo105.dice=unsigned(atoi(v));if(getenv("SOLO_STORM")){a.hands.push_back(roster105[pick("SOLO_STORM",0)]);a.hands[1].post=7;}a.any=a.hands[0].hp>0&&a.lord.hp>0;
 if(auto v=getenv("DIE102"))fight->die102=unsigned(atoi(v))*2654435761u;      // 撞角、混战那一串
 if(auto v=getenv("DIE117"))fight->die117=unsigned(atoi(v))*2654435761u;      // 换一串起火、伤人的骰子
 if(getenv("FULL_DECK")){static const int seat[12]={12,14,17,20,5,6,4,3,1,7,8,2};for(int i=0;i<12;i++){auto d=roster105[i+1];d.post=seat[i];d.berth=i;d.nerve=5*i;for(int h=0;h<6;h++)d.mazed[h]=d.sword[h]*39/40;a.hands.push_back(d);}}      // 自检、出片：十二种舱各坐一个人
 for(auto &d:a.hands)a.faces[d.id]={face105[d.id].bust,face105[d.id].name};a.faces[a.lord.id]={face105[a.lord.id].bust,face105[a.lord.id].name};
}
void party105(){
#ifdef VOYAGE97
 if(!met97){alone105();return;}
 // 航程里：城里的原程序说了谁能上、各有多少本事，打完由 parting97 带回去
 auto &a=fight->solo105.all;a={};bool me=false,them=false;
 for(auto &s:met105){a.faces[s.d.id]={s.bust,s.name};if(s.d.post<0){a.lord=s.d;them=true;continue;}if(s.me)a.me=int(a.hands.size()),me=true;a.hands.push_back(s.d);}
 a.any=me&&them;if(static const bool tell=getenv("STREAM_LOG");tell){const int who=fight->post119(1);fprintf(stderr,"SOULS105 船上 %d 人 主角 %d 出面说话的 %d %s 像 %d\n",int(a.hands.size()),a.hands.empty()?-1:a.hands[a.me].id,who,who<0?"-":a.faces[who].name.c_str(),who<0?-1:a.faces[who].bust);}
#else
 alone105();
#endif
}
