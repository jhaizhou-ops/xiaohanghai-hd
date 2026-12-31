// Use the same A* implementation as the live pilot. The reverse leg can
// have different turns, so it is calculated and validated independently.
#include "walls.hpp"
using namespace passage;
int main(int argc,char** argv){
    if(argc!=3)return 1;
    Ocean sea;raiseWalls(sea,argv[2]);
    ifstream edges("assets/edges.tsv");
    ofstream out(argv[1],ios::binary);
    const uint64_t mark=sea.stamp();out.write((const char*)&mark,sizeof mark);
    int id,a,b,count=0;
    while(edges>>id>>a>>b){
        for(int rev:{0,1}){
            if(rev)swap(a,b);
            V from=sea.ports[a].road;
            auto path=sea.plan(from,sea.ports[b].road);
            if(path.empty()||path.size()>4096)return 2;
            for(auto x:path){if(!sea.clear(from,x,keel-.01))return 3;from=x;}
            uint32_t header[]={unsigned(a),unsigned(b),unsigned(path.size())};
            out.write((char*)header,sizeof(header));
            out.write((char*)path.data(),path.size()*sizeof(V));count++;
        }
    }
    out.close();return !out||count!=336;
}
