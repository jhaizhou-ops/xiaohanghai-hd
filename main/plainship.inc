// 垫底的船：骁龙 8 至尊版的一版驱动按一条画法总共多大卡，船身那几条太大，全没编成，船看不见（2026-12-26 内测 某位玩家）。只给安卓编（port/android/shade.py）
// 顶点那头照旧，只去掉帆布法线、破帆、泡水的帆、旗的飘动；这里是像素那头，一份管船身和帆：底色、明暗、一处影子、夜里的灯、雾。没有木纹、布纹、弹孔和破帆。帆和旗上印的从前也没有，8 至尊的玩家换了帆色看不见，2026-12-29 照倒影那份补上
#ifndef FORGE_SHIP
// 第几张帆，不从顶点要：藏在帆自己颜色的最低两位里（sea_make.mm 的 tagSails，参数第 7 位说这条船的网藏没藏）。换上硬帆的那几张颜色是另给的，认不出，回 63：只上底色，不印花纹。
// 看过去正反，从画面上看：纹章的坐标往右往下都是正，翻过来就是背面
uint sailTag(HullV in,uint m,constant Params& p){
 if(!(p.crest.x&1u)||!(p.crest.x&128u))return 0u;uint id=0;
 if(m==7u||m==8u)id=36u+m;
 else if(m>=4u&&m<=6u&&in.rgb.r>=0.){if((in.kind&127u)==4u&&abs(in.soft.z-round(in.soft.z))>.01h)return 63u<<20;const uint3 b=uint3(round(in.rgb*255.))&3u;id=b.r<<4|b.g<<2|b.b;}
 if(!id||id>44u)return 0u;const float2 at=crestPlace(crestFit[p.hull][id-1u],saturate(in.uv)).at,x=dfdx(at),y=dfdy(at);return id<<20|uint(x.x*y.y<x.y*y.x)<<26;
}
#endif
template<bool ink>half4 plainHull(FINISH_INPUT){
 const float3 D=cross(dfdx(in.rel),dfdy(in.rel)),world=q.o+p.scale*in.rel,V=normalize(-world),L=sunDir(p),P=in.local;
 float3 N=D*rsqrt(max(dot(D,D),1.e-15f));if(dot(N,V)<0.)N=-N;
 uint m=in.kind&63u;const bool actor=m>=32u;if(actor)N=normalize(float3(in.soft));else m&=15u;
 const bool cloth=!actor&&m>=4u&&m<=8u;
 float3 base=in.rgb;if(in.rgb.r<0.){if(ink)base=stripes(in.uv);else base=float3(.86,.80,.68);}
#ifndef FORGE_SHIP
 // 荷兰人号船板上的薄冰：颜色最低那一格记的是厚度，不是蓝色，直接画出来是一片纯蓝。照 iceSkin 的算法，朽木上按厚度盖一层冰
 if(!actor&&in.uv.y<glazeMark){const float thick=saturate((-9900.-in.uv.y)/255.);base=mix(float3(.11,.115,.115),float3(.56,.66,.69),.92*smoothstep(.012f,.05f,thick)*(.42+.58*(1.-exp(-5.*thick))));}
#endif
 // 帆和旗上印的，和 mirrorF 同一套：玩家的纹章；没有就画国徽、国旗；战旗；俘来的船
#ifndef FORGE_SHIP
 if(ink){if(const uint fame=p.crest.x>>4&3u;fame&&in.uv.y>-6999.){base=legendInk(fame,in.kind&127u,base,P);if(fame==2u&&m>=4u&&m<=6u)base*=float3(.86,.77,.67);}if(!actor)in.kind|=sailTag(in,m,p);}      // 终极船的涂装也在这儿染，不在顶点上；荷兰人号的帆，正经画法染完还盖一层旧亚麻（linenD），这里直接调成那个灰褐
#endif
 if(ink&&!actor){
#ifdef FORGE_SHIP
  if(crested(in.kind))base=forgePaint(base,base,in.art,p,lion);      // 捏的船：图案摆在哪儿顶点上算好了，别拿纹章那套去摆，会整张帆发黑、字是反的
#else
  if((in.kind>>20&63u)==63u)base=sqrt(max(unpack_unorm4x8_srgb_to_float(p.crest.y).rgb,float3(0)));
  else if(crested(in.kind))base=crestPaint(base,base,in.uv,in.kind,p,lion);
#endif
  else if((in.kind&127u)>=68u&&(in.kind&127u)<=70u&&!(p.crest.x>>4&3u))base=sailInsignia(base,frontPigment(in.uv,m,p,q),p.identity,m,p.hull,(in.kind>>7)&7u,p.rigFit?!(p.rigFit&32u):p.liftStock>.5,command46(p),lion);
  else if((m==7u||m==8u)&&!(p.crest.x>>4&3u)){const uint2 e=ensign104(p);base=e.x>=7u&&e.x<=9u&&e.y!=0u?eastPennant(in.uv,m):flagInsignia(frontPigment(in.uv,m,p,q),e.y,m,e.x,command46(p)&&!(p.crest.x&64u),lion);}
  if((m==7u||m==8u)&&warSide(p)&&!crested(in.kind))base=warCloth(base,in.uv,m,p);
 }
 const Lighting E=incidentAt(lightMap,world,p);
 const float face=dot(N,L);
 // 帆和太阳越平，影子图的一格在帆上拉得越长，帆就自己遮自己，出一圈圈木纹。照斜的程度多放宽一点：一格宽 60/图宽 个船身单位
 const float ease=slack(D,P,L,q)+(cloth?min(60./float(sh.get_width())*sqrt(max(0.f,1.-face*face))/max(abs(face),.02f),1.6f):0.);
 float seen=p.overcast<.98?glance126(sh,in.rel,L,ease):1.;if(cloth)seen=mix(1.f,seen,smoothstep(.04f,.22f,abs(face)));      // 快和太阳平行的那几片，放宽也救不全，影子淡掉
 const float beam=E.sun*seen,up=saturate(.5+.5*N.y);
 const float3 sky=mix(float3(.786,.906,1.06),float3(.523,.659,.787),E.veil)*(.48+.59*E.ambient),blue=mix(float3(.102,.367,.451),float3(.095,.182,.252),E.veil)*(.41+.58*E.ambient);
 const float lit=cloth?max(saturate(face),.45*saturate(-face)+.18):saturate(face);      // 帆透光，背着太阳那面也亮。影子图隔几张才重画，要照正经那份放宽（slack），不然帆自己遮自己，一张有竖纹一张没有，闪（内测 某位玩家）
 float3 col=illuminate(base,sky,blue,up,.86,1.,1.,sunlightColor(p)*float3(1.188,1.105,1.047)*(beam*lit));
 col=mix(cabinLight(sceneLight(col,p),P,base,m,p),shipVeil45(V,L,p),shipHaze45(length(world),world.y+p.eye,p.overcast,p));
 return half4(half3(shoulder(col)),1.h);
}
#ifdef FORGE_SHIP
[[early_fragment_tests]] fragment half4 plainHullF(FINISH_INPUT){return plainHull<true>(FINISH_ARGS);}
#else
[[early_fragment_tests]] fragment half4 plainInkF(FINISH_INPUT){return plainHull<true>(FINISH_ARGS);}      // 印上颜色、花纹、纹章、国徽的那份：要什么都从像素段认，顶点一个字不动
[[early_fragment_tests]] fragment half4 plainHullF(FINISH_INPUT){return plainHull<false>(FINISH_ARGS);}      // 老船、新船先不印，和顶点一起退回 0.1.4914 的样子，见 crest.inc 的 crestMark
#endif
[[early_fragment_tests]] fragment half4 plainBareF(FINISH_INPUT){return plainHull<false>(FINISH_ARGS);}      // 连上面那份都编不成时最后一层：帆和旗上什么都不印，船总还看得见
#if defined(PLAIN_SEA)&&!defined(FORGE_SHIP)
// 船台问“纹章在画上哪儿”（crest.inc 的 slipAimF）：顶点上没有号码，从像素段认
fragment half4 slipAimPlainF(HullV in [[stage_in]],constant Params& p [[buffer(0)]]){uint m=in.kind&63u;if(m<32u)in.kind|=sailTag(in,m&15u,p);if((in.kind>>20&63u)==63u)in.kind&=~(63u<<20);return slipAim(in,p);}
#endif
