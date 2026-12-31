// 真页面对图：整个 instruments.m（海图页、战报、战利品墙、日志、大本营、海战顶条……）原样编进来画，两边比，顺带计时
#import <Foundation/Foundation.h>
#import <CoreGraphics/CoreGraphics.h>
#include <chrono>
#include "coasts/sailing/source/instruments.h"
extern "C"{int hand_now(void){return 2;}int hand_act(const char *s){static const char *k[]={"A","B","X","Y","L","R","+","-"};for(int i=0;i<8;i++)if(!strcmp(k[i],s))return i;return -1;}const char *hand_word(int a){static const char *w[]={"回车","Esc","X","Y","Q","E","Tab","G","M","J","V","空格","C","F","H","P","R","O","←→","↑↓","1","2","3","4"};return a>=0&&a<24?w[a]:"";}dispatch_queue_t core_brush(const char *n){return dispatch_queue_create(n,NULL);}}
#ifdef _WIN32
@implementation MTLRenderPassAttachmentDescriptor @end      // 头里的声明带着它，这里用不到
#endif
static int order;static FILE *out;static double now(){return std::chrono::duration<double,std::milli>(std::chrono::steady_clock::now().time_since_epoch()).count();}
static void save(const char *n,CGImageRef m){if(!m){printf("没画出来 %s\n",n);return;}const int w=(int)CGImageGetWidth(m),h=(int)CGImageGetHeight(m);CGColorSpaceRef s=CGColorSpaceCreateDeviceRGB();uint8_t *p=(uint8_t*)calloc((size_t)w*h,4);CGContextRef c=CGBitmapContextCreate(p,w,h,8,w*4,s,(uint32_t)kCGImageAlphaPremultipliedLast);CGContextSetInterpolationQuality(c,kCGInterpolationNone);CGContextDrawImage(c,CGRectMake(0,0,w,h),m);fprintf(out,"%s\n%d %d 4\n",n,w,h);fwrite(p,4,(size_t)w*h,out);CGContextRelease(c);free(p);CGColorSpaceRelease(s);CGImageRelease(m);}
template<class F> static void page(const char *n,F f){static const char *only=getenv("ONLY");order++;if(only&&atoi(only)!=order)return;const int again=only?24:4;double t[24];CGImageRef m=NULL;for(int i=0;i<again;i++)@autoreleasepool{CGImageRelease(m);const double a=now();m=f();t[i]=now()-a;}printf("%s 头一遍 %.1f 毫秒，之后 %.1f %.1f %.1f\n",n,t[0],t[1],t[2],t[3]);save(n,m);}
int main(){@autoreleasepool{out=fopen("pages.bin","wb");const Screen s={1920,1080,0,0,0,0,1,0,1920,1080};sv_screen(&s);
    static SVPort p[9]={{"lis","里斯本","",20300,3800,0},{"sev","塞维利亚","",20520,3900,0},{"bcn","巴塞罗那","",21100,3560,0},{"gen","热那亚","",21560,3420,0},{"nap","那不勒斯","",22100,3700,0},{"ceu","休达","",20480,4060,0},{"alg","阿尔及尔","",21150,3960,0},{"tun","突尼斯","",21700,3930,0},{"ath","雅典","",22700,3880,1}};sv_ports(p,9);
    SVSea sea={};sea.hull=6;sea.day=37;sea.zoom=1;sea.from=0;sea.to=3;sea.via=-1;sea.legs=1;sea.rate=2;sea.left=6.5;sea.sailed=4;sea.all=10.5;sea.water=42;sea.food=38;sea.tired=23;sea.crew=118;sea.need=90;sea.x=20800;sea.y=3700;sea.dock=-1;sea.wind=1;sea.knots=8;sea.set=100;strcpy(sea.note,"“前面那片帆影，像是热那亚的商船。”");
    page("页·日志",[&]{return sv_log(&sea,NULL,1);});page("页·纸条",[&]{return sv_note(&sea,1);});
    SVBerth b={};b.port=0;b.town=1;b.supply=1;b.gold=128400;strcpy(b.say,"港务长：淡水和粮食都备齐了，三天之内风向不会变，要走趁早。");strcpy(b.name,"里斯本");page("页·港务",[&]{return sv_log(&sea,&b,1);});
    page("页·罗经",[&]{return sv_rose(.7f,1);});page("页·船",[&]{return sv_ship(6,1);});SVTools t={2,1,0,0,1};page("页·工具",[&]{return sv_tools(&t,1);});SVMenu mu={1,1,-1,1,3};page("页·设置",[&]{return sv_menu(&mu,1);});
    static SVChart c={};c.from=0;c.to=3;c.ok=1;c.legs=1;c.at=3;c.count=9;c.hull=6;c.length=10.5;c.x=20300;c.y=3800;for(int i=0;i<9;i++)c.row[i]=i,c.far_[i]=i%4+1;c.path=40;for(int i=0;i<40;i++)c.px[i]=20300+i*32,c.py[i]=3800+60*sinf(i*.2f)-i*9;page("页·航线图",[&]{return sv_chart(&c,1);});
    static SVReport r={};r.result=1;r.how=2;r.day=212;r.n=6;r.bust[0]=3;r.bust[1]=17;strcpy(r.name[0],"拉斐尔·卡斯特路");strcpy(r.name[1],"库恩·赫德拉姆");strcpy(r.from[0],"里斯本");strcpy(r.from[1],"阿姆斯特丹");strcpy(r.place,"比斯开湾");r.heir=-1;r.x=20100;r.y=3300;for(int i=0;i<6;i++)r.ship[i]={i*5+1,i>2,i%3==0,i>2?i-2:0,60+i*5,120,12+i*7};r.gold=48200;r.extra=6500;r.casks=80;r.joined=14;r.fallen=39;r.saved=6;strcpy(r.purse,"一只镶银的罗盘");
    auto whole=[&](const char *n,CGRect(*at)(int),CGImageRef(*part)(const SVReport*,int,double,double),int k){page(n,[=]{CGColorSpaceRef s=CGColorSpaceCreateDeviceRGB();CGContextRef c=CGBitmapContextCreate(NULL,1920,1080,8,0,s,(uint32_t)kCGImageAlphaPremultipliedLast);CGColorSpaceRelease(s);for(int i=0;i<k;i++){CGImageRef m=part(&r,i,1,1);if(!m)continue;const CGRect q=at(i);CGContextDrawImage(c,CGRectMake(q.origin.x,1080-CGRectGetMaxY(q),q.size.width,q.size.height),m);CGImageRelease(m);}CGImageRef m=CGBitmapContextCreateImage(c);CGContextRelease(c);return m;});};
    whole("页·战报",sv_reportFrame,sv_report,SR_PARTS);r.prey={2,900,3,240,1,0,3,0,""};whole("页·战利品墙",sv_wallFrame,sv_wall,8);
    SVDeed d={0,3,12,0,56000,"亚速尔","新里斯本"};page("页·大本营",[&]{return sv_deed(&d,1);});
    static SVFray f={};f.n=8;f.aim=5;f.bust[0]=3;f.bust[1]=17;strcpy(f.who[0],"拉斐尔·卡斯特路");strcpy(f.who[1],"库恩·赫德拉姆");for(int i=0;i<8;i++)f.ship[i]={i*4+2,i>3,i%4==0,i==6?1:0,50+i*8,130,60+i*9,80,i%3,i==5};page("页·海战顶条",[&]{return sv_fray(&f,1);});SVTalk k={3,"拉斐尔","敌人的旗舰已经起火了！全体靠上去，趁烟还没散，把他们的甲板夺下来。"};page("页·说话",[&]{return sv_talk(&k,1);});
    fclose(out);}return 0;}
