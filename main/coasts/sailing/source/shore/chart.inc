// Static chart. Chart units are 0.699 per ship unit, independent of lens changes.
bool lisbon=getenv("PORT_SCENE")!=nullptr;
bool coast=!getenv("OFFSHORE");
float chartX=getenv("CHART_X")?atof(getenv("CHART_X")):0;
float chartZ=getenv("CHART_Z")?atof(getenv("CHART_Z")):0;
struct Patch {float offset,n,x0,y0,z0,x1,y1,z1;};
vector<Patch> rockTiles,lowTiles,patches,commonPatches,sunPatches,treePatches,mirrorPatches;
Tex sunDepth,tideLine[2];
CS runoff;
bool wetSeed=true;
PS groundCast,foliageCast;
float cachedX=0;
simd_float3 cachedSun={0,0,0};
#include "shadow.inc"

PS land,landPlain,landMirror,surf,grove,grovePlain,gulls;
Buf rocks,lowRocks,leafIndices,movingIndex;
Buf surfSites;
Buf landMesh,landIndices,mirrorIndices;
unsigned shoreAt97=~0u-1;                                  // 岸的倒影上回是哪一格画的
Tex paving,relief,localLight,depths,strata,needles,shoreMirror,shoreZ;
#include "citizens.inc"
// Merge contiguous visible patches. Cull shadow geometry in light space,
// keeping out-of-frame trees that can cast onto visible surfaces.
// part：0 全画；1 只画整块都在城里的；2 只画伸到城外、要淡进雾里的（withinCity）
void chartDraw(id<MTLRenderCommandEncoder> r,const vector<Patch>& tiles,Buf idx,bool sun=false,int part=0){
    unsigned start=0,n=0;
    auto flush=[&](){
        if(n)[r drawIndexedPrimitives:MTLPrimitiveTypeTriangle indexCount:n indexType:MTLIndexTypeUInt32
                      indexBuffer:idx indexBufferOffset:start*4];
        n=0;
    };
    float sx=-p.shadowSun.x/max(.102f,p.shadowSun.y),sz=-p.shadowSun.z/max(.102f,p.shadowSun.y);
    for(const auto& t:tiles){
        if(!t.n||(part&&withinCity(t.x0,t.x1,t.z0,t.z1)!=(part==1)))continue;
        if(sun){
            if(t.z0>512.f || t.x0+min(sx*t.y0,sx*t.y1)>cachedX+256.1f ||
                t.x1+max(sx*t.y0,sx*t.y1)<cachedX-256.1f ||
                t.z0+min(sz*t.y0,sz*t.y1)>366.1f ||
                t.z1+max(sz*t.y0,sz*t.y1)<45.9f)continue;
        }else{
            float dx=.5f*(t.x0+t.x1)-p.chart.x,dz=.5f*(t.z0+t.z1)-p.chart.y;
            float hx=.5f*(t.x1-t.x0),hz=.5f*(t.z1-t.z0);
            float c=p.portTurn.x,s=p.portTurn.y;
            float x=c*dx-s*dz,z=s*dx+c*dz;
            float farZ=z+fabsf(s)*hx+fabsf(c)*hz+.41f;
            if(farZ*p.chart.z<10.f || fabsf(x)>farZ*(slope()+.0013f)+fabsf(c)*hx+fabsf(s)*hz+.53f)continue;
        }
        if(start+n!=unsigned(t.offset))flush();
        if(!n)start=unsigned(t.offset);
        n+=unsigned(t.n);
    }
    flush();
}
// 每块地的三角按料排过：前一截是常见的（commonPatches），后一截是少见的。城完全显出来时，城里的常见料用瘦的那份着色
void drawGround(id<MTLRenderCommandEncoder> r,const vector<Patch>& all,const vector<Patch>& common,Buf idx){
    if(p.cityVisible<1||oldWay(32)){[r setRenderPipelineState:land];chartDraw(r,all,idx);return;}
    [r setRenderPipelineState:landPlain];chartDraw(r,common,idx,false,1);
    vector<Patch> rest;rest.reserve(all.size()*2);
    for(size_t i=0;i<all.size();i++){auto t=all[i];if(withinCity(t.x0,t.x1,t.z0,t.z1)){t.offset+=common[i].n;t.n-=common[i].n;}rest.push_back(t);}
    [r setRenderPipelineState:land];chartDraw(r,rest,idx);
}
void drawGrove(id<MTLRenderCommandEncoder> r,const vector<Patch>& all,Buf idx){
    const bool shown=p.cityVisible>=1;if(shown){[r setRenderPipelineState:grovePlain];chartDraw(r,all,idx,false,1);}
    [r setRenderPipelineState:grove];chartDraw(r,all,idx,false,shown?2:0);
}
void drawCape(id<MTLRenderCommandEncoder> r,PS pipe){
    if(!p.chart.w)return;
    [r setDepthStencilState:ztest];[r setRenderPipelineState:pipe];
    [r setVertexBytes:&p length:sizeof(p) atIndex:0];[r setVertexBuffer:landMesh offset:0 atIndex:1];
    [r setFragmentBytes:&p length:sizeof(p) atIndex:0];
    [r setFragmentTexture:light atIndex:0];[r setFragmentTexture:noise atIndex:1];[r setFragmentTexture:skytex atIndex:2];
    if(pipe==landMirror){
        [r setFragmentTexture:needles atIndex:4];[r setFragmentTexture:sunDepth atIndex:7];
        chartDraw(r,mirrorPatches,mirrorIndices);
        return;
    }
    [r setFragmentTexture:strata atIndex:3];[r setFragmentTexture:needles atIndex:4];
    [r setFragmentTexture:sunDepth atIndex:7];
    [r setFragmentTexture:(lisbon?paving:tideLine[p.frame%2]) atIndex:8];
    [r setFragmentTexture:relief atIndex:5];[r setFragmentTexture:localLight atIndex:6];
    if(still9==2)drawWard(r,chartSlot);else{
    drawWard(r,chartSlot);[r setRenderPipelineState:pipe];[r setVertexBuffer:landMesh offset:0 atIndex:1];     // 民居先画，挡住的地面不用算
    drawGround(r,patches,commonPatches,landIndices);
    // Same tile bounds for both stone cages. Simplify below a
    // one-pixel bevel; never switch a subset of a single boulder.
    for(size_t i=0;i<rockTiles.size();++i){
        const auto &cell=rockTiles[i];
        float z=cell.z1-p.chart.y;
        if(z*p.chart.z<10.f || cell.x1<p.chart.x-z*(slope()+.0013f) || cell.x0>p.chart.x+z*(slope()+.0013f))continue;
        bool fine=(cell.z0-p.chart.y)<p.height*.134f;
        const auto &span=fine?cell:lowTiles[i];
        [r drawIndexedPrimitives:MTLPrimitiveTypeTriangle indexCount:unsigned(span.n) indexType:MTLIndexTypeUInt32
            indexBuffer:(fine?rocks:lowRocks) indexBufferOffset:unsigned(span.offset)*4];
    }
    drawGrove(r,treePatches,leafIndices);
    }
}

