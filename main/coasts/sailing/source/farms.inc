    // 野地里的农庄（farms.py 摆，farms.metal.inc 选址，farmdraw.metal.inc 画）。样式照最近的港，用 ports1700.tsv 里写定的主样式（farmStyles）。
    struct FarmKind {Buf rows,corners;unsigned from[3][3]{},many[3][3]{};};         // 版本 ×（近、远、影子）：角点从第几个起、几个
    map<int,FarmKind> farmKinds97;Buf farmyard;CS emptyFarms;PS farmPS,farmMark;
    static constexpr unsigned farmCalls=27,farmMost=256,farmList=(farmCalls*5+25)*4,farmLots=farmList+farmCalls*farmMost*4;
    static_assert(farmLots%16==0);
    struct FarmPort {simd_float4 at;int style;};array<int,3> farmNow{0,0,0};
    void initFarms(){
        farmyard=[dev newBufferWithLength:farmLots+farmMost*32 options:MTLResourceStorageModePrivate];
        emptyFarms=compute(@"emptyFarms");farmPS=render(@"farmV",@"homeF");farmMark=stampPipeline(@"farmStamp");
    }
    const FarmKind& farmKind(int style){
        auto found=farmKinds97.find(style);if(found!=farmKinds97.end())return found->second;
        auto &k=farmKinds97[style];vector<Parcel> rows;vector<uint32_t> list;
        for(int v=0;v<farmKinds;v++){
            const auto &h=farmHeads[style*farmKinds+v];const unsigned base=unsigned(rows.size());
            for(int i=0;i<h[1];i++){const auto &q=farmRows[h[0]+i];rows.push_back({{q.x,q.z,q.w,q.d},{0,q.H,q.rise,q.turn},{q.wall,q.roof,q.look,q.style}});}
            for(int way=0;way<3;way++){                             // 近看房子带檐脊，远看和投影子只要正房、仓房的大形
                k.from[v][way]=unsigned(list.size());
                for(int i=0;i<h[1];i++){const int rank=farmRows[h[0]+i].rank;if(way&&rank>1)continue;const auto m=modules[rows[base+i].palette.z>>22];const unsigned n=way==0&&rank<2?m.z:m.y;
                    for(unsigned c=0;c<n;c++)list.push_back((base+i)<<18|(*corners)[m.x+c]);}
                k.many[v][way]=unsigned(list.size())-k.from[v][way];
            }
        }
        k.rows=[dev newBufferWithBytes:rows.data() length:rows.size()*sizeof(Parcel) options:MTLResourceStorageModeShared];
        k.corners=[dev newBufferWithBytes:list.data() length:list.size()*4 options:MTLResourceStorageModeShared];return k;
    }
    // near：先四处炮台，再四处名胜（人家的地盘），再最近的三座港。返回去的由 findGrove 读
    void scoutFarms(id<MTLComputeCommandEncoder> e,simd_float4 *marks,simd_float4 *ports){
        vector<pair<double,int>> list;const passage::V here{p.world.x,p.world.y};
        for(int k=0,n=0;k<MARKN&&n<4;k++){const auto d=passage::rel({MARKS[k].x*passage::cell,MARKS[k].y*passage::cell},here);const auto &m=sights[k].mesh;const float room=(m?m->wide*MARKS[k].big:150.f)+24;if(d.len()<400+room)marks[n++]={float(d.x),float(d.y),room,0};}
        for(int c=0;c<97;c++)list.push_back({passage::rel(nav.sea.ports[c].road,here).len(),c});
        sort(list.begin(),list.end());farmNow={0,0,0};array<unsigned,farmCalls*5> fresh{};
        for(int i=0;i<3&&i<int(list.size());i++){
            if(list[i].first>list[0].first+2*385)break;             // 再远的港轮不到眼前这片地
            const auto d=passage::rel(nav.sea.ports[list[i].second].road,here);ports[i]={float(d.x),float(d.y),1,0};farmNow[i]=farmStyles[list[i].second];
            const auto &k=farmKind(farmNow[i]);for(int v=0;v<farmKinds;v++)for(int way=0;way<3;way++){const int b=way<2?(i*3+v)*2+way:18+i*3+v;fresh[b*5]=k.many[v][way];fresh[b*5+2]=k.from[v][way];}
        }
        [e setComputePipelineState:emptyFarms];[e setBytes:fresh.data() length:sizeof fresh atIndex:0];[e setBuffer:farmyard offset:0 atIndex:1];
        [e dispatchThreads:MTLSizeMake(1,1,1) threadsPerThreadgroup:MTLSizeMake(1,1,1)];[e setBytes:&p length:sizeof(p) atIndex:0];[e setBuffer:stoneArgs offset:0 atIndex:1];      // 借用的两个口还回去
    }
    void drawFarms(id<MTLRenderCommandEncoder> r,bool shade){
        [r setRenderPipelineState:shade?farmMark:farmPS];if(!shade)bindHomes(r);
        [r setVertexBytes:&p length:sizeof(p) atIndex:0];[r setVertexBuffer:farmyard offset:0 atIndex:3];[r setVertexBuffer:kitPoints offset:0 atIndex:4];
        for(int i=0;i<3;i++)if(farmNow[i]){
            const auto &k=farmKind(farmNow[i]);[r setVertexBuffer:k.rows offset:0 atIndex:1];
            for(int b=shade?18+i*3:i*6;b<(shade?21+i*3:i*6+6);b++){[r setVertexBuffer:farmyard offset:farmList+b*farmMost*4 atIndex:2];
                [r drawIndexedPrimitives:MTLPrimitiveTypeTriangle indexType:MTLIndexTypeUInt32 indexBuffer:k.corners indexBufferOffset:0 indirectBuffer:farmyard indirectBufferOffset:b*20];}
        }
    }
