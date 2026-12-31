    // Moving traffic floats on the same water as the ships of the player. Keep
    // the visual fleet separate from the navigator and the ship roster.
    struct PassageFleet {
        Params water;
        unsigned n=0;
        unsigned previous[4]{};
        unsigned group[4]{},row[4]{};
        float yawRate[4]{},speed[4]{};
    } passageFleet;
    Buf merchantBodies,merchantLoad;
    void initMerchantWater(){
        merchantBodies=[dev newBufferWithLength:4*256 options:MTLResourceStorageModePrivate];
        merchantLoad=[dev newBufferWithLength:20*16 options:MTLResourceStorageModePrivate];
    }
    void bindHarbour(id<MTLComputeCommandEncoder> e){
        outerReflection=0;
        auto &fleet=passageFleet;
        fleet.n=0;for(auto &t:tracks87)t.node[0].z=0;
        struct Candidate {float d2;unsigned group,row,kind,service;};
        array<Candidate,160> candidates;
        unsigned n=0;
        lookOut();
        for(unsigned j=0;j<harbourCount;j++){
            prepareTraffic(j);
            auto &view=fleets[j];if(!view.n)continue;auto d=harbours[j].at;
            // Only what goes under sail pushes the sea about. A boat under oars rides it and leaves nothing behind.
            for(unsigned k=0;k<rigCount;k++)if(!rigs[k].oars)for(unsigned i=view.prefix[3*k];i<view.prefix[3*k+3];i++){
                auto &a=view.poses[i];
                if(a.track.z<=0.f || a.shape.x<.02f)continue;
                auto u=a.anchor.xy;
                float X=d.x+d.z*u.x+d.w*u.y,Z=d.y+d.w*u.x-d.z*u.y;
const unsigned service=unsigned(a.track.x)/samplesPerCall+1;
                // One already in hand is kept until another is clearly nearer.
                const bool kept=std::find(fleet.previous,fleet.previous+4,service)!=fleet.previous+4;
                if(n<candidates.size())candidates[n++]={(X*X+Z*Z)*(kept?.7f:1.f),j,i,k,service};
            }
        }
        // Keep the nearest four. Each stays in the place it had, so that her
        // motion on the water carries on when others come nearer.
        if(n>4)std::partial_sort(candidates.begin(),candidates.begin()+4,candidates.begin()+n,[](auto a,auto b){return a.d2<b.d2;});
        fleet.n=min(n,4u);
        if(duel)fleet.n=0;
        const unsigned base=wets104();fleet.n=min(fleet.n,mates97-base);
        for(unsigned i=0;i<fleet.n;i++)for(unsigned was;(was=unsigned(std::find(fleet.previous,fleet.previous+fleet.n,candidates[i].service)-fleet.previous))<fleet.n&&was!=i&&candidates[was].service!=fleet.previous[was];)
            std::swap(candidates[i],candidates[was]);
        if(!fleet.n){for(auto &i:fleet.previous)i=0;return;}
        auto& sea=fleet.water;sea=p;
        sea.link45.y=sea.wing.w=float(base+fleet.n);sea.escortHulls=base?p.escortHulls:0;
        const float invUnit=p.chart.z/p.scale;
        for(unsigned i=0;i<fleet.n;i++){
            auto [range,j,row,k,mark]=candidates[i];
            auto& a=fleets[j].poses[row];auto d=harbours[j].at;
            fleet.group[i]=j;fleet.row[i]=row;
            unsigned slot=unsigned(rigs[k].wake);
            float c=d.z*p.world.z+d.w*p.world.w,s=d.w*p.world.z-d.z*p.world.w;
            simd_float2 origin={d.x*p.world.z+d.y*p.world.w,d.x*p.world.w-d.y*p.world.z};
            auto turn=[=](simd_float2 v){return simd_float2{c*v.x+s*v.y,c*v.y-s*v.x};};
            auto here=(origin+turn(a.anchor.xy))*invUnit;
            auto axis=turn(a.axis.xy);
            float ratio=max(.08f,a.shape.x*invUnit/16.f);
            sea.escorts[base+i]={here.x,here.y,axis.x,axis.y};
            sea.vesselSize[base+i]=ratio;
            sea.escortHulls|=uint64_t(slot)<<(6*(base+i));
            const unsigned id=unsigned(a.track.x)/samplesPerCall+1;
            auto lo=here,hi=here;
            // Read the way she really came, including the stopped interval.
            const float age=.22f;
            auto now=sailedPoint(id,0),then=sailedPoint(id,age);
            fleet.speed[i]=min(19.f,max(.0f,simd_length(now.zw)-1.f)*invUnit/ratio);
            auto f=turn(then.zw/max(.0001f,simd_length(then.zw)));
            fleet.yawRate[i]=atan2f(f.x*axis.y-f.y*axis.x,simd_dot(f,axis))/age;
            a.anim.z=float(i+1);
            // The same route further back, for the wake she has laid.
            auto &trace=tracks87[i];lo=hi=here;float sailed=0,most=0;auto last=here;
            // First the water ahead of her, along the way she points. A track
            // she has hardly moved on has no direction of its own.
            auto bow=here+axis*(24.f*ratio);lo=simd_min(lo,bow);hi=simd_max(hi,bow);
            for(int m=1;m<12;m++){
                float age=(.42f+.07f*(m-1))*(m-1);
                auto r=sailedPoint(id,age);
                auto at=(origin+turn(r.xy))*invUnit;
                float speed=min(19.f*ratio,max(0.f,simd_length(r.zw)-1.f)*invUnit)/sqrtf(ratio)/cruise87;
                const float before=sailed;auto from=last;
                sailed+=simd_length(at-last)/ratio;last=at;
                // Water left behind long ago has settled, however near she still lies.
                float late=max(0.f,age-1.3f*sailed*sqrtf(ratio)/cruise87);
                float left=min(1.25f,speed*speed)*expf(-.35f*late);
                // The print is 84 of her units long and 36 to a side. A track
                // short of that runs on a little at her pace then, and fades.
                if(m==11&&sailed<86.f&&sailed>before){
                    float more=min(86.f-sailed,6.f*(sailed-before));
                    at+=(at-from)*(more/(sailed-before));sailed+=more;
                    left*=simd_smoothstep(50.f,86.f,sailed);
                }
                trace.node[m]={at.x,at.y,sailed,left};
                if(before>84.f)continue;
                lo=simd_min(lo,at);hi=simd_max(hi,at);most=max(most,trace.node[m].w);
            }
            trace.node[0]={bow.x,bow.y,most<.01f?0.f:ratio,trace.node[1].w};
            float reach=36.f*ratio;
            trace.box={lo.x-reach,lo.y-reach,hi.x+reach,hi.y+reach};
            if(trafficLog && p.frame>=45)fprintf(stderr,"KEEL %u %d %u %u %u %.4f %.4f %.4f %.4f\n",
               p.frame,harbours[j].site,unsigned(a.track.x)/512+1,i,slot,here.x,here.y,ratio,
               fleet.speed[i]);
        }
        [e setTexture:dis atIndex:0];[e setTexture:seen86 atIndex:6];
        [e setBuffer:merchantLoad offset:0 atIndex:6];
        for(unsigned i=0;i<fleet.n;i++){
            auto &a=fleets[fleet.group[i]].poses[fleet.row[i]];
            unsigned service=unsigned(a.track.x)/512+1;
            Params v=sea;
            auto actor=sea.escorts[base+i];
            float ratio=sea.vesselSize[base+i];
            v.wing={actor.x,actor.y,ratio,1};
            v.link45.x=float(base+i+1);
            v.hull=(sea.escortHulls>>(6*(base+i)))&63;
            v.yaw=atan2f(actor.w,actor.z);
            v.speed=fleet.speed[i];v.rudder=fleet.yawRate[i];
            v.scale=p.scale*ratio;
            v.load=.60f;v.stow={0,0,1.25f*ratio,.45f};
            v.move=actor.zw*(v.speed*p.dt/.82f);
            v.fill={};v.run15={};v.surge={};
            v.focus=p.focus+actor.xy*p.scale;
            v.distance=v.focus.y;
            // Rebase the spectral origin too. Moving the camera focus
            // alone makes every NPC sample the waves under the flagship.
            simd_float2 delta={(actor.x*p.world.z+actor.y*p.world.w)/invUnit,
                               (actor.y*p.world.z-actor.x*p.world.w)/invUnit};
            for(auto &band:v.waveBase)band.xy+=delta*band.zw;
            if(fleet.previous[i]!=service)v.frame=0;
            fleet.previous[i]=service;
            [e setBytes:&v length:sizeof(v) atIndex:0];
            [e setBuffer:merchantBodies offset:i*256 atIndex:1];
            [e setComputePipelineState:escortPS];
            [e dispatchThreads:MTLSizeMake(32,1,1) threadsPerThreadgroup:MTLSizeMake(32,1,1)];
        }
        for(unsigned i=fleet.n;i<4;i++)fleet.previous[i]=0;
        [e setBytes:&p length:sizeof(p) atIndex:0];
    }
    static simd_float4 servicePoint(const simd_float4* frames,float tick){
        float whole=floorf(tick);
        unsigned i=unsigned(int(whole))&511u;
        auto a=frames[i],b=frames[(i+1)&511u];
        return a+(b-a)*(tick-whole);
    }