void updateSunDepth(Cmd cb){
    // Same early-out in waterV and landscape. Rebuild on return to sun
    // using the last actually rendered anchor and solar direction.
    if(!p.chart.w || p.overcast>=.998f)return;
    bool moving=dayLength>0 && !lisbon;
    if(sunDepth.width!=(moving?1024:2048)){
        sunDepth=make(moving?1024:2048,moving?640:1280,MTLPixelFormatDepth16Unorm);
        cachedSun=0;
    }
    simd_float3 L=p.shadowSun.xyz;
    float anchor=64.f*floorf((p.chart.x+32.f)/64.f);
    if(cachedX==anchor && simd_length_squared(cachedSun-L)==0.f)return;
    cachedX=anchor;
    cachedSun=L;
    auto pass=[MTLRenderPassDescriptor renderPassDescriptor];
    pass.depthAttachment.texture=sunDepth;
    pass.depthAttachment.loadAction=MTLLoadActionClear;
    pass.depthAttachment.storeAction=MTLStoreActionStore;
    auto r=[cb renderCommandEncoderWithDescriptor:pass];
    [r setDepthStencilState:ztest];[r setRenderPipelineState:groundCast];
    [r setVertexBytes:&p length:sizeof(p) atIndex:0];
    [r setVertexBuffer:landMesh offset:0 atIndex:1];
    bool compact=moving||lisbon;
    chartDraw(r,compact?sunPatches:patches,compact?movingIndex:landIndices,true);
    if(!moving)chartDraw(r,lowTiles,lowRocks,true);
    [r setRenderPipelineState:foliageCast];[r setFragmentTexture:needles atIndex:0];
    chartDraw(r,treePatches,leafIndices,true);
    [r endEncoding];
}
#include "oceanworld.inc"
