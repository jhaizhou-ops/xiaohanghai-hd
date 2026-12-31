    // 会长大的城：荒滩 0、工地 1、小镇 2、成城 3，备料在 growth.py。
    // 各张表在正本（CHART_SITES 处）后面接着放每一档的条目，这里把眼前这一档抄到那座城自己的位置，别的档不进显存。
    // 出海时整片海面新造，造之前先问账本；船在海上时档位变了（剧情开港、内核后起来），就地重铺一遍（frontage.inc 的 layTowns）。
    struct Grown {int city,stage;};
    vector<Grown> grown;                                    // 第 CHART_SITES+k 条是哪座城的哪一档
    static constexpr int ripe=2500,young=1000;              // 2500 是原版城里换第二张底图的线，发展度和武装度都要过
    static int stageFor(bool open,int dev,int arms){return !open?0:dev>ripe&&arms>ripe?3:dev>young?2:1;}
    // 97 座城眼下各在第几档，账本说了算（ledger.inc 的 towns103）；不会长的城也记着，0 就是没开港
    array<unsigned char,97> stages=[]{array<unsigned char,97> a;a.fill(3);return a;}();
    int stageOf(int city)const{return city>=0&&city<97?stages[city]:3;}
    // 只给测试用：GROWN=89=1,87=0 把这几座钉在这一档，不听账本的
    static void pinned(array<unsigned char,97>& a){if(auto e=getenv("GROWN"))for(;*e;){char *n;long c=strtol(e,&n,10);if(*n!='=')break;long s=strtol(n+1,&n,10);if(c>=0&&c<97&&s>=0&&s<4)a[c]=(unsigned char)s;e=*n?n+1:n;}}
    bool grows(int city)const{for(auto &g:grown)if(g.city==city)return true;return false;}
    // 没开港的城海上当它不存在；会长的城例外，画着荒滩，可一样靠不了岸、海图上没有
    bool absent(int city)const{return nav.shut[city]&&!grows(city);}
    size_t entries()const{return CHART_SITES+grown.size();}
    void readGrown(){
        ifstream f("assets/district-grown.bin",ios::binary|ios::ate);const size_t n=f?size_t(f.tellg())/4:0;vector<unsigned> a(n);f.seekg(0);f.read((char*)a.data(),n*4);
        grown.clear();for(auto v:a)grown.push_back({int(v>>2),int(v&3)});
    }
    // 这座城现在用第几条；不会长的城就是它自己
    int look(int city)const{for(size_t k=0;k<grown.size();k++)if(grown[k].city==city&&grown[k].stage==stageOf(city))return CHART_SITES+int(k);return city;}
    // 一张表：每座城 each 格，后面跟着各档的。抄好以后只留正本
    template<class T>vector<T> grownTable(const char *name,size_t each=1){
        auto all=passage::readTable<T>(name,entries()*each);
        for(int c=0;c<CHART_SITES;c++)if(const int k=look(c);k!=c)copy_n(all.begin()+k*each,each,all.begin()+c*each);
        all.resize(CHART_SITES*each);return all;
    }
    // 地面贴图：一档一层，压缩好的，在显卡里抄一层。成城也另存了一层，升上去能抄回来
    void layLanes(){
        shelf_changed(laneAtlas);auto cb=[uploads commandBuffer];auto b=[cb blitCommandEncoder];
        for(int c=0;c<CHART_SITES;c++)if(const int k=look(c);k!=c)[b copyFromTexture:laneAtlas sourceSlice:k sourceLevel:0 toTexture:laneAtlas destinationSlice:c destinationLevel:0 sliceCount:1 levelCount:laneAtlas.mipmapLevelCount];
        [b endEncoding];[cb commit];
    }
