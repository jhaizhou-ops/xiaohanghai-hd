// 天自己变：什么时候变、变成哪一种。只算日子和真秒，不碰画面；怎么过渡见 handsky.inc 的 driftSky，什么时候不许变见 skydrift.inc
#include <random>
struct SkyDrift{
    // 晴朗、多云涌浪、风暴、薄云长涌、风暴云隙、海雾。风暴那两种是原版的事，自己变不出来
    static constexpr int Odds[6]={4,3,0,4,0,1};static constexpr double Rest=90;      // 两次之间至少隔这么多真秒
    double due=-1,at=-1e9,day=0;int seen=-1;bool held=false;                          // due 哪一天变；at 上一次换天的真钟点；held 玩家划过，这一趟照他的
    std::mt19937 dice{getenv("SKY_SEED")?unsigned(atoi(getenv("SKY_SEED"))):std::random_device{}()};
    static bool stormy(int k){return k==2||k==4;}
    double within(double a,double b){return a+(b-a)*(dice()/4294967296.);}
    void trip(){held=false;}                                // 进了港、落到新地方：又归天自己管
    void anew(){due=-1;seen=-1;held=false;}                 // 换了一份档
    // 问一次。当前是 k，这会儿变不变得；返回要变成哪一种，-1 不变
    int ask(double today,double now,int k,bool may){
        day=today;
        if(k!=seen||due-day>8){seen=k;at=now;due=day+(stormy(k)?0:k==5?within(1,2.5):within(3,8));}      // 别处换的天（划的、风暴过完）也从这一刻重新算；雾散得快；没人管的风暴（全军覆没、换了档）尽快收
        if(held||!may||day<due||now-at<Rest)return -1;
        int all=0;for(int i=0;i<6;i++)if(i!=k)all+=Odds[i];int n=int(within(0,all)),to=0;while(to==k||(n-=Odds[to])>=0)to++;
        return to;
    }
};
