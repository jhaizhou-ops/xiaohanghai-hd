// 船的位置先算好存下，几道画都只读它。只给骁龙 8 至尊、8s 四代。
// 这两款显卡画一道要算两遍顶点：头一遍只算位置，定哪些三角归哪一块；第二遍才真画。船的顶点四万条指令，两遍算出来不一样：
// 船在块边上齐齐切断（某位玩家，断口回回落在画面第 576 点），帆缺一行一列。位置改成从同一处读，两遍就不可能两样。
// 多出来的这道计算和算骨架的卡在同一次“先算后画”里（见 drains），不多等一回。要算哪几条船，照上一张画过的来；头一张没有，照旧画法，看不出。
// 只画一张的（船台、画架、船图）没有上一张可照：画到哪条，当场补算哪条，多等一回。
// 走查：SEAT=0 不用；SEAT_BAD=1 装作和处理器对不上；SEAT_DIFF=1 印参数差在第几个数、谁没存下
struct Seat{VFunction *__strong vs;VBuffer *__strong bo[31];uint64_t b[31];uint32_t bn[31];VTexture *__strong tide;vector<char> p,raw;/* 画的时候给的参数；算骨架时给的 */uint32_t n;std::shared_ptr<vector<uint32_t>> firm;int idle=0;/* 几张没画它了 */};
struct SeatBook{bool on=false,done=false;size_t total=0;/* 这一张存了多少 */uint64_t first=0;vector<Seat> seen;std::map<std::array<uint64_t,3>,uint64_t> at;std::map<uint64_t,vector<char>> p;std::map<std::array<uint64_t,3>,vector<char>> used;/* 走查用 */};
static std::mutex seatG;static std::map<uint64_t,vector<Seat>> seatLast;static vector<std::pair<size_t,RawBuf>> seatRooms;
extern "C" __attribute__((weak)) int kit_crack(void){return -1;}      // 船断没断在参数里排第几个数，见 sea_make.mm。断成两截的，木头件跟着断口挪，不拿来和处理器对
enum{SEAT_CAP=120<<20};                                      // 一张最多存这么大，超了这一张照旧画法
static bool seatOn(){static const char *s=getenv("SEAT");return elite&&!seatBad&&!(s&&!atoi(s));}
// 算的那道编好没有：头一回要就在后台编，编好以前照旧画法
static VCompute *seatPipe(VLibrary *lib,VFunction **f){
 struct Made{VCompute *__strong p;VFunction *__strong f;std::atomic<int> st{0};};static auto *all=new std::map<string,std::shared_ptr<Made>>;std::shared_ptr<Made> m;{Hold l(seatG);auto &q=(*all)[lib->dir];if(!q)q=std::make_shared<Made>();m=q;}
 int none=0;if(m->st.compare_exchange_strong(none,1)){VFunction *k=nil;for(const char *n:{"hullSeat","forgeSeat"})if(lib->all.count(n))k=(VFunction*)[lib newFunctionWithName:@(n)];if(!k)m->st=3;else{m->f=k;crew().give([m,k]{@autoreleasepool{m->p=(VCompute*)[(id<MTLDevice>)theDev newComputePipelineStateWithFunction:k error:nil];const uint32_t tg[31]={};const bool ok=m->p&&[m->p for:MTLSizeMake(64,1,1) mem:tg];fprintf(stderr,"[先算位置] %s/%s %s\n",k->lib->dir.substr(k->lib->dir.rfind('/')+1).c_str(),k->n.c_str(),ok?"编好了":"没编成，照旧画法");m->st=ok?2:3;}},k->code.size());}}
 if(m->st!=2)return nil;*f=m->f;return m->p;}
// 处理器自己也算得出的点：钉死在船身上的木头件，位置就是船模上的点乘骨架
static bool seatStiff(const char *v){uint32_t s;float u;memcpy(&s,v+12,4);memcpy(&u,v+20,4);return !(s>>28)&&(s>>24&15)<4&&fabsf(u)<400;}
static std::shared_ptr<vector<uint32_t>> seatFirm(VBuffer *mesh,uint32_t n){static auto *all=new std::map<std::pair<uint64_t,uint32_t>,std::shared_ptr<vector<uint32_t>>>;Hold l(seatG);auto &v=(*all)[{mesh->r.at,n}];if(v)return v;if(all->size()>64)all->clear();auto o=std::make_shared<vector<uint32_t>>();const char *q=(const char*)mesh.contents;
 if(q){vector<uint32_t> a;for(uint32_t i=0;i<n;i++)if(seatStiff(q+i*24))a.push_back(i);for(int k=0;k<32&&a.size()>=32;k++)o->push_back(a[a.size()*k/32]);}
 return (*all)[{mesh->r.at,n}]=o;}
