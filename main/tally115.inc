// 船上跳数字。原版（c5960 画，c6c80 数拍子）：任何船掉了耐久，船心左边跳红字；掉了水手，右边跳白字；后一次盖前一次。
// 触发和数值照原版。原版停 11 拍，合 0.18 秒，手机上来不及看，这里停 1.1 秒；掉水手的前面加个小人头。数字前带减号，和顶条一个写法，单独一个 1 才认得出。
struct Tally115 {simd_float4 at,cell,ink;};
PS tallyPS115,overPS123;Tex digits115;                    // over：放大以后直接画在屏上，没有深度
float unit115=1/1080.f;                                     // 界面上一格合画面高的几分之几，手机上字跟着放大；界面照贴边的结果给
// 界面和跳的数互相让：keep 是展开的那张签占着哪儿（数字往下让），told 是眼下跳着的数各占哪儿（签和喊话让着它）。横竖都按画面高算，从左上起
struct Room130{float x0,x1,y0,y1;};Room130 keep130{},told130[2*seats97];int tolds130=0;float kept130=-9;
void makeTally115(){
 auto d=[MTLRenderPipelineDescriptor new];d.vertexFunction=made108(lib,@"tallyV115");d.fragmentFunction=made108(lib,@"tallyF115");d.depthAttachmentPixelFormat=MTLPixelFormatDepth32Float;
 auto c=d.colorAttachments[0];c.pixelFormat=MTLPixelFormatBGRA8Unorm;c.blendingEnabled=YES;c.sourceRGBBlendFactor=c.sourceAlphaBlendFactor=MTLBlendFactorOne;c.destinationRGBBlendFactor=c.destinationAlphaBlendFactor=MTLBlendFactorOneMinusSourceAlpha;
 NSError *e=nil;tallyPS115=[dev newRenderPipelineStateWithDescriptor:d error:&e];d.depthAttachmentPixelFormat=MTLPixelFormatInvalid;overPS123=[dev newRenderPipelineStateWithDescriptor:d error:&e];digits115=pack_layers(dev,shell_path(@"melee/board/digits.pack").fileSystemRepresentation);      // 和单挑掉血字同一张图
 if(!tallyPS115||!overPS123||!digits115){NSLog(@"船上跳的数字备不齐 %@",e);abort();}
}
void drawTally115(id<MTLRenderCommandEncoder> r,bool over=false){
 constexpr float Stay=1.1f;constexpr int most=80;static const float wide[10]={128,58,133,99,153,115,124,138,117,112};      // 一格 200×250，字居中，字身多宽
 tolds130=0;auto &g=*fight;if(!battleHUD||push105>0||p.frame<46)return;
 Tally115 list[most];int n=0;Room130 had[2*seats97+1];int boxes=0;if(g.clock-kept130<Stay&&g.clock>=kept130)had[boxes++]=keep130;const int first=boxes;const float ratio=p.height/p.width,u=unit115;
 for(int k=0;k<g.n;k++)for(int crew=0;crew<2;crew++){
   const int lost=crew?g.toll[k]:g.chips115[k];const float age=g.clock-(crew?g.mourned[k]:g.struck115[k]);if(lost<=0||age<0||age>=Stay)continue;
   const auto xz=p.focus+(g.b[k].at-track)*p.scale;if(xz.y<11)continue;
   const float size=g.walled(k)?1.f:g.b[k].scale;auto c=onGlass(xz,8.f*size*p.scale-p.eye);if(c.x<-.02f||c.x>1.02f)continue;
   const float pop=age<.07f?1.4f-.45f*(age/.07f):age<.15f?.95f+.05f*(age-.07f)/.08f:1.f,out=clamp((age-Stay+.32f)/.32f,0.f,1.f),shown=1-out*out;
   char s[8];snprintf(s,sizeof s,"%d",lost);const int m=int(strlen(s));const float high=clamp(36*size*p.scale*focal()/xz.y*.18f,52*u,68*u),q=high/236.f,gap=-10*q;      // 字高，按画面高算
   float all=gap*(m-1);for(int i=0;i<m;i++)all+=wide[s[i]-'0']*q;const float head=crew?high*.80f:0,dash=high*.36f,span=all+head+dash;
   // 耐久贴船心左边，水手贴右边；和先摆下的撞上就往下让一行（上头挂着弯刀章和敌船的签），不出画面，不钻到顶条底下
   float x=c.x/ratio+(crew?8*u:-8*u-span),y=c.y;x=clamp(x,.03f/ratio,.97f/ratio-span);y=clamp(y,max(roof111>0?.5f+(roof111-.5f)*stretch():0.f,.02f)+high*.7f,.93f);
   for(int again=0;again<4;again++)for(int i=0;i<boxes;i++){const auto &b=had[i];if(x<b.x1&&x+span>b.x0&&y-high*.45f<b.y1&&y+high*.45f>b.y0)y=b.y1+high*.47f;}
   had[boxes++]={x,x+span,y-high*.45f,y+high*.45f};y+=out*out*18*u;
   const simd_float4 ink=crew?simd_float4{.96f,.92f,.80f,0}:simd_float4{.86f,.21f,.12f,0};const float mid=x+span*.5f;
   auto put=[&](float at,float w,float h,float x0,float x1,float kind){if(n<most)list[n++]={{(mid+(at-mid)*pop)*ratio,y,.5f*w*pop*ratio,.5f*h*pop},{x0,x1,kind,shown},ink};};
   if(crew)put(x+head*.44f,high*.80f,high*.80f,0,0,1);x+=head;put(x+dash*.42f,dash*.98f,high*.24f,0,0,2);x+=dash;
   for(int i=0;i<m;i++){const int d=s[i]-'0';const float w=wide[d]*q;put(x+w*.5f,200*q,250*q,d/10.f,(d+1)/10.f,0);x+=w+gap;}
 }
 for(int i=first;i<boxes;i++)told130[tolds130++]=had[i];
 if(!n)return;if(!tallyPS115)makeTally115();
 if(!over)[r setDepthStencilState:zread];[r setRenderPipelineState:over?overPS123:tallyPS115];[r setVertexBytes:list length:n*sizeof(Tally115) atIndex:0];[r setFragmentTexture:digits115 atIndex:0];
 [r drawPrimitives:MTLPrimitiveTypeTriangleStrip vertexStart:0 vertexCount:4 instanceCount:n];
}
