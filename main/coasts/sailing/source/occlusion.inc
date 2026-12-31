    // Static access to skylight in the four facade directions. Only the
    // original opaque masses (including landmarks) can block light. Ignore
    // secondary LOD trim, ships, and anything too small for this grid.
    void bakeStreetLight(vector<Parcel>& data){
        constexpr int W=544,H=288;
        vector<float> canopy(W*H);
        for(unsigned site=0;site<plans.size();site++){
            const Plan& plan=plans[site];
            unsigned j=unsigned(plan.span.x),end=j+unsigned(plan.span.y);
            if(end==j)continue;
            fill(canopy.begin(),canopy.end(),-20.f);
            const auto solid=[](const Parcel& b){
                return (b.palette.w&15u)!=4u && (b.palette.w&0x30000u)!=0x10000u &&
                       b.size.z>=1.45f && b.size.w>=1.45f && b.body.y+b.body.z>=1.2f;
            };
            for(unsigned i=j;i<end;i++){
                const Parcel& b=data[i];
                if(!solid(b))continue;
                float u=b.size.x+W/2,v=b.size.y+12,hw=.5f*b.size.z,hd=.5f*b.size.w;
                float c=cosf(b.body.w),s=sinf(b.body.w);
                float dx=fabsf(c)*hw+fabsf(s)*hd,dz=fabsf(s)*hw+fabsf(c)*hd;
                int l=max(0,int(u-dx)),r=min(W-1,int(u+dx)),top=max(0,int(v-dz)),bottom=min(H-1,int(v+dz));
                float h=b.body.x+b.body.y+.51f*b.body.z;
                for(int z=top;z<=bottom;z++)for(int x=l;x<=r;x++){
                    float a=x+.5f-u,t=z+.5f-v;
                    if(fabsf(a*c+t*s)>hw || fabsf(t*c-a*s)>hd)continue;
                    float& cell=canopy[z*W+x];cell=max(cell,h);
                }
            }
            for(unsigned i=j;i<end;i++){
                Parcel& b=data[i];
                // A dome or lantern shades its neighbours, but has no
                // vertical facade of its own to receive the paired samples.
                unsigned kind=b.palette.w&15u;
                if(!solid(b) || kind==6u || kind==13u)continue;
                float u=b.size.x+W/2,v=b.size.y+12;
                float c=cosf(b.body.w),s=sinf(b.body.w);
                unsigned shade=0;
                for(unsigned side=0;side<4;side++){
                    float nx=side==0?s:side==1?c:side==2?-s:-c;
                    float nz=side==0?-c:side==1?s:side==2?c:-s;
                    float run=(side&1u)?b.size.w:b.size.z;
                    float radius=.5f*((side&1u)?b.size.z:b.size.w);
                    float low=0,high=0;
                    for(int probe=-1;probe<=1;probe++){
                        float offset=run*float(probe)*.34f;
                        float x=u+nx*radius-nz*offset,z=v+nz*radius+nx*offset;
                        float a=0,d=0;
                        for(float r:{1.45f,3.16f,6.1f,10.85f,16.2f}){
                            int X=int(x+r*nx),Z=int(z+r*nz);
                            if(unsigned(X)>=W||unsigned(Z)>=H)break;
                            float h=canopy[Z*W+X]-b.body.x;
                            a=max(a,(h-1.f)/r);d=max(d,(h-b.body.y-.28f)/r);
                        }
                        low+=a/(a+1.25f);high+=d/(d+1.25f);
                    }
                    // Two bits per facade at the base and at eave height.
                    unsigned bottom=min(3u,unsigned(low+.54f)),eave=min(3u,unsigned(high+.53f));
                    shade|=(bottom|(eave<<2))<<(4*side);
                }
                if(kind==14u){
                    unsigned low=0,high=0;
                    for(unsigned face=0;face<4;face++){
                        low+=(shade>>(4*face))&3u;
                        high+=(shade>>(4*face+2))&3u;
                    }
                    shade=(((low+2u)/4u)|(((high+2u)/4u)<<2))*0x1111u;
                }
                // RGB only uses the low 24 bits of the two swatches. No
                // new buffer, extra vertex, or fragment texture fetch.
                b.palette.x=(b.palette.x&0xffffffu)|(shade<<24);
                b.palette.y=(b.palette.y&0xffffffu)|((shade>>8)<<24);
            }
        }
    }
