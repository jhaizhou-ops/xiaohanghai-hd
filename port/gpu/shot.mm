// 海面加一条船、航行整幕、海战，不开窗口出帧。Mac（真 Metal）和 Windows（port/gpu 里的替身）编同一份源码，画的就是 main/ 里正式游戏那片海。照 sea_battle.mm 的 battleShots 摘出不打仗的那一条。
// 用法：shot 宽x高 多少帧 每秒几帧 从几秒起 [把画面写到哪个文件]。换船、天气、角度照旧用环境变量：SHIP_CODE、SEA、WIND、YAW、SHOT。SEA_DUEL=1 打海战，NAVAL_SKIP=格数 跳到第几格才开始画；单挑那一屏不带
#include "deck.inc"
extern "C" void probe_dump(const char *dir);extern "C" void probe_from(int n);      // 把所有贴图、缓冲倒出来，两边一件件对
static void check(Cmd c){[c waitUntilCompleted];if(c.error){NSLog(@"%@",c.error);exit(2);}}
int main(int argc,char **argv){@autoreleasepool{
 if(argc<5){fprintf(stderr,"shot 宽x高 帧数 每秒几帧 从几秒起 [写到哪]\n");return 1;}
 const int w=atoi(argv[1]),h=atoi(strchr(argv[1],'x')+1),n=atoi(argv[2]),fps=atoi(argv[3]);const float start=atof(argv[4]);FILE *f=argc>5?fopen(argv[5],"wb"):nullptr;
 const auto t0=chrono::steady_clock::now();auto since=[&]{return chrono::duration<double>(chrono::steady_clock::now()-t0).count();};
 // 把这片海造在涂过的内存里：DIRTY=字节值。成员要是有没给初值的，画面会跟着变
 alignas(64) static unsigned char room[sizeof(Sea)];memset(room,getenv("DIRTY")?atoi(getenv("DIRTY")):0,sizeof room);Sea &sea=*new(room) Sea(w,h);sea.rig=0;int s=getenv("SEA")?clamp(atoi(getenv("SEA"))-1,0,5):0;
 if(!getenv("SHIP_CODE"))sea.locker.item[0][Yard::key(0)]=Yard::legacyGalleon(0);
 if(getenv("WIND")){sea.wind=atof(getenv("WIND"));sea.customWind=true;}if(getenv("YAW"))sea.yaw=atof(getenv("YAW"));if(getenv("SHOT"))sea.shot=atoi(getenv("SHOT"));if(getenv("THROTTLE"))sea.throttle=clamp(float(atof(getenv("THROTTLE"))),0.f,1.4f);

 // 海战每秒固定那么多拍，一张画走一到两步（和 battleShots 一样）
 if(sea.duel&&Sea::pace85%fps){fprintf(stderr,"海战每秒固定 %d 拍，帧率须能整除它\n",Sea::pace85);return 1;}
 const int turns=sea.duel?Sea::turns85(Sea::pace85/fps):1;const double span=1./(double(fps)*turns);const unsigned lead=sea.duel?turns*Sea::option34("NAVAL_SKIP",0,n-1):0;sea.skip34=lead;if(sea.duel)sea.startDuel();
 Tex out=sea.make(w,h,MTLPixelFormatBGRA8Unorm);const size_t size=size_t(w)*h*4;Buf buf[3];vector<Cmd> q[3];for(auto &b:buf)b=[sea.dev newBufferWithLength:size options:MTLResourceStorageModeShared];
 fprintf(stderr,"备好 %.2f 秒\n",since());
 Buf trail;for(int a=0;a<45;a++)@autoreleasepool{auto c=sea.draw(s,start+(a-45)*.066667f,.066667f,a,out,nil,nil,a<40);if(getenv("TRACE")){if(!trail)trail=[sea.dev newBufferWithLength:46*256 options:MTLResourceStorageModeShared];Cmd k=[sea.queue commandBuffer];auto b=[k blitCommandEncoder];[b copyFromBuffer:sea.motion sourceOffset:0 toBuffer:trail destinationOffset:a*256 size:256];[b endEncoding];[k commit];if(a==44)check(k);}if(a==44)check(c);if(getenv("WARM")&&a+1==atoi(getenv("WARM"))){check(c);if(getenv("PROBE"))probe_dump(getenv("PROBE"));else{Buf m=[sea.dev newBufferWithLength:256 options:MTLResourceStorageModeShared];Cmd k=[sea.queue commandBuffer];auto b=[k blitCommandEncoder];[b copyFromBuffer:sea.motion sourceOffset:0 toBuffer:m destinationOffset:0 size:256];[b endEncoding];[k commit];[k waitUntilCompleted];fprintf(stderr,"W %.4f\n",((const float*)m.contents)[20]);}return 0;}}      // WARM=n：只走 n 格就全倒出来
 if(trail)for(int a=0;a<45;a++){auto v=(const float*)trail.contents+a*64;fprintf(stderr,"T%d %.4f %.5f %.5f | %.4f %.4f %.4f %.4f | %.4f %.4f\n",a,v[13],v[1],v[9],v[16],v[17],v[18],v[19],v[20],v[21]);}
 fprintf(stderr,"走稳 %.2f 秒\n",since());
 probe_from(n);vector<double> gpu,cpu;const double t1=since();
 for(int i=0;i<n+3;i++)@autoreleasepool{const int j=i%3;
  if(i>=3){double ms=0;for(auto c:q[j]){check(c);ms+=(c.GPUEndTime-c.GPUStartTime)*1000;}q[j].clear();if(unsigned(i-3)*turns>=lead){gpu.push_back(ms);if(f&&fwrite(buf[j].contents,1,size,f)!=size)return 3;}}
  if(i<n){const double a=since();for(int b=0;b<turns;b++){const int k=i*turns+b;const bool show=b+1==turns;q[j].push_back(sea.draw(s,start+float(k*span),float(span),k+45,out,f&&show?buf[j]:nil,nil,!show));}if(unsigned(i)*turns>=lead)cpu.push_back((since()-a)*1000);}
 }
 const double wall=since()-t1;
 {Buf m=[sea.dev newBufferWithLength:256 options:MTLResourceStorageModeShared];Cmd c=[sea.queue commandBuffer];auto b=[c blitCommandEncoder];[b copyFromBuffer:sea.motion sourceOffset:0 toBuffer:m destinationOffset:0 size:256];[b endEncoding];[c commit];[c waitUntilCompleted];auto v=(const float*)m.contents;fprintf(stderr,"船姿 高 %.4f 前后倾 %.5f 左右倾 %.5f\n",v[13],v[1],v[9]);}      // 两头对数、查抢跑用
 if(f)fclose(f);if(getenv("PROBE"))probe_dump(getenv("PROBE"));
 {const int at=int(max_element(cpu.begin(),cpu.end())-cpu.begin());fprintf(stderr,"处理器最慢的是跳完后第 %d 张，%.1f 毫秒；头一张 %.1f\n",at,cpu[at],cpu[0]);}
 sort(gpu.begin(),gpu.end());sort(cpu.begin(),cpu.end());fprintf(stderr,"浪的读数没赶上 %u 次\n",sea.misses);fprintf(stderr,"%s 场景 %d %dx%d %d 帧 显卡毫秒 中位 %.3f 九五 %.3f 最大 %.3f 处理器毫秒 中位 %.3f 每秒 %.1f 帧\n",sea.dev.name.UTF8String,s+1,w,h,n,gpu[gpu.size()/2],gpu[int(gpu.size()*.95)],gpu.back(),cpu[cpu.size()/2],n/wall);
 return 0;
}}