static std::atomic<int> seatHit{0},seatMiss{0},seatLate{0};static struct{std::mutex g;int n=0,ships=0,same=0,off=0,row=0,timed=0;double pts=0,ms=0,most=0;}seatTold;
// SEAT_DIFF=1 走查：算位置时用的参数，和真画那会儿的差在第几个数；算完以后又有谁写了它读过的东西
static bool seatDiff(){static const bool y=getenv("SEAT_DIFF");return y;}
static void seatGap(const vector<char> &a,const char *b,uint32_t n){static std::map<int,int> *at=new std::map<int,int>;static int k=0;Hold l(seatG);for(uint32_t i=0;i+4<=MIN(n,uint32_t(a.size()));i+=4)if(memcmp(a.data()+i,b+i,4))(*at)[i/4]++;if(++k%20000==0){string o;char q[60];for(auto &e:*at)if(o.size()<900)snprintf(q,60," %d×%d",e.first,e.second),o+=q;fprintf(stderr,"[先算位置] 两万笔里参数差的：%s\n",o.empty()?"没有":o.c_str());at->clear();}}
struct SeatJob{RawBuf room;size_t cap=0;RawBuf peek;std::shared_ptr<vector<uint32_t>> firm;vector<float> want;int slot=-1,ships=0;double pts=0;};
static VkQueryPool seatQ=0;static std::atomic<uint32_t> seatSlot{0};
static void seatDone(SeatJob &j){
 double ms=-1;if(j.slot>=0){uint64_t t[2]={};if(GetQueryPoolResults_(dev,seatQ,j.slot*2,2,16,t,8,VK_QUERY_RESULT_64_BIT)==VK_SUCCESS){static int told=0;if(seatDiff()&&told++<4)fprintf(stderr,"[先算位置] 计时原数 %llu %llu，一格 %.3f 纳秒\n",(unsigned long long)t[0],(unsigned long long)t[1],props.properties.limits.timestampPeriod);ms=(t[1]-t[0])*props.properties.limits.timestampPeriod*1e-6;}}
 int bad=0,all=0;char why[160]="";if(j.peek.b&&j.firm&&!gone/* 掉了线读回来的是垃圾 */){const float *q=(const float*)j.peek.m.p;all=int(j.firm->size());static const bool lie=getenv("SEAT_BAD");       // 骨架在前：a、b、c 各占四个数
  for(int i=0;i<all;i++){const float *P=&j.want[i*3],*R=q+16+i*3;float e=0,w[3];for(int k=0;k<3;k++)w[k]=P[0]*q[k]+P[1]*q[4+k]+P[2]*q[8+k],e+=fabsf(w[k]-R[k]);if(!(e<.05f)||lie){if(!bad++)snprintf(why,sizeof why,"第 %u 点该在 %.2f %.2f %.2f，存的是 %.2f %.2f %.2f",(*j.firm)[i],w[0],w[1],w[2],R[0],R[1],R[2]);}}}
 {Hold l(seatG);seatRooms.push_back({j.cap,j.room});}if(j.peek.b)drop(j.peek);
 Hold l(seatTold.g);auto &t=seatTold;t.n++;t.ships+=j.ships;t.pts+=j.pts;if(ms>0)t.timed++,t.ms+=ms,t.most=MAX(t.most,ms);
 if(all){if(bad*2>all){t.off++;if(t.row++<3)fprintf(stderr,"[先算位置] 和处理器对不上：%d 个点里 %d 个不对，%s\n",all,bad,why);if(t.row==3&&!seatBad.exchange(true))fprintf(stderr,"[先算位置] 连着三回对不上，退回旧画法\n");}else t.same++,t.row=0;}
 static int laps=0;if(t.n>=(seatDiff()?10:laps<3?300:6000)){laps++;fprintf(stderr,"[先算位置] 近 %d 张：每张 %.1f 份船网、%.1f 万点、%.1f MB，这道计算 %.2f 毫秒，最慢 %.2f（计上时的 %d 张）；%d 笔读了存下的，%d 笔照旧，当场补算 %d 回；和处理器对了 %d 回，不合 %d 回\n",t.n,double(t.ships)/t.n,t.pts/t.n/1e4,t.pts/t.n*12/1e6,t.timed?t.ms/t.timed:0,t.most,t.timed,seatHit.exchange(0),seatMiss.exchange(0),seatLate.exchange(0),t.same+t.off,t.off);t.n=t.ships=t.same=t.off=t.timed=0;t.pts=t.ms=t.most=0;}
}
static void seatAll(VCmd *cb,SeatBook &k,const vector<Seat> &L){
 struct Go{const Seat *s;VCompute *p;VFunction *f;size_t at;bool whole=true;};vector<Go> go;size_t total=0;for(auto &s:L){VFunction *f=nil;VCompute *p=seatPipe(s.vs->lib,&f);if(!p)continue;go.push_back({&s,p,f,total});total+=(size_t(s.n)*12+255)&~size_t(255);}if(go.empty())return;
 if(total+k.total>SEAT_CAP){static std::atomic<int> said;if(said++<3)fprintf(stderr,"[先算位置] 这一张要存 %.0f MB，过了 %d MB 的线，照旧画法\n",(total+k.total)/1e6,int(SEAT_CAP>>20));return;}k.total+=total;
 auto j=std::make_shared<SeatJob>();{Hold l(seatG);for(size_t i=0;i<seatRooms.size();i++)if(seatRooms[i].first>=total){j->cap=seatRooms[i].first;j->room=seatRooms[i].second;seatRooms.erase(seatRooms.begin()+i);break;}if(!j->cap)while(seatRooms.size()>2)drop(seatRooms.back().second),seatRooms.pop_back();
  if(!seatQ&&clocked){VkQueryPoolCreateInfo q{VK_STRUCTURE_TYPE_QUERY_POOL_CREATE_INFO,0,0,VK_QUERY_TYPE_TIMESTAMP,64};if(CreateQueryPool_(dev,&q,0,&seatQ)!=VK_SUCCESS)seatQ=0;}}
 if(!j->cap)j->cap=total*5/4,j->room=rawBuf(j->cap,DL,0,HC);
 if(seatQ){j->slot=seatSlot++%32;ResetQueryPool_(dev,seatQ,j->slot*2,2);}
 full(cb);if(j->slot>=0)CmdWriteTimestamp2_(cb->c,VK_PIPELINE_STAGE_2_ALL_COMMANDS_BIT,seatQ,j->slot*2);const uint32_t none[31]={};
 for(auto &g:go){const Seat &s=*g.s;Side z;for(int i:{1,2,4,7,8})z.b[i]=s.b[i],z.bn[i]=s.bn[i],z.bo[i]=s.bo[i];z.t[9]=s.tide;z.b[13]=j->room.at+g.at;z.bn[13]=s.n*12;vector<char> P=s.p;
  // 这一张的参数从算骨架那几道抄来。画的时候另改过的数（捏的船收帆、风压），上一张两头不一样，就照画的那份，不然帆收成一根棍
  if(auto now=k.p.find(s.b[2]);now!=k.p.end()&&now->second.size()==P.size()&&s.raw.size()==P.size())for(size_t i=0;i+4<=P.size();i+=4)if(!memcmp(&s.raw[i],&s.p[i],4))memcpy(&P[i],&now->second[i],4);
 
  if(const int c=kit_crack();c>=0&&size_t(c)*4+4<=P.size()){float v;memcpy(&v,&P[size_t(c)*4],4);g.whole=!(v>0);}
  z.b[0]=small(cb,P.data(),P.size(),&z);z.bn[0]=uint32_t(P.size());const uint32_t grid[3]={s.n,1,1};while(!fill(cb,z,g.f,grid));CmdBindPipeline_(cb->c,VK_PIPELINE_BIND_POINT_COMPUTE,[g.p for:MTLSizeMake(64,1,1) mem:none]);grip(cb,g.p);
  const VkDescriptorSet ds[2]={bigset,z.in->s};const uint32_t p0=g.f->i->p0?z.at0:0,off[4]={z.at,z.at,p0,p0};CmdBindDescriptorSets_(cb->c,VK_PIPELINE_BIND_POINT_COMPUTE,layout,0,2,ds,4,off);CmdDispatch_(cb->c,(s.n+63)/64,1,1);
  if(seatDiff())k.used[{s.b[1],s.b[2],uint64_t((__bridge void*)s.vs->lib)}]=P;k.at[{s.b[1],s.b[2],uint64_t((__bridge void*)s.vs->lib)}]=z.b[13];j->ships++;j->pts+=s.n;}
 if(j->slot>=0)CmdWriteTimestamp2_(cb->c,VK_PIPELINE_STAGE_2_ALL_COMMANDS_BIT,seatQ,j->slot*2+1);full(cb);
 // 八张挑一条船，抄三十二个点和它这会儿的骨架回来，做完了跟处理器算的对
 static std::atomic<unsigned> turn;const unsigned lap=turn++;const Go &g=go[lap/8%go.size()];if(lap%8==0&&g.whole&&g.s->firm&&g.s->firm->size()){const char *q=(const char*)g.s->bo[1].contents+(g.s->b[1]-g.s->bo[1]->r.at);
  // 点号是按船模的地址记的。捏船台上一拖，新船模常落在同一处、点数也一样，旧点号就指到会动的零件上去了：照眼前的船模再认一遍，剩不到一半这回不对
  j->firm=std::make_shared<vector<uint32_t>>();for(uint32_t i:*g.s->firm)if(i<g.s->n&&seatStiff(q+size_t(i)*24))j->firm->push_back(i);if(j->firm->size()<16)j->firm=nullptr;else{j->peek=rawBuf(64+12*j->firm->size(),HV,HC);for(uint32_t i:*j->firm){float v[3];memcpy(v,q+size_t(i)*24,12);j->want.insert(j->want.end(),v,v+3);}
  VkBufferCopy a{g.s->b[2]-g.s->bo[2]->r.at,0,64};CmdCopyBuffer_(cb->c,g.s->bo[2]->r.b,j->peek.b,1,&a);vector<VkBufferCopy> c;for(size_t i=0;i<j->firm->size();i++)c.push_back({g.at+size_t((*j->firm)[i])*12,64+i*12,12});CmdCopyBuffer_(cb->c,j->room.b,j->peek.b,uint32_t(c.size()),c.data());full(cb);}}
 mark(cb,"hullSeat");cb->done.push_back([^(id<MTLCommandBuffer>){seatDone(*j);} copy]);
}
// 这一笔画的是哪条船：找它存下的位置，没有就回 0，照旧画法
static uint64_t seatFor(VCmd *cb,Side &s,VRender *p,std::set<uint64_t> &hots){
 if(!s.bo[1]||!s.bo[2]||!s.p0||s.b[1]<s.bo[1]->r.at)return 0;const uint32_t n=s.bn[1]/24;if(!n)return 0;auto &k=cb->seats;if(!k){k=std::make_shared<SeatBook>();k->on=seatOn();}if(!k->first)k->first=s.b[2]^std::hash<string>()(p->name);
 const std::array<uint64_t,3> key{s.b[1],s.b[2],uint64_t((__bridge void*)p->vs->lib)};bool known=false;for(auto &e:k->seen)known|=e.b[1]==key[0]&&e.b[2]==key[1]&&e.vs->lib==p->vs->lib;
 if(!known&&k->seen.size()<48){Seat e;e.vs=p->vs;for(int i=0;i<31;i++)e.bo[i]=nil,e.b[i]=0,e.bn[i]=0;for(int i:{1,2,4,7,8})e.bo[i]=s.bo[i],e.b[i]=s.b[i],e.bn[i]=s.bn[i];e.tide=s.t[9];e.p.assign((const char*)s.p0,(const char*)s.p0+s.n0);if(auto q=k->p.find(s.b[2]);q!=k->p.end())e.raw=q->second;e.n=n;if(k->on)e.firm=seatFirm(s.bo[1],n);k->seen.push_back(std::move(e));}
 if(!k->on)return 0;if(!k->done){k->done=true;vector<Seat> L;{Hold l(seatG);if(auto i=seatLast.find(k->first);i!=seatLast.end())L=i->second;}if(L.size()){for(auto &e:L)if(!e.firm)e.firm=seatFirm(e.bo[1],e.n);seatAll(cb,*k,L);if(k->at.size())hots.insert(cb->seg);}}
 auto i=k->at.find(key);if(i==k->at.end()){Seat e;e.vs=p->vs;for(int j=0;j<31;j++)e.bo[j]=nil,e.b[j]=0,e.bn[j]=0;for(int j:{1,2,4,7,8})e.bo[j]=s.bo[j],e.b[j]=s.b[j],e.bn[j]=s.bn[j];e.tide=s.t[9];e.p.assign((const char*)s.p0,(const char*)s.p0+s.n0);e.n=n;e.firm=seatFirm(s.bo[1],n);seatAll(cb,*k,{e});i=k->at.find(key);if(i!=k->at.end())hots.insert(cb->seg),seatLate++;}      // 不在单子上：当场补
(i==k->at.end()?seatMiss:seatHit)++;if(i==k->at.end()&&seatDiff()){static std::map<string,int> *m=new std::map<string,int>;Hold l(seatG);const int c=++(*m)[p->name+" "+std::to_string(n)];if(!(c&(c-1))&&c>=64)fprintf(stderr,"[先算位置] 没存下：%s %u 点，第 %d 回，单子 %zu、存了 %zu\n",p->name.c_str(),n,c,k->seen.size(),k->at.size());}if(i!=k->at.end()&&seatDiff())if(auto u=k->used.find(key);u!=k->used.end())seatGap(u->second,(const char*)s.p0,s.n0);return i==k->at.end()?0:i->second;}
// 这一张头一回要为别的东西停下来等（帆影、岸边都会），趁这一次把船的位置也算掉，不另外多等一回。算骨架的参数得都到齐了
static void seatEarly(VCmd *cb,const std::set<uint64_t> &hots){auto &k=cb->seats;if(!k||!k->on||k->done||k->p.empty()||!hots.count(cb->seg))return;vector<Seat> L;{Hold l(seatG);for(auto &e:seatLast){if(e.second.empty()||e.second.size()<=L.size())continue;bool all=true;for(auto &s:e.second)all&=s.idle||k->p.count(s.b[2]);if(all)L=e.second;}}
 if(L.empty())return;k->done=true;for(auto &e:L)if(!e.firm)e.firm=seatFirm(e.bo[1],e.n);seatAll(cb,*k,L);}
