    // Add roof-level volumes once on upload. Footprints, berths and the
    // surveyed town rim stay as supplied. A single stream feeds the colour,
    // reflected skyline and sun projection passes.
    array<unsigned,CHART_SITES> skylineCount{},highCount{};
    unsigned visibleParts(unsigned j)const{
        const auto &d=p.district[j];
        int id=coastSlots[j];
        // The horizon obscures at least 24 units before the last tier.
        if(d.x*d.x+d.y*d.y>=924.f*924.f)return highCount[id];
        return d.x*d.x+d.y*d.y>=395.f*395.f?skylineCount[id]:unsigned(plans[id].span.y);
    }
    void dressPorts(vector<Parcel>& data,const vector<unsigned char>& replaced){
        vector<Parcel> dressed;
        dressed.reserve(data.size()*3/2);
        for(unsigned id=0;id<plans.size();++id){
            Plan& site=plans[id];
            if(!site.span.y){skylineCount[id]=highCount[id]=0;continue;}      // 退回荒滩的城（海上读了更早的档）：上一回的数不清，后面照它排序会写出数组
            unsigned begin=unsigned(site.span.x),n=unsigned(site.span.y);
            site.span.x=float(dressed.size());
            bool post=site.extent.w>.5f;
            bool north=id<=10||id==90;
            bool kasbah=(id>=25&&id<=28)||id==92;
            bool gulf=(id>=37&&id<=41)||id==76;
            bool east=(id>=54&&id<=60)||id==85||id==89||id==94||id==95;
            bool delta=(id>=46&&id<=53)||(id>=80&&id<=84)||id==93;
            unsigned tradition=post?7:north?1:kasbah?2:east?3:gulf?4:delta?5:6;
            unsigned lifted=0;
            for(unsigned j=0;j<n;j++){
                if(replaced[begin+j])continue;
                Parcel b=data[begin+j];unsigned kind=b.palette.w%16;
                unsigned seed=b.palette.z&0xffffffu;
                float a=float(seed%1021)/1021.f;
                float w=b.size.z,d=b.size.w,top=b.body.x+b.body.y;
                b.palette.z=seed+(tradition<<24);
                if(post && !(b.palette.w&0x40000u))throw runtime_error("missing anchorage profile");
                if(b.palette.w&0x40000u){
                    // Three high bits identify hand-authored masonry. Keep
                    // the region and the original facade seed independent.
                    b.palette.z|=((b.palette.w>>25)&7u)<<27;
                    if(id==54 && kind==3 && fabsf(d-5.4f)<.01f){
                        b.palette.w=(b.palette.w&~15u)|(15u<<8)|(seed%2?1u:3u);
                        b.body.y+=.24f;
                        b.palette.x=0xefe3cf;
                    }
                    if(b.palette.w&0x80000u)b.palette.z|=0x40000000u;
                    // Split only the dominant domes and the seven octagonal
                    // masonry stages into two 54-vertex half shells.
                    if(kind==6 && w>=9.f && (id==18 || id==22)){
                        // Four quarters, three gores each. All quarters have
                        // the same bounds and therefore the same LOD lifetime.
                        b.palette.w=(b.palette.w&~0x40000u)|0xA00000u;
                        for(unsigned q=0;q<4;q++){
                            Parcel part=b;
                            part.palette.w|=(q&1u)<<22|(q>>1)<<24;
                            dressed.push_back(part);
                        }
                        continue;
                    }
                    if((kind==6 && w>6.3f) || (id==54 && kind==10)){
                        b.palette.w|=0x200000u;
                        b.palette.w&=~0x40000u;
                        dressed.push_back(b);b.palette.w|=0x400000u;
                    }
                    // Hand-composed volumes already contain a style and level.
                    // Keep their base flags.
                    b.palette.w&=~0x40000u;
                    dressed.push_back(b);continue;
                }
                auto add=[&](float x,float z,float width,float depth,float foot,float h,float roof,unsigned shape,unsigned wall,unsigned tile,unsigned levels,bool tower=false){
                    float c=cosf(b.body.w),s=sinf(b.body.w);
                    Parcel v={{b.size.x+c*x-s*z,b.size.y+s*x+c*z,width,depth},
                           {foot,h,roof,b.body.w},
                           {wall,tile,b.palette.z,(shape+16*levels)|0x10000u|(tower?0x20000u:0u)}};
                    dressed.push_back(v);
                };
                if(kind==4){
                    // 突堤四角的系缆桩。货和人由 streets.py 的 quayside 摆
                    dressed.push_back(b);
                    if(d>5.8f){
                        for(int k:{-1,1}){
                            add(k*w*.39,-d*.39,.39,.43,top-.04,.97,.09,12,0x493629,0x826746,0);
                            add(k*w*.39,d*.14,.39,.43,top-.04,.91,.09,12,0x584333,0x846649,0);
                        }
                    }
                    continue;
                }
                bool hall=east && kind==3 && ((fabsf(w-8.1f)<.016f && fabsf(d-5.3f)<.016f)||(fabsf(w-13.f)<.01f && fabsf(d-9.f)<.01f));
                if(id==18 && kind==5){
                    b.size.zw*=.855f;w=b.size.z;d=b.size.w;
                    b.body.y=28.f;b.body.z=.24f;b.palette.w=7+4*16+0x20000;
                    b.palette.x=0x9d5036;
                    float ledge=b.body.x+28.f;
                    add(0,0,w*1.08,d*1.08,ledge-.61,.64,.12,12,0xcdbb9c,0xaba188,0,true);
                    add(0,0,w*1.02,d*1.02,ledge,4.16,.19,11,0xefe2cb,0xbaab93,1,true);
                    add(0,0,w*1.12,d*1.12,ledge+4.12,.53,.14,12,0xe9dfc5,0xc3ad8f,0,true);
                    add(0,0,w*.94,d*.94,ledge+4.73,1.62,7.24,5,0xa06844,0x43766b,1,true);
                    add(0,0,.48,.48,ledge+13.31,.68,.61,5,0xc28d3c,0xf1c566,1,true);
                    dressed.push_back(b);continue;
                }
                if(east && kind==3 && fabsf(w-8.1f)<.016f && fabsf(d-5.3f)<.016f && b.body.x>7.){
                    // Keep the original hall as the plinth. Give the main
                    // district one ascending sequence of overhanging eaves.
                    // Osaka's keep burned in 1665. Retain the lower tiled
                    // compounds and gates on the stone platform.
                    if(lifted++==0 && id==54){
                        unsigned tiers=7;
                        float z=b.body.x-.27f;
                        for(unsigned k=0;k<tiers;k++){
                            float r=(id==54?6.06f:5.84f)-.38f*k;
                            add(0,0,r,r,z,2.45,1.42,10,0xc2a582,0x373c40,1,true);
                            z+=id==54?3.14f:3.29f;
                        }
                        add(0,0,1.36,1.36,z-.18,.79,3.68,5,0x866134,0x514232,1,true);
                        continue;
                    }
                    if(id==56 && lifted==1){
                        b.body.z=.15f;b.palette.x=0xe1c38d;b.palette.w=16+0;
                        add(0,0,3.32,3.32,b.body.x+b.body.y,3.35,1.11,11,0xf1dfb8,0xb56b43,1,true);
                        add(0,0,2.36,2.36,b.body.x+b.body.y+4.09,0,1.67,6,0xa86541,0xb86546,0,true);
                    }else{b.body.z*=1.20f;b.palette.x=0x985739;b.palette.y=0x343839;}
                }
                if(kasbah && (kind==7 || (kind==9 && w<5.5))){
                    float extension=id==27?6.8f:4.7f;
                    b.palette.w|=0x20000;
                    if(kind==7 && b.body.y>8.){
                        b.body.y+=extension;
                        add(0,0,1.08*w,1.08*d,b.body.x+b.body.y-3.18,.43,.07,12,0xb5966e,0x56766b,0,true);
                    }else b.body.x+=extension;
                }
                if(kasbah && kind==7 && b.body.y<8.){
                    b.body.y+=1.2f;
                    float top2=b.body.x+b.body.y;
                    add(0,0,w*.81,d*.81,top2-.07,.37,w*.49,6,0xd1b592,0xbca078,0,true);
                    add(0,0,.24,.24,top2+w*.39,.7,.76,5,0x9d8355,0x805038,0,true);
                }
                if(kasbah && kind==6 && w>5.5){
                    b.palette.w|=0x20000;
                    add(0,0,w*.92,d*.92,b.body.x-.16,1.06,.08,12,0xd8c79e,0x9a784e,0,true);
                    b.body.x+=.94;
                    b.body.z*=1.18f;
                    add(0,0,.36,.36,b.body.x+b.body.z-.35,.74,.98,5,0xbf9154,0x926437,0,true);
                }
                if(kasbah && kind==9 && w>6.f){
                    int steps=max(3,int(w/2.33));
                    for(int k=0;k<steps;k++)
                        add(w*((k+.5)/steps-.5),-.43*d,.48*w/steps,1.04,top+b.body.z-.13,.93,.04,12,b.palette.x,b.palette.y,0);
                }
                if(kasbah && kind==9 && w>7.6f && b.body.y>8.6f){
                    // Keep a few square turrets above the curtain wall.
                    add(0,0,w*.81,d*.84,top+.05,2.84,.19,9,0xc0a17d,0xa68b68,1,true);
                }
                if(east&&kind==3){
                    if(hall && w<12. && b.body.y>6.2 && b.body.z<2.6){
                        b.body.y*=.71f;
                        b.palette.w=3+16*2;
                    }
                    b.body.z*=.93f+.16f*a;
                    b.palette.x=(seed%3==0?0xdeccb2:seed%3==1?0xcdb793:0xdbcdb4);
                    if(w>8.8 && a>.44 && b.body.y<6.3){
                        // Shallow overhanging tile drip above the shopfront.
                        add(0,-d*.504,w*.93,.96,b.body.x+b.body.y*.54,.13,.32,0,0x66432b,0x47443d,0);
                    }
                    if(seed%7==0)b.palette.y=0x414548;
                    if(id!=54 && seed%11==0)b.palette.x=0xBDA17D;
                }
                if(delta && kind==3 && b.body.x>7.f && w>7.9f && lifted++==0){
                    if(id==47 || id==50 || id==49){
                        // Plastered merchant / civic frontage over the river.
                        b.palette.x=id==47?0xd1b18b:0xcdbc9c;
                        b.palette.w=16*2+256*(id==50?14:19);
                        b.palette.y=0x894532;b.body.y=5.76f;
                        add(0,0,.46*w,.54*d,b.body.x+7.55,2.8,1.03,11,0xd1ba9b,0x635248,1,true);
                        add(0,0,.31*w,.37*d,b.body.x+11.04,.44,2.68,5,0xc7af8d,0x544d48,1,true);
                    }else if(id==48 || id==80 || id==83){
                        for(int k=0;k<2;k++){
                            float r=1.f-.34f*k;
                            add(0,0,.67*w*r,.82*d*r,top+1.63+2.44*k,1.14,2.03,10,0x8f6545,0x584635,1,true);
                        }
                    }
                }
                if(tradition==6 && kind==5){
                    b.body.y*=1.24f;
                    b.body.z*=1.13f;
                    b.palette.w|=0x20000;
                    add(0,0,w*1.13,d*1.13,b.body.x+b.body.y-.64,.52,.17,12,0xbf9765,0x965034,0,true);
                }
                if(gulf && kind==5){
                    b.body.z=.44f;
                    add(0,0,w*.93,d*.93,top+.08,3.9,.29,11,0xc69d66,0x987352,1,true);
                }
                dressed.push_back(b);
            }
            // Stable partition once. Suppress only the additional detailing,
            // never a supporting volume below a landmark.
            auto head=dressed.begin()+unsigned(site.span.x);
            auto end=stable_partition(head,dressed.end(),[](const Parcel& part){
                return (part.palette.w&0x30000u)!=0x10000u;
            });
            skylineCount[id]=unsigned(end-head);
            auto high=stable_partition(head,end,[](const Parcel& part){
                return part.body.x+part.body.y+part.body.z>21.f;
            });
            highCount[id]=unsigned(high-head);
            site.span.y=float(dressed.size()-size_t(site.span.x));
            if(site.span.y>1024)throw runtime_error("regional skyline instance budget");
        }
        bakeStreetLight(dressed);
        data.swap(dressed);
    }
