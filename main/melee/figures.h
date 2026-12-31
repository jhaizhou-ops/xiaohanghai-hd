// 人物贴图的唯一入口。箱子是什么格式由 pack/pack.h 管（交接/素材格式.md 第四节），这里管的是边打边解：
// 一段动作 12 格一节，眼前要用哪几格随时报上来；解码器停在半路等着，要到哪格往下喂到哪格，只留用得到的，演过去就放掉。
#pragma once
#define PACK_MOVIE
#include "../pack/pack.h"
#include <array>
#include <climits>
#include <map>
#include <memory>
#include <mutex>
#include <set>
#include <string>
#include <tuple>
#include <vector>
// 一格人物：颜色（亮度、色度）、轮廓、皮肤和身形、法线；框是素材坐标，几张图各有各的分辨率，都铺满这个框
struct Cel{id<MTLTexture> tex[5];float box[4];const int16_t*foot;int feet;CVPixelBufferRef im[3]={};Cel()=default;Cel(const Cel&)=delete;~Cel(){for(auto i:im)CVPixelBufferRelease(i);}};
class Figures{
 struct Book:PackMovie{~Book(){pack_movie_close(this);}};
 // 一节：眼前要用箱子里的第几格；再往后会用到的，路过就留下；手里留着哪几格，哪几格还没齐（颜色、轮廓、表面先到的等着）；三路解码停在哪
 struct Shot{const Book*book;int move,gop;std::set<int> cells,later;std::map<int,std::shared_ptr<Cel>> kept,half;std::array<PackStream,3> way{};std::mutex lock;~Shot(){shut(way);}
  bool wanted(int f)const{return cells.count(f)||later.count(f);}};
 static void shut(std::array<PackStream,3>&w){for(auto&s:w)pack_stream_close(&s);}
 struct Place{Shot*shot=nullptr;int cell=0;bool near=true;};
 id<MTLDevice> card=nil;std::vector<std::unique_ptr<Book>> books;std::map<std::pair<const Book*,std::pair<int,int>>,std::unique_ptr<Shot>> shots;std::map<std::pair<std::string,int>,Place> places;std::mutex index;dispatch_group_t chores=dispatch_group_create();
 // 要第 cell 格：连同眼前要用的一起喂到。三路存放的次序不一样，各喂各的；喂过了头的（循环、倒回、后来才想起要的），先把前头剩的喂完，再从这一节的头来
 void decode(Shot&s,int cell){
  if(!s.way[0].raw)for(int k=0;k<3;k++)if(!pack_stream_open(&s.way[k],s.book,s.move,s.gop,k,small&&k<2?2:1)){shut(s.way);return;}
  for(uint32_t i=0;i<s.way[0].n;i++)if(const int f=pack_stream_frame(&s.way[0],i);!s.kept.count(f)&&(f==cell||s.wanted(f)))if(auto&c=s.half[f];!c)c=std::make_shared<Cel>();
  std::array<int,3> fine{};auto F=fine.data();auto S=&s;
  dispatch_apply(3,DISPATCH_APPLY_AUTO,^(size_t k){auto&w=S->way[k];
   auto need=[&]{uint32_t to=0;for(uint32_t i=w.at;i<w.n;i++)if(const int f=pack_stream_frame(&w,i);f==cell||S->cells.count(f))if(auto h=S->half.find(f);h!=S->half.end()&&!h->second->im[k])to=i+1;return to;};
   auto feed=[&]{const uint32_t to=need();return !to||pack_stream_feed(&w,to,^(int f,CVPixelBufferRef im){if(auto h=S->half.find(f);h!=S->half.end()&&!h->second->im[k])h->second->im[k]=CVPixelBufferRetain(im);});};
   F[k]=feed();if(F[k]&&!S->half.find(cell)->second->im[k])w.at=0,F[k]=feed();});
  auto&v=s.book->move[s.move];
  for(auto h=s.half.begin();h!=s.half.end();){auto c=h->second;auto im=c->im;if(!im[0]||!im[1]||!im[2]){++h;continue;}
   bool ok=true;for(int i=0;i<5;i++)ok&=(c->tex[i]=pack_plane(card,im[i/2],i%2))!=nil;
   if(ok)c->box[0]=v.x,c->box[1]=v.y,c->box[2]=v.w,c->box[3]=v.h,c->foot=pack_movie_soles(s.book,s.move,h->first,&c->feet),s.kept[h->first]=c;h=s.half.erase(h);}
  bool more=fine[0]&&fine[1]&&fine[2];if(more){more=false;for(auto&[f,h]:s.half)more|=s.wanted(f);}if(!more)s.half.clear(),shut(s.way);}      // 这一节往后没有要用的了，解码器还回去
 Place find(const std::string&key,int number){                // 动作名带各人的后缀，几个人放在一起不会撞
  std::lock_guard<std::mutex> l(index);auto [it,fresh]=places.try_emplace({key,number});auto&p=it->second;
  if(fresh)for(auto&b:books)if(const int m=pack_movie_find(b.get(),key.c_str());m>=0){
   p.cell=pack_movie_frame(b.get(),m,number);p.near=p.cell<0;if(p.near){auto t=pack_movie_numbers(b.get(),m);int best=INT_MAX;for(int i=0;i<b->move[m].frames;i++)if(const int d=abs(t[i]-number);d<best)best=d,p.cell=i;}      // 万一缺一格，拿同一段动作里最近的顶上，外面记一笔，人不能凭空不见
   const int g=p.cell/b->move[m].gop;auto&s=shots[{b.get(),{m,g}}];if(!s){s=std::make_unique<Shot>();s->book=b.get();s->move=m;s->gop=g;}p.shot=s.get();break;}
  return p;}
public:
 bool small=false;                                           // 几对同场时人只有单挑一半大，颜色和轮廓就只解一半边长
 typedef std::set<std::pair<std::string,int>> Wish;          // 动作、第几格
 ~Figures(){dispatch_group_wait(chores,DISPATCH_TIME_FOREVER);shots.clear();pack_decoder_rest();}
 bool open(id<MTLDevice> dev,NSString*path){card=dev;auto b=std::make_unique<Book>();if(!pack_movie_open(b.get(),path.fileSystemRepresentation))return false;books.push_back(std::move(b));return true;}
 // 眼前要用的就是这些：别的放掉，还在画的那几格由画面自己拿着。
 // soon 是再往后一秒会用到的：不为它们提前解，只是解眼前的顺路经过了就留下，不然到时候又得从那一节的头来
 void want(const Wish&w,const Wish&soon={}){
  std::map<Shot*,std::set<int>> now,then;for(auto&[k,n]:w)if(auto p=find(k,n);p.shot)now[p.shot].insert(p.cell);for(auto&[k,n]:soon)if(auto p=find(k,n);p.shot)then[p.shot].insert(p.cell);
  std::vector<Shot*> all;{std::lock_guard<std::mutex> l(index);for(auto&[k,s]:shots)all.push_back(s.get());}
  struct Past{std::vector<std::shared_ptr<Cel>> cels;std::vector<std::array<PackStream,3>> ways;};auto past=std::make_shared<Past>();      // 演过去的图和解码器，放起来要和系统打交道，到后台去放，别占着画面线程
  for(auto s:all)if(std::unique_lock<std::mutex> l(s->lock,std::try_to_lock);l){s->cells=std::move(now[s]);s->later=std::move(then[s]);
   for(auto j=s->kept.begin();j!=s->kept.end();)if(s->wanted(j->first))j++;else past->cels.push_back(std::move(j->second)),j=s->kept.erase(j);
   for(auto j=s->half.begin();j!=s->half.end();)if(s->wanted(j->first))j++;else past->cels.push_back(std::move(j->second)),j=s->half.erase(j);
   if(s->way[0].raw&&s->cells.empty()&&s->later.empty())past->ways.push_back(s->way),s->way={};}
  if(!past->cels.empty()||!past->ways.empty())dispatch_group_async(chores,dispatch_get_global_queue(QOS_CLASS_UTILITY,0),^{past->cels.clear();for(auto&w:past->ways)shut(w);past->ways.clear();});}
 // 在后台线程调；没解到那一格就往下解
 std::shared_ptr<Cel> get(const std::string&key,int number,bool&near){auto p=find(key,number);near=p.near;if(!p.shot)return nullptr;auto&s=*p.shot;std::lock_guard<std::mutex> l(s.lock);auto c=s.kept.find(p.cell);if(c==s.kept.end()){decode(s,p.cell);c=s.kept.find(p.cell);}if(c==s.kept.end()){near=true;return nullptr;}return c->second;}
};
// 奥义背景的一格：手绘的只有 luma，里头就是整张彩图；逐格放的分亮度、色度，前景另有轮廓。显卡直接取，不转成彩图
struct Plate{id<MTLTexture> luma=nil,hue=nil,edge=nil;CVPixelBufferRef im[2]={};Plate()=default;Plate(const Plate&)=delete;~Plate(){for(auto i:im)CVPixelBufferRelease(i);}};
// 逐格背景的入口：一部一个箱子，六格一节，解一次供连着的几格用。眼前要用哪几格随时报上来，别的放掉：一格三兆半，前景另有一张
class Reels{
public:
 static constexpr int GOP=6;                                 // 一节几格，见 pack/reel.py
 struct Spot{std::string part,clip;int number=0;bool operator<(const Spot&o)const{return std::tie(part,clip,number)<std::tie(o.part,o.clip,o.number);}};      // 哪一部、哪一段、第几号
private:
 struct Reel:PackMovie{std::mutex lock;std::map<std::pair<int,int>,std::shared_ptr<Plate>> kept;~Reel(){pack_movie_close(this);}};      // 段、箱子里第几格
 std::map<std::string,std::shared_ptr<Reel>> all;std::mutex gate;
 static std::pair<int,int> cell(const Reel*r,const Spot&s){const int m=pack_movie_find(r,s.clip.c_str());return {m,m<0?-1:pack_movie_frame(r,m,s.number)};}
public:
 void clear(){std::lock_guard<std::mutex> l(gate);all.clear();}
 void want(const std::set<Spot>&w){
  std::lock_guard<std::mutex> l(gate);
  for(auto&[part,r]:all)if(std::unique_lock<std::mutex> l(r->lock,std::try_to_lock);l){std::set<std::pair<int,int>> now;for(auto&s:w)if(s.part==part)now.insert(cell(r.get(),s));for(auto j=r->kept.begin();j!=r->kept.end();)if(now.count(j->first))++j;else j=r->kept.erase(j);}}
 std::shared_ptr<Plate> get(id<MTLDevice> dev,NSString*dir,const Spot&s){
  std::shared_ptr<Reel> r;{std::lock_guard<std::mutex> l(gate);auto&o=all[s.part];if(!o){auto n=std::make_shared<Reel>();if(!pack_movie_open(n.get(),[dir stringByAppendingFormat:@"/%s.pack",s.part.c_str()].fileSystemRepresentation)){all.erase(s.part);return nullptr;}o=n;}r=o;}
  const auto key=cell(r.get(),s);if(key.second<0)return nullptr;std::lock_guard<std::mutex> l(r->lock);auto i=r->kept.find(key);
  if(i==r->kept.end()){
   auto K=std::make_shared<std::map<int,std::shared_ptr<Plate>>>();auto g=std::make_shared<std::mutex>();
   for(int track=0;track<2;track++)pack_movie_read(r.get(),key.first,key.second/r->move[key.first].gop,track,^(int frame,CVPixelBufferRef im){
    std::lock_guard<std::mutex> l(*g);auto&p=(*K)[frame];if(!p)p=std::make_shared<Plate>();
    p->im[track]=CVPixelBufferRetain(im);if(track)p->edge=pack_plane(dev,im,0);else p->luma=pack_plane(dev,im,0),p->hue=pack_plane(dev,im,1);});
   for(auto&[f,p]:*K)r->kept.try_emplace({key.first,f},p);i=r->kept.find(key);}
  return i!=r->kept.end()&&i->second->luma&&i->second->hue?i->second:nullptr;}
};