static void seatKeep(VCmd *cb){if(!cb->seats||cb->seats->seen.empty())return;Hold l(seatG);if(seatLast.size()>4&&!seatLast.count(cb->seats->first))seatLast.clear();auto &L=seatLast[cb->seats->first];auto &N=cb->seats->seen;for(auto &o:L)if(++o.idle<8&&N.size()<48){bool have=false;for(auto &e:N)have|=e.b[1]==o.b[1]&&e.b[2]==o.b[2]&&e.vs->lib==o.vs->lib;if(!have)N.push_back(o);}L=std::move(N);cb->seats=nullptr;}
// 算骨架那几道带着这条船这一张的参数，记下来给上面用
static void seatNote(VCmd *cb,VFunction *f,const Side &s){if(seatDiff()&&cb->seats&&cb->seats->done&&cb->seats->on)for(auto &e:f->i->buf)if(e.second)for(auto &q:cb->seats->seen)for(int i:{2,4,7,8})if(q.b[i]&&q.b[i]==s.b[e.first]){static std::set<string> *said=new std::set<string>;Hold l(seatG);if(said->insert(f->n+std::to_string(i)).second)fprintf(stderr,"[先算位置] 算完以后 %s 又写了 %d 号\n",f->n.c_str(),i);}
 if((f->n!="solvePose"&&f->n!="escortPose"&&f->n!="paintWash")||!s.p0||!s.b[1])return;auto &k=cb->seats;if(!k){k=std::make_shared<SeatBook>();k->on=seatOn();}if(k->on)k->p[s.b[1]].assign((const char*)s.p0,(const char*)s.p0+s.n0);}
