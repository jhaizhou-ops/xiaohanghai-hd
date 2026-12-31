    // Sample the actual built footprint once. Each of 25 cross sections
    // stores the inland extent and the amount of quay at the waterline.
    // Keep both interpolation endpoints outside every roof's projection.
    using Rim=array<simd_uchar2,25>;
    vector<Rim> rims;
    // 画出来的码头前沿：城的坐标里横着 u 处，离泊位多远开始是岸。导航用的岸线比它更靠外，中间那条看着是水
    float bank122(int id,float u)const{
        const auto &plan=plans[id];const auto wings=extensions[id];const float t=fabsf(u)-wings.x;
        if(wings.x<=0. || t<=0.)return plan.bank.z+plan.bank.w*u*u;
        return plan.bank.z+plan.bank.w*wings.x*wings.x+t*(u<0?wings.y:wings.z)+3.65f*sinf(.069f*t)*min(1.f,t/22.f);
    }
    void surveyRims(const vector<Parcel>& parts){
        rims.resize(plans.size());
        for(size_t id=0;id<plans.size();++id){
            const auto& plan=plans[id];
            float span=plan.extent.x,step=span/12;
            auto wings=extensions[id];
            const auto bankAt=[&](float u){return bank122(int(id),u);};
            if(!span)continue;
            for(unsigned a=0;a<25;a++){
                float x=step*(int(a)-12),rear=0,stone=0;
                for(unsigned j=plan.span.x;j<unsigned(plan.span.x+plan.span.y);j++){
                    const auto& b=parts[j];
                    float c=fabsf(cosf(b.body.w)),s=fabsf(sinf(b.body.w));
                    float rx=.5f*(c*b.size.z+s*b.size.w);
                    float gap=fabsf(x-b.size.x)-rx;
                    if((b.palette.w&15)==4){
                        stone=max(stone,float(1.-passage::smooth(-1.,4.,gap)));
                    }else if(gap<step+2){
                        float rz=.5f*(s*b.size.z+c*b.size.w);
                        float u=plan.bank.w<0?fabsf(b.size.x)+rx:max(0.f,fabsf(b.size.x)-rx);
                        float edge=b.size.y+rz-bankAt(u);
                        if(wings.x>0. && fabsf(b.size.x)+rx>wings.x){
                            float lo=bankAt(b.size.x-rx),hi=bankAt(b.size.x+rx);
                            edge=b.size.y+rz-min({lo,hi,bankAt(b.size.x),bankAt(wings.x)});
                        }
                        rear=max(rear,edge+3.f);
                    }
                }
                rims[id][a]={(unsigned char)ceilf(min(rear,plan.extent.y+5)),
                             (unsigned char)roundf(255.f*stone)};
            }
            // Spread out the shoulders of the terraces. A single rear
            // building must not carve a vertical notch into the ridge.
            auto& r=rims[id];
            int change=max(1,int(step*.72f));
            for(int a=1;a<25;a++)r[a].x=max(int(r[a].x),r[a-1].x-change);
            for(int a=23;a>=0;a--)r[a].x=max(int(r[a].x),r[a+1].x-change);
        }
    }
