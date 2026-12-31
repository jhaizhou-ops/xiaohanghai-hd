// 导入资源包：从系统选来的那份抄一份进自己的夹子，边抄边核每个文件，抄完就留着整个读，不解开。
// 只从头往后读一遍：选来的可能在网盘里，不能跳着读（本机上的文件，接着抄时跳过前头）。清单（res.tsv）是包里头一个文件，先核它，不对的马上就说。
// 断了接着抄：<凭据>.at 记着“抄到这儿、核过、落了盘”，下回从那儿接，换一份新传来的也接得上，同一版的包一个字节都不差。
#include "parcels.h"
#include "../../main/app/carry.h"
#include <dirent.h>
#include <errno.h>
#include <fcntl.h>
#include <string.h>
#include <sys/stat.h>
#include <sys/statvfs.h>
#include <unistd.h>
#include <algorithm>
#include <thread>
#include <unordered_map>
#include <vector>
using std::string;using std::string_view;
std::atomic<float> bring_done{0};std::atomic<bool> bring_ours{false};
namespace{
constexpr int64_t STRIDE=128<<20,SPARE=64<<20;
uint32_t u32(const uint8_t *p){uint32_t v;memcpy(&v,p,4);return v;}uint32_t u16(const uint8_t *p){return p[0]|p[1]<<8;}
struct Good{int64_t size;string sum;};
string big(int64_t n){char b[32];n>=1000000000?snprintf(b,32,"%.1f GB",(n+99999999)/100000000/10.):snprintf(b,32,"%lld MB",(long long)((n+999999)/1000000));return b;}
int64_t room(const string &d){struct statvfs s;return statvfs(d.c_str(),&s)?0:int64_t(s.f_bavail)*s.f_frsize;}
struct Job{
    int in=-1,out=-1,err=0;int64_t at=0,size=0,kept=0;string dir,note;std::vector<uint8_t> b=std::vector<uint8_t>(1<<20);
    ~Job(){if(in>=0)close(in);if(out>=0)close(out);}
    bool get(void *to,size_t n){for(size_t k=0;k<n;){const ssize_t r=read(in,(char*)to+k,n-k);if(r<0&&errno==EINTR)continue;if(r<=0){err=r<0?errno:0;return false;}k+=r;}return true;}      // err：不是到头了，是读不出来
    bool put(const void *p,size_t n){for(size_t k=0;k<n;){const ssize_t r=write(out,(const char*)p+k,n-k);if(r<0&&errno==EINTR)continue;if(r<=0)return false;k+=r;}at+=n;return true;}
    bool keep(int64_t to){if(to<=kept)return true;if(fsync(out))return false;const string t=note+".new";const int f=open(t.c_str(),O_WRONLY|O_CREAT|O_TRUNC|O_CLOEXEC,0600);if(f<0)return false;const string s=std::to_string(to)+"\n";const bool ok=write(f,s.data(),s.size())==ssize_t(s.size())&&!fsync(f);close(f);if(!ok||rename(t.c_str(),note.c_str()))return false;kept=to;return true;}      // 先落盘，再记
    string full(){const int why=errno;bring_ours=true;const int64_t r=room(dir),want=std::max<int64_t>(size-at,0)+SPARE;fprintf(stderr,"[资源包] 写不下去：%s，要 %lld，剩 %lld\n",strerror(why),(long long)want,(long long)r);return want>r?"空间不够，还差 "+big(want-r)+"。腾出来以后再来一次，会接着上回的导入。":"没能写进去，请腾一点空间再试。会接着上回的导入。";}
};
}
// 拼的次序、对齐、头上的写法都照 main/pack/res.py，所以每样东西的位置和原来的包一样，断了能接着来；只有校验和写 0，内容由 SHA-256 核
string bring_loose(const std::function<int(const char*)> &open,const string &dir){
    int p[2];if(pipe2(p,O_CLOEXEC)){bring_ours=true;return "没能导入，请再试一次。";}string lost;
    std::thread feed([&]{
        const int o=p[1];int64_t at=0;auto put=[&](const void *q,size_t n){for(size_t k=0;k<n;){const ssize_t r=write(o,(const char*)q+k,n-k);if(r<0&&errno==EINTR)continue;if(r<=0)return false;k+=r;}at+=n;return true;};
        struct One{string name;uint32_t head,size;};std::vector<One> L;string list;std::vector<char> b(1<<20);auto w=[](string &s,uint32_t v,int n){for(;n--;v>>=8)s+=char(v);};
        auto mid=[&](string &s,const One &x){w(s,20,2);w(s,0,2);w(s,0,2);w(s,0,2);w(s,0x5c21,2);w(s,0,4);w(s,x.size,4);w(s,x.size,4);w(s,x.name.size(),2);};
        auto one=[&](const string &name,int64_t size,int fd){
            One x{name,uint32_t(at),uint32_t(size)};string h="PK\3\4";mid(h,x);const int64_t to=size>=65536?16384:4;int64_t q=-(at+30+int64_t(name.size()))%to;if(q<0)q+=to;if(q&&q<4)q+=to;w(h,q,2);h+=name;if(q){w(h,0xd935,2);w(h,q-4,2);h.resize(h.size()+q-4);}
            L.push_back(x);if(!put(h.data(),h.size()))return false;if(fd<0)return put(list.data(),list.size());for(int64_t k=size;k>0;){const ssize_t n=read(fd,b.data(),std::min<int64_t>(k,b.size()));if(n<=0){lost=name;return false;}if(!put(b.data(),n))return false;k-=n;}return true;};
        [&]{
            int fd=open("res.tsv");if(fd<0){lost="res.tsv";return;}for(ssize_t n;(n=read(fd,b.data(),b.size()))>0;)list.append(b.data(),n);close(fd);if(!one("res.tsv",list.size(),-1))return;
            for(size_t a=list.find('\n')+1;a&&a<list.size();){const size_t e=std::min(list.find('\n',a),list.size());const string l=list.substr(a,e-a);a=e+1;const size_t t=l.find('\t',65);if(t==l.npos)return;const string n=l.substr(t+1);fd=open(n.c_str());if(fd<0){lost=n;return;}const bool ok=one(n,strtoll(l.c_str()+65,0,10),fd);close(fd);if(!ok)return;}
            const uint32_t dirAt=at;string d;for(auto &x:L){d+="PK\1\2";w(d,0x314,2);mid(d,x);w(d,0,2);w(d,0,2);w(d,0,2);w(d,0,2);w(d,0644u<<16,4);w(d,x.head,4);d+=x.name;}const uint32_t n=d.size();d+="PK\5\6";w(d,0,4);w(d,L.size(),2);w(d,L.size(),2);w(d,n,4);w(d,dirAt,4);w(d,0,2);put(d.data(),d.size());
        }();close(o);});
    const string no=bring(p[0],0,dir);feed.join();if(!lost.empty()&&!no.empty()){fprintf(stderr,"[资源包] 解开的夹子里缺 %s\n",lost.c_str());Carry::Look l;l.kind=Carry::TORN;return Carry::say(l,{pack_need.version,pack_need.sum});}return no;
}
string bring(int from,int64_t size,const string &dir){
    auto say=[](Carry::Kind k,int v=0){Carry::Look l;l.kind=k;l.version=v;return Carry::say(l,{pack_need.version,pack_need.sum});};      // 说的话五个平台一套
    const string odd=say(Carry::ALIEN),less=say(Carry::BROKEN);
    Job j;struct stat src;const bool local=!fstat(from,&src)&&S_ISREG(src.st_mode);bring_ours=false;auto cut=[&]{if(!local)bring_ours=true;if(!j.err)return say(Carry::HALF);fprintf(stderr,"[资源包] 选来的那份读到 %.0f MB 读不出来了：%s\n",j.at/1e6,strerror(j.err));return say(Carry::DISK);};auto hurt=[&](const string &n){Carry::Look l;l.kind=Carry::BROKEN;l.file=n;return Carry::say(l,{pack_need.version,pack_need.sum});};      // 没到头就读不出来，不叫没下完，也不叫坏了
    j.in=from;j.dir=dir;mkdir(dir.c_str(),0700);const string end=pack_res(dir),part=end+".part";j.note=end+".at";bring_done=0;
    // 清单
    uint8_t h[30];if(from<0)return say(Carry::SHUT);if(!j.get(h,30))return j.err?cut():odd;if(u32(h)!=0x04034b50||u16(h+8)||u16(h+26)!=7)return odd;const uint32_t z=u32(h+22),over=7+u16(h+28);if(z<16||z>(64<<20)||over>65536)return odd;
    string first((char*)h,30);first.resize(30+over+z);if(!j.get(first.data()+30,over+z))return cut();if(first.compare(30,7,"res.tsv"))return odd;const string_view list(first.data()+30+over,z);
    if(list.substr(0,6)!="hailu\t")return odd;const int v=atoi(string(list.substr(8,8)).c_str());if(v!=pack_need.version||list.substr(6,2)!="1\t")return say(Carry::OTHER,v);
    uint8_t g[32];CC_SHA256(list.data(),(CC_LONG)list.size(),g);if(pack_hex(g)!=pack_need.sum)return hurt("res.tsv");
    std::unordered_map<string,Good> M;int64_t all=0;for(size_t a=list.find('\n')+1;a<list.size();){const size_t q=std::min(list.find('\n',a),list.size());const string_view l=list.substr(a,q-a);a=q+1;const size_t p=l.find('\t',65);if(l.size()<67||p==l.npos)continue;const int64_t n=strtoll(string(l.substr(65,p-65)).c_str(),0,10);M[string(l.substr(p+1))]={n,string(l.substr(0,64))};all+=n;}
    j.size=size>0?size:all+all/500;
    // 是对的包了。别的版本用不上了，先腾地方；这一版放好的那份要是还能用，也不会走到这里来，一样清掉，免得占两份
    if(DIR *d=opendir(dir.c_str())){while(auto *x=readdir(d)){const string n=x->d_name,p=dir+"/"+n;if(n!="."&&n!=".."&&p!=part&&p!=j.note)unlink(p.c_str());}closedir(d);}
    j.out=open(part.c_str(),O_RDWR|O_CREAT|O_CLOEXEC,0600);if(j.out<0)return j.full();
    int64_t at=0;if(FILE *f=fopen(j.note.c_str(),"r")){long long x=0;if(fscanf(f,"%lld",&x)==1)at=x;fclose(f);}struct stat s;if(fstat(j.out,&s)||s.st_size<at||at<int64_t(first.size()))at=0;
    if(ftruncate(j.out,at)||lseek(j.out,at,SEEK_SET)<0)return j.full();j.at=j.kept=at;
    if(room(dir)<j.size-at+SPARE)return j.full();
    if(!at){fprintf(stderr,"[资源包] 从头抄，%.0f MB\n",j.size/1e6);if(!j.put(first.data(),first.size()))return j.full();}
    else{fprintf(stderr,"[资源包] 接着上回，从 %.0f MB 起\n",at/1e6);if(fstat(from,&s)||!S_ISREG(s.st_mode)||lseek(from,at-first.size(),SEEK_CUR)<0)for(int64_t k=at-first.size();k>0;){const size_t n=std::min<int64_t>(k,j.b.size());if(!j.get(j.b.data(),n))return cut();k-=n;}}
    // 一个文件一个文件地抄。good：这个位置往前的都核过。出了岔子先把核过的记牢再说话
    int64_t good=j.at;auto stop=[&](const string &say){j.keep(good);return say;};
    for(uint8_t m[4];;){
        if(!j.get(m,4))return stop(cut());if(u32(m)==0x02014b50){if(!j.put(m,4))return stop(j.full());break;}if(u32(m)!=0x04034b50)return stop(odd);
        uint8_t t[26];if(!j.get(t,26))return stop(cut());const uint32_t a=u16(t+22),e=u16(t+24);string name(a+e,0);if(!j.get(name.data(),a+e))return stop(cut());if(!j.put(m,4)||!j.put(t,26)||!j.put(name.data(),a+e))return stop(j.full());
        name.resize(a);const auto i=M.find(name);if(i==M.end()||u16(t+4)||i->second.size!=u32(t+18))return stop(i==M.end()?less:hurt(name));
        CC_SHA256_CTX c;CC_SHA256_Init(&c);for(int64_t k=i->second.size;k>0;){const size_t n=std::min<int64_t>(k,j.b.size());if(!j.get(j.b.data(),n)){CC_SHA256_Final(g,&c);return stop(cut());}CC_SHA256_Update(&c,j.b.data(),n);if(!j.put(j.b.data(),n)){const string x=j.full();CC_SHA256_Final(g,&c);return stop(x);}k-=n;bring_done=std::min(.999f,float(double(j.at)/j.size));}
        CC_SHA256_Final(g,&c);if(pack_hex(g)!=i->second.sum){fprintf(stderr,"[资源包] 内容不对 %s\n",name.c_str());return stop(hurt(name)+"已经抄好的不用重来。");}
        good=j.at;if(good-j.kept>STRIDE&&!j.keep(good))return stop(j.full());}
    // 剩下的是包的目录。照目录再认一遍：少一个都不算
    for(int64_t tail=0;;){const ssize_t n=read(j.in,j.b.data(),j.b.size());if(n<0&&errno==EINTR)continue;if(n<0){j.err=errno;return stop(cut());}if(!n)break;if((tail+=n)>(64<<20))return stop(odd);if(!j.put(j.b.data(),n))return stop(j.full());}
    if(fsync(j.out))return stop(j.full());if(!pack_whole(part.c_str()))return stop(less);if(rename(part.c_str(),end.c_str())){bring_ours=true;return stop("资源包抄好了，但没能放到位。请重新打开游戏再试。");}
    if(const int d=open(dir.c_str(),O_RDONLY|O_DIRECTORY|O_CLOEXEC);d>=0){fsync(d);close(d);}unlink(j.note.c_str());bring_done=1;return "";
}
