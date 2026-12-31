// 资源包：认、边解边核、断了接着来，再和 app 自己带的素材搭成一棵树。格式见 交接/分包.md，出包的是 pack/res.py。iPhone 和 Mac 都用这份。
// 家（home）底下：in.hailu 收到的包（要解的时候才有）；<凭据>.part/ 解到一半的；<凭据>/ 解好的，永远不动；tree/ 全是链接的那棵树，程序在里头跑。认是不是资源包、怎么跟玩家说，在 carry.h。凭据是 res.tsv 的 SHA-256 前 16 位。
#pragma once
#import <Foundation/Foundation.h>
#include <CommonCrypto/CommonDigest.h>
#include <dirent.h>
#include <fcntl.h>
#include <sys/clonefile.h>
#include <sys/stat.h>
#include <unistd.h>
#include <algorithm>
#include <functional>
#include <set>
#include <string>
#include <string_view>
#include <unordered_map>
#include <vector>
#include "carry.h"
struct Parcel{
    using S=std::string;
    struct Need{int version=-1;S sum;std::set<S> gone;};   // app 的 res.txt：要第几版、凭据、那版里不要了的
    struct Item{S path,sum;uint64_t at=0,size=0,head=0;};  // head：这一份从包里哪儿起头，截短时截到这儿
    S app,home;Need need;Carry::Need want()const{return {need.version,need.sum};}                                  // app：应用自己带的 game/
    // ---------- 小工具 ----------
    static S hex(const uint8_t *h){S s;char b[3];for(int i=0;i<32;i++)snprintf(b,3,"%02x",h[i]),s+=b;return s;}
    static bool slurp(const S &f,S &to){const int fd=open(f.c_str(),O_RDONLY|O_CLOEXEC);if(fd<0)return false;struct stat s;fstat(fd,&s);to.resize(s.st_size);const ssize_t n=pread(fd,to.data(),to.size(),0);close(fd);return n==(ssize_t)to.size();}
    static bool spill(const S &f,const S &what){const S t=f+".new";const int fd=open(t.c_str(),O_WRONLY|O_CREAT|O_TRUNC|O_CLOEXEC,0644);if(fd<0)return false;const bool ok=write(fd,what.data(),what.size())==(ssize_t)what.size()&&!fsync(fd);close(fd);return ok&&!rename(t.c_str(),f.c_str());}
    static std::vector<std::string_view> cut(std::string_view s,char c){std::vector<std::string_view> v;for(size_t a=0;a<=s.size();){const size_t b=std::min(s.find(c,a),s.size());v.push_back(s.substr(a,b-a));a=b+1;}return v;}
    static uint32_t u32(const uint8_t *p){uint32_t v;memcpy(&v,p,4);return v;}static uint32_t u16(const uint8_t *p){return p[0]|p[1]<<8;}
    static void wipe(const S &p){[NSFileManager.defaultManager removeItemAtPath:@(p.c_str()) error:nil];}
    static bool there(const S &p){struct stat s;return !lstat(p.c_str(),&s);}
    void folders(const S &file,std::set<S> &made)const{for(size_t q=home.size()+1;(q=file.find('/',q))!=S::npos;q++){S d=file.substr(0,q);if(made.insert(d).second)mkdir(d.c_str(),0755);}}
    static uint64_t room(const S &p){NSNumber *n=nil;NSURL *u=[NSURL fileURLWithPath:@(p.c_str())];[u getResourceValue:&n forKey:NSURLVolumeAvailableCapacityForImportantUsageKey error:nil];if(n.longLongValue>0)return n.longLongValue;[u getResourceValue:&n forKey:NSURLVolumeAvailableCapacityKey error:nil];return MAX(0,n.longLongValue);}
    static NSString *big(uint64_t n){return n>=1000000000?[NSString stringWithFormat:@"%.1f GB",ceil(n/1e8)/10]:[NSString stringWithFormat:@"%.0f MB",ceil(n/1e6)];}
    // ---------- 开机 ----------
    Parcel(NSString *game,NSString *where):app(game.fileSystemRepresentation),home(where.fileSystemRepresentation){
        [NSFileManager.defaultManager createDirectoryAtPath:where withIntermediateDirectories:YES attributes:nil error:nil];[[NSURL fileURLWithPath:where] setResourceValue:@YES forKey:NSURLIsExcludedFromBackupKey error:nil];
        S t;if(!slurp(app+"/res.txt",t))return;const auto L=cut(t,'\n');const auto h=cut(L[0],'\t');if(h.size()<4||h[0]!="hailu"||h[1]!="1")return;need.version=atoi(S(h[2]).c_str());need.sum=S(h[3]);for(size_t i=1;i<L.size();i++)if(L[i].size())need.gone.insert(S(L[i]));}
    S full()const{return home+"/"+need.sum.substr(0,16);}
    bool have()const{return need.version>=0&&there(full()+"/res.tsv");}      // 整夹改名是最后一步，名字在就是齐的
    S inbox()const{return home+"/in.hailu";}
    // ---------- 搭树 ----------
    // 换过 app 才重搭：iPhone 每次更新，应用的路径都会变。树先搭在旁边，好了才换上去
    bool tree(S &root){
        root=home+"/tree";struct stat s;S key,was;{const S exe=NSProcessInfo.processInfo.arguments[0].fileSystemRepresentation;stat(exe.c_str(),&s);struct stat r;stat((app+"/res.txt").c_str(),&r);key=app+"\n"+home+"\n"+need.sum+"\n"+std::to_string(s.st_size)+" "+std::to_string(s.st_mtime)+" "+std::to_string(r.st_mtime)+" "+std::to_string(r.st_ino)+"\n";}
        if(slurp(root+"/key",was)&&was==key)return true;
        const S t=home+"/tree.new",from=full();wipe(t);mkdir(t.c_str(),0755);std::set<S> made;bool ok=true;std::set<S> mine;
        // app 的先摆。开局档要真的一份：它会整夹抄进航程里去写，是链接就写穿到原件
        std::function<void(const S&)> walk=[&](const S &d){DIR *D=opendir((app+d).c_str());if(!D){ok=false;return;}while(dirent *e=readdir(D)){const S n=e->d_name;if(n=="."||n=="..")continue;const S r=d+"/"+n;struct stat q;if(lstat((app+r).c_str(),&q)){ok=false;continue;}
            if(S_ISDIR(q.st_mode)){walk(r);continue;}
            const S to=t+r;folders(to,made);if(S_ISLNK(q.st_mode)){char b[1024];const ssize_t k=readlink((app+r).c_str(),b,sizeof b-1);b[MAX(0,k)]=0;if(symlink(b,to.c_str()))ok=false;continue;}
            mine.insert(r.substr(1));if(r.find("/save/")!=S::npos){if(clonefile((app+r).c_str(),to.c_str(),0)&&![NSFileManager.defaultManager copyItemAtPath:@((app+r).c_str()) toPath:@(to.c_str()) error:nil])ok=false;chmod(to.c_str(),0644);}
            else if(symlink((app+r).c_str(),to.c_str()))ok=false;}closedir(D);};
        walk("");S list;if(!slurp(from+"/res.tsv",list))return false;const auto L=cut(list,'\n');
        for(size_t i=1;i<L.size();i++){if(L[i].empty())continue;const auto c=cut(L[i],'\t');const S p(c[2]);if(mine.count(p)||need.gone.count(p))continue;const S a=from+"/"+p,b=t+"/"+p;if(stat(a.c_str(),&s)||uint64_t(s.st_size)!=strtoull(S(c[1]).c_str(),0,10)){fprintf(stderr,"[资源包] 少了 %s\n",p.c_str());wipe(from);return false;}      // 少一个就当没有，重新导入
            folders(b,made);if(symlink(a.c_str(),b.c_str()))ok=false;}
        for(auto &x:{std::pair<const char*,const char*>{"bin","build/bin"},{"model","../../model"},{"shore","../reference/shore"}}){const S d=t+"/main/coasts/sailing/"+x.first;folders(d,made);if(!there(d)&&symlink(x.second,d.c_str()))ok=false;}      // 电脑上也是这三个
        if(!ok||!spill(t+"/key",key)){wipe(t);return false;}
        const S old=home+"/tree.old";wipe(old);rename(root.c_str(),old.c_str());if(rename(t.c_str(),root.c_str()))return false;wipe(old);
        for(NSString *n in [NSFileManager.defaultManager contentsOfDirectoryAtPath:@(home.c_str()) error:nil])if(![n isEqual:@"tree"]&&![n isEqual:@(need.sum.substr(0,16).c_str())])wipe(home+"/"+n.fileSystemRepresentation);      // 上一版的资源包、没用上的，都清掉
        return true;}
    // ---------- 导入 ----------
    // 读包的目录。回空字符串是认得；不然是给玩家看的话
    NSString *look(int fd,uint64_t len,std::vector<Item> &V,S &list){
        NSString *const odd=words(Carry::BROKEN,0,"目录"),*const cut_=words(Carry::HALF);bool io=false;auto got=[&](void *to,size_t n,uint64_t at){for(size_t k=0;k<n;){const ssize_t r=pread(fd,(char*)to+k,n-k,at+k);if(r<0&&errno==EINTR)continue;if(r<=0){io=r<0;if(io)fprintf(stderr,"[资源包] 第 %llu 个字节读不出来：%s\n",at+k,strerror(errno));return false;}k+=r;}return true;};auto no=[&](NSString *s){return io?words(Carry::DISK):s;};      // 读不出来，不叫坏了
        uint8_t t[22];if(len<22||!got(t,22,len-22)||u32(t)!=0x06054b50)return no(cut_);
        const uint32_t n=u16(t+10),z=u32(t+12),o=u32(t+16);if(uint64_t(o)+z+22!=len)return cut_;S d(z,0);if(!got(d.data(),z,o))return no(odd);const uint8_t *p=(const uint8_t*)d.data(),*e=p+z;std::unordered_map<S,Item> M;
        for(uint32_t i=0;i<n;i++){if(p+46>e||u32(p)!=0x02014b50||u16(p+10))return odd;const uint32_t a=u16(p+28),b=u16(p+30),c=u16(p+32);if(p+46+a+b+c>e)return odd;Item x;x.path.assign((const char*)p+46,a);x.head=u32(p+42);x.size=u32(p+24);uint8_t h[30];if(!got(h,30,x.head)||u32(h)!=0x04034b50)return no(words(Carry::BROKEN,0,x.path));x.at=x.head+30+u16(h+26)+u16(h+28);if(x.at+x.size>o)return odd;M[x.path]=x;p+=46+a+b+c;}
        auto r=M.find("res.tsv");if(r==M.end())return odd;list.resize(r->second.size);if(!got(list.data(),list.size(),r->second.at))return no(odd);
        const auto L=cut(list,'\n');const auto h=cut(L[0],'\t');if(h.size()<5||h[0]!="hailu")return odd;uint8_t g[32];CC_SHA256(list.data(),(CC_LONG)list.size(),g);
        if(hex(g)!=need.sum)return words(Carry::BROKEN,0,"res.tsv");
        for(size_t i=1;i<L.size();i++){if(L[i].empty())continue;const auto c=cut(L[i],'\t');auto q=c.size()==3?M.find(S(c[2])):M.end();if(q==M.end()||q->second.size!=strtoull(S(c[1]).c_str(),0,10)||q->first.find("..")!=S::npos||q->first[0]=='/')return words(Carry::BROKEN,0,c.size()==3?S(c[2]):S("res.tsv"));q->second.sum=S(c[0]);V.push_back(q->second);}
        std::sort(V.begin(),V.end(),[](const Item &a,const Item &b){return a.at>b.at;});return nil;}      // 从尾巴往前解
    NSString *words(Carry::Kind k,int version=0,S file=S())const{Carry::Look L;L.kind=k;L.version=version;L.file=file;return @(Carry::say(L,want()).c_str());}
    // 解一个包，或者有人已经解压开的夹子（夹子里的照清单一个个搬）。ours：包是我们自己的一份（已经挪进家里），解完一段就截掉一段，手机上不会占两份；不是我们的，只读不动。
    // 进度记在 part/at：这个位置往后的都已经核过、落了盘。掐断以后从那儿接着来；换一份新传来的包也接得上
    NSString *take(const S &file,bool ours,std::function<void(double)> tell){
        const bool dir=Carry::isdir(file);int fd=-1;struct stat s={};const S part=full()+".part",where=part+(dir?"/at.dir":"/at"),toc=part+"/toc";std::vector<Item> V;S list,note,t;uint64_t done=~0ull;struct Shut{int &f;~Shut(){if(f>=0)close(f);}}shut{fd};
        if(!dir){fd=open(file.c_str(),(ours?O_RDWR:O_RDONLY)|O_CLOEXEC);if(fd<0)return words(Carry::SHUT);fstat(fd,&s);}
        // 截短过的包，尾巴上的目录已经没了，用当初抄下来的那份
        if(!dir&&ours&&slurp(toc,t)&&slurp(part+"/res.tsv.in",list)&&slurp(where,note)&&strtoull(note.c_str(),0,10)>=uint64_t(s.st_size)){for(auto l:cut(t,'\n')){const auto c=cut(l,'\t');if(c.size()==5)V.push_back({S(c[4]),S(c[3]),strtoull(S(c[0]).c_str(),0,10),strtoull(S(c[1]).c_str(),0,10),strtoull(S(c[2]).c_str(),0,10)});}done=strtoull(note.c_str(),0,10);}
        else{
            const bool begun=dir&&ours&&there(where);      // 我们自己的夹子搬到一半：里头本来就少了，别当成坏的
            if(!begun){const auto L=Carry::look(file,want());if(L.kind!=Carry::GOOD&&L.kind!=Carry::OPENED){if(file==inbox())unlink(file.c_str());return words(L.kind,L.version);}}
            if(!dir){if(NSString *no=look(fd,s.st_size,V,list)){if(ours)unlink(file.c_str());return no;}}
            else{if(!slurp(file+"/res.tsv",list)||Carry::sha(list)!=need.sum)return words(Carry::TORN);uint64_t at=0;const auto L=cut(list,'\n');for(size_t i=1;i<L.size();i++){const auto c=cut(L[i],'\t');if(c.size()!=3||c[2].find("..")!=S::npos||c[2][0]=='/')continue;const uint64_t n=strtoull(S(c[1]).c_str(),0,10);V.push_back({S(c[2]),S(c[0]),at,n,at});at+=n+1;}std::reverse(V.begin(),V.end());}      // 夹子没有位置，照清单的次序编一个，好记搬到哪儿
            for(NSString *n in [NSFileManager.defaultManager contentsOfDirectoryAtPath:@(home.c_str()) error:nil]){const S x=home+"/"+n.fileSystemRepresentation;if(x!=part&&x!=file&&x!=inbox())wipe(x);}      // 上一版已经用不上了，先腾地方
            mkdir(part.c_str(),0755);t="";for(auto &x:V)t+=std::to_string(x.at)+"\t"+std::to_string(x.size)+"\t"+std::to_string(x.head)+"\t"+x.sum+"\t"+x.path+"\n";
            if(slurp(where,note)&&slurp(part+"/res.tsv.in",note)&&note==list){slurp(where,note);done=strtoull(note.c_str(),0,10);}      // 同一版，上回解到哪儿就从哪儿接
            else if(!spill(part+"/res.tsv.in",list))return full_(part,1<<20);
            if((!dir&&!spill(toc,t))||(done==~0ull&&!spill(where,std::to_string(done))))return full_(part,1<<20);}
        uint64_t all=0,left=0,most=0;for(auto &x:V){all+=x.size;if(x.at<done)left+=x.size;most=MAX(most,x.size);}
        const uint64_t want=(ours?(dir?0:MIN(left,most+(STRIDE<<1))):left)+(64<<20);if(room(home)<want)return full_(part,want);
        std::set<S> made;std::vector<uint8_t> b(1<<20);std::vector<int> open_;uint64_t since=0;S err;
        // 攒够一段：先落盘，再记到哪儿，最后才截。次序反了，断电就会丢
        auto settle=[&](const Item &x){for(int f:open_)fsync(f),close(f);open_.clear();since=0;if(!spill(where,std::to_string(x.head)))return false;if(ours&&!dir)ftruncate(fd,x.head);return true;};
        struct Drop{std::vector<int> &v;~Drop(){for(int f:v)close(f);}}drop{open_};
        for(size_t i=0;i<V.size();i++){const Item &x=V[i];if(x.at>=done)continue;@autoreleasepool{
            const S to=part+"/"+x.path,from=file+"/"+x.path;folders(to,made);const bool move=dir&&ours;int in=fd,o=-1;struct Shut2{int f,g;~Shut2(){if(f>=0)close(f);if(g>=0)close(g);}}two{-1,-1};
            if(dir){in=two.f=open(from.c_str(),O_RDONLY|O_CLOEXEC);if(in<0&&move)in=two.f=open(to.c_str(),O_RDONLY|O_CLOEXEC);if(in<0)return words(Carry::TORN);}      // 我们自己的夹子直接挪，不占两份；挪过去还没来得及记的，就在那头
            if(!move){o=open(to.c_str(),O_WRONLY|O_CREAT|O_TRUNC|O_CLOEXEC,0644);if(o<0)return full_(part,left);open_.push_back(o);}CC_SHA256_CTX c;CC_SHA256_Init(&c);
            for(uint64_t k=0;k<x.size;){const ssize_t n=pread(in,b.data(),MIN(uint64_t(b.size()),x.size-k),(dir?0:x.at)+k);if(n<0&&errno==EINTR)continue;if(n<=0){fprintf(stderr,"[资源包] %s 读到第 %llu 个字节读不下去：%s\n",x.path.c_str(),k,n?strerror(errno):"到头了");return n<0?words(Carry::DISK):dir?words(Carry::TORN):words(Carry::HALF);}CC_SHA256_Update(&c,b.data(),(CC_LONG)n);if(!move&&write(o,b.data(),n)!=n)return full_(part,left);k+=n;since+=n;}
            uint8_t g[32];CC_SHA256_Final(g,&c);if(hex(g)!=x.sum){fprintf(stderr,"[资源包] 内容不对 %s\n",x.path.c_str());if(ours&&!dir)unlink(file.c_str());return [words(Carry::BROKEN,0,x.path) stringByAppendingString:@"已经解好的不用重来。"];}
            if(move&&there(from)&&rename(from.c_str(),to.c_str()))return full_(part,left);
            left-=x.size;if((since>STRIDE||open_.size()>200)&&!settle(x))return full_(part,left);if(tell)tell(all?1-double(left)/all:1);}}
        if(V.size()&&!settle(V.back()))return full_(part,1<<20);
        if(!spill(part+"/res.tsv",list))return full_(part,1<<20);for(const char *n:{"/at","/at.dir","/toc","/res.tsv.in"})unlink((part+n).c_str());
        if(rename(part.c_str(),full().c_str()))return @"资源包解好了，但没能放到位。请重新打开游戏再试。";if(ours){if(dir)wipe(file);else unlink(file.c_str());}return nil;}
    static constexpr uint64_t STRIDE=128<<20;
    static NSString *full_(const S &at,uint64_t want){const uint64_t r=room(at.substr(0,at.rfind('/')));fprintf(stderr,"[资源包] 写不下去：%s，要 %llu，剩 %llu\n",strerror(errno),want,r);return want>r?[NSString stringWithFormat:@"空间不够，还差 %@。腾出来以后再来一次，会接着上回的导入。",big(want-r)]:@"没能写进去，请腾一点空间再试。会接着上回的导入。";}
};
