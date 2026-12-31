    // Both shores keep an independent rigid transform in a narrow strait.
    // Only the near one needs wake coupling, pier lamps and a sun map.
    bool cityTransform(int index,bool second){
        using namespace passage;
        auto& port=nav.sea.ports[nav.sea.pilot[index]];
        V offset=rel(port.road,nav.pos),v=port.local(nav.pos);
        double dist=offset.len();
        if(dist>=940. || v.y>=350.)return false;
        double angle=delta(nav.view,port.phi);
        float u=cos(angle),w=sin(angle),z=p.scale/.699f;
        float x=float(v.x)-(u*p.focus.x+w*p.focus.y)/z;
        float y=float(v.y)-(-w*p.focus.x+u*p.focus.y)/z;
        if(second){
            // Reject the complete 3-D district before switching bindings.
            float along=-u*x-w*(270-y),ahead=-w*x+u*(270-y);
            if(ahead< -367 || fabsf(along)>(slope()+.054f)*ahead+520.f)return false;
        }
        p.portTurn={u,w};
        p.chart={x,y,z,second?4.f:2.f+.9f*(1-settled)};             // 4：对岸那座，影子图不是它的；2 到 2.9：刚轮到它，影子还在显出来
        p.cityVisible=float((1.-smooth(515.,940.,dist))*(1.-smooth(167.,350.,v.y)))*smoothstep104(risen[index]);
        if(p.cityVisible<=.001f){p.chart.w=0;return false;}
        return true;
    }
    void drawOpposite(id<MTLRenderCommandEncoder> r){
        if(!spare||standby<0)return;
        auto bank=p.chart;auto facing=p.portTurn;
        float amount=p.cityVisible;
        if(cityTransform(standby,true)){
            // Only the immutable masonry and foliage meshes. Never sample
            // uninitialised animated poses from a prefetched bundle.
            [r setDepthStencilState:ztest];
            [r setVertexBytes:&p length:sizeof(p) atIndex:0];
            [r setFragmentBytes:&p length:sizeof(p) atIndex:0];
            [r setVertexBuffer:spare->landMesh offset:0 atIndex:1];
            [r setFragmentTexture:light atIndex:0];[r setFragmentTexture:noise atIndex:1];
            [r setFragmentTexture:skytex atIndex:2];[r setFragmentTexture:strata atIndex:3];
            [r setFragmentTexture:needles atIndex:4];[r setFragmentTexture:spare->relief atIndex:5];
            [r setFragmentTexture:spare->localLight atIndex:6];[r setFragmentTexture:sunDepth atIndex:7];
            [r setFragmentTexture:spare->paving atIndex:8];
            if(still9!=2)drawWard(r,standby);[r setVertexBuffer:spare->landMesh offset:0 atIndex:1];
            drawGround(r,spare->patches,spare->commonPatches,spare->landIndices);
            drawGrove(r,spare->treePatches,spare->leafIndices);
        }
        p.chart=bank;p.portTurn=facing;p.cityVisible=amount;
    }
