    // Sort inside each existing distance tier. Split neither a shadow pass
    // nor adjacent visible runs into one command per neighbourhood.
    struct Section {unsigned first,n;float x,z,rx,rz;};
    using Sections=vector<Section>;
    array<Sections,CHART_SITES> blockSectors;
    template<class Item,class Bounds>
    void groupSections(Sections& cells,Item* data,unsigned begin,unsigned end,Bounds box){
        auto key=[&](const Item& a){
            auto v=box(a);
            int x=int(floorf((v.x+256)/49)),z=int(floorf(v.y/64));
            return x*16+z;
        };
        stable_sort(data+begin,data+end,[&](const Item& a,const Item& b){return key(a)<key(b);});
        for(unsigned i=begin;i<end;){
            unsigned k=i;
            auto code=key(data[i]);float l=1e5f,r=-1e5f,b=1e5f,t=-1e5f;
            while(i<end && key(data[i])==code){
                auto v=box(data[i++]);
                l=min(l,v.x-v.z);r=max(r,v.x+v.z);
                b=min(b,v.y-v.w);t=max(t,v.y+v.w);
            }
            cells.push_back({k,i-k,.5f*(l+r),.5f*(b+t),.5f*(r-l),.5f*(t-b)});
        }
    }
    void groupFrontage(vector<Parcel>& blocks){
        for(unsigned id=0;id<plans.size();++id){
            blockSectors[id].clear();                       // 城长大、换档会重摆，上一回分的块不清就越攒越多，一片房子画好几遍
            auto span=plans[id].span;
            if(!span.y||!extensions[id].x)continue;
            auto box=[](const Parcel& v){
                // Includes projecting eaves (1.48x), rotations and cap lips.
                float radius=.76f*hypotf(v.size.z,v.size.w)+.3f;
                return simd_float4{v.size.x,v.size.y,radius,radius};
            };
            unsigned first=0;
            for(unsigned m:{highCount[id],skylineCount[id],unsigned(span.y)}){
                groupSections(blockSectors[id],blocks.data()+unsigned(span.x),first,m,box);
                first=m;
            }
        }
    }
    void drawSections(id<MTLRenderCommandEncoder> r, unsigned j,const Sections& cells,
                          Buf buf,unsigned base,unsigned count,unsigned vertices){
        if(!count)return;
        auto renderRange=[&](unsigned k,unsigned n){
            [r setVertexBuffer:buf offset:(base+k)*48 atIndex:1];
            [r drawPrimitives:MTLPrimitiveTypeTriangle vertexStart:0 vertexCount:vertices instanceCount:n];
        };
        if(cells.empty()){renderRange(0,count);return;}
        auto d=p.district[j];
        // Change basis once per pass. projectHull() reflects only vertical
        // position, so colour and mirror share horizontal clipping planes.
        float x=d.x*p.world.z+d.y*p.world.w+p.focus.x/p.chart.z;
        float z=d.x*p.world.w-d.y*p.world.z+p.focus.y/p.chart.z;
        float c=d.z*p.world.z+d.w*p.world.w,s=d.w*p.world.z-d.z*p.world.w;
        float tangent=slope()+.012f;
        float leftX=fabsf(c+tangent*s),leftZ=fabsf(s-tangent*c);
        float rightX=fabsf(c-tangent*s),rightZ=fabsf(s+tangent*c);
        unsigned lo=0,len=0;
        for(const auto& a:cells){
            if(a.first>=count)break;
            float side=x+c*a.x+s*a.z;
            float reach=tangent*(z-s*a.x+c*a.z)+1.5f;
            if(side-reach>leftX*a.rx+leftZ*a.rz || -side-reach>rightX*a.rx+rightZ*a.rz)continue;
            if(len && lo+len!=a.first){renderRange(lo,len);len=0;}
            if(!len)lo=a.first;
            len+=a.n;
        }
        if(len)renderRange(lo,len);
    }
