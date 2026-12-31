// A tile of upland worn down by its own rivers. Uplift against stream power,
// solved downstream first (Braun and Willett 2013), with creep on the slopes.
// Edges wrap, so ravines run on from one tile to the next.
#include <algorithm>
#include <cmath>
#include <cstdio>
#include <random>
#include <vector>
using namespace std;
int main(int c,char**v){
    const int N=512,n=N*N;mt19937 rng(1031);uniform_real_distribution<float> u(0,1);
    vector<float> h(n),base(n),area(n),next(n);vector<int> to(n),order(n);
    auto at=[&](int x,int y){return ((y%N+N)%N)*N+(x%N+N)%N;};
    // Smooth periodic field for the lie of the land and its base level.
    auto field=[&](int cells){
        vector<float> g(cells*cells),out(n);for(auto&a:g)a=u(rng)*2-1;
        for(int y=0;y<N;y++)for(int x=0;x<N;x++){
            float X=float(x)*cells/N,Y=float(y)*cells/N;int i=X,j=Y;X-=i;Y-=j;X=X*X*(3-2*X);Y=Y*Y*(3-2*Y);
            auto G=[&](int a,int b){return g[(b%cells)*cells+a%cells];};
            out[y*N+x]=(G(i,j)*(1-X)+G(i+1,j)*X)*(1-Y)+(G(i,j+1)*(1-X)+G(i+1,j+1)*X)*Y;
        }
        return out;
    };
    auto a=field(3),b=field(7),d=field(17),e=field(61);
    vector<float> lie(n);for(int i=0;i<n;i++){lie[i]=a[i]+.55f*b[i]+.22f*d[i];h[i]=lie[i]*4+e[i]*1.2f+u(rng)*.3f;}
    auto rank=lie;nth_element(rank.begin(),rank.begin()+n/30,rank.end());float low=rank[n/30];
    const float dt=1,U=.32f,K=.028f,m=.45f,D=.035f;
    for(int step=0;step<420;step++){
        for(int y=0;y<N;y++)for(int x=0;x<N;x++){
            int i=y*N+x;to[i]=i;if(lie[i]<low)continue;
            float best=0;
            for(int dy=-1;dy<=1;dy++)for(int dx=-1;dx<=1;dx++)if(dx||dy){
                int j=at(x+dx,y+dy);float s=(h[i]-h[j])/sqrt(float(dx*dx+dy*dy));if(s>best){best=s;to[i]=j;}
            }
        }
        for(int i=0;i<n;i++)order[i]=i,area[i]=1;
        sort(order.begin(),order.end(),[&](int p,int q){return h[p]!=h[q]?h[p]>h[q]:p<q;});
        for(int i:order)if(to[i]!=i)area[to[i]]+=area[i];
        for(int k=n-1;k>=0;k--){
            int i=order[k];if(lie[i]<low){h[i]*=.96f;continue;}
            float rise=U*(1+.45f*b[i]);
            if(to[i]==i){h[i]+=dt*rise;continue;}
            int j=to[i];float F=K*dt*pow(area[i],m)*(1+.5f*d[i])*((i-j)%N&&abs(i-j)>1?.707f:1);
            h[i]=(h[i]+dt*rise+F*h[j])/(1+F);
        }
        for(int y=0;y<N;y++)for(int x=0;x<N;x++){
            int i=y*N+x;next[i]=h[i]+D*(h[at(x+1,y)]+h[at(x-1,y)]+h[at(x,y+1)]+h[at(x,y-1)]-4*h[i]);
        }
        h.swap(next);
    }
    FILE*f=fopen(v[1],"wb");fwrite(h.data(),4,n,f);fwrite(area.data(),4,n,f);fclose(f);
}
