// Offline tracing only. The approach corridors are a *negative* placement
// mask for scenery and never become an obstacle in the pilot's chart.
#include "walls.hpp"
#include <array>
using namespace passage;
struct Row{float a[12];};
int main(int argc,char** argv){
    if(argc!=3)return 1;
    Pilot boat;raiseWalls(boat.sea,argv[2]);
    auto plan=readTable<Row>("districts.idx",size_t(ifstream("assets/districts.idx",ios::ate|ios::binary).tellg())/sizeof(Row));     // 正本之后是会长大的城的各档
    vector<int> ports;
    for(int i=0;i<97;i++){
        auto& h=boat.sea.ports[i].phi;
        auto& a=plan[i].a;
        // 四座专属场景没有街区表，岸线方向就用港口自己的
        if(i==11||i==12||i==13||i==55){V e=unit(h);a[0]=e.x;a[1]=e.y;ports.push_back(i);continue;}
        if(a[9]>0)h+=.84*delta(atan2(a[1],a[0]),h);
        if(a[9]>0)ports.push_back(i);
    }
    vector<array<float,3>> track;
    int n,u,v,passed=0;
    ifstream legs("assets/edges.tsv");
    while(legs>>n>>u>>v)for(int rev=0;rev<2;rev++){
        int from=rev?u:v,to=rev?v:u;
        boat.reset(from);
        if(!boat.select(to))return 2;
        boat.gear=2;
        V prev{0,0};
        for(int frame=0;frame<54000&&boat.automatic;frame++){
            boat.step(.05,7.4+.69*sin(boat.time*.147));
            V step=rel(boat.pos,prev);
            if(frame>0 && step.dot(step)<1.)continue;
            prev=boat.pos;
            for(int i:ports){
                auto p=boat.sea.ports[i].road;
                if(abs(p.y-boat.pos.y)>432)continue;
                V q=rel(boat.pos,p);
                if(q.dot(q)>432.*432.)continue;
                auto a=plan[i].a;
                track.push_back({float(i),float(q.x*a[0]+q.y*a[1]),float(q.x*a[1]-q.y*a[0])});
            }
        }
        boat.dock();
        if(!boat.berthed||boat.last!=to)return 3;
        passed++;
    }
    if(!passed||track.empty())return 4;
    ofstream file(argv[1],ios::binary);
    file.write((const char*)track.data(),sizeof(track.front())*track.size());
    printf("swept %d legs, %zu local samples\n",passed,track.size());
    return !file.good();
}
