// iPhone、iPad、Mac 告诉日志自己是谁（box.h）
#include "box.h"
#include <sys/sysctl.h>
#include "parcel.h"
#include "display.h"
#include "link.h"
static void boxApple(NSString *dir,int pack){
    char kind[64]={},chip[128]={};size_t n=sizeof kind;sysctlbyname(TARGET_OS_IPHONE?"hw.machine":"hw.model",kind,&n,NULL,0);n=sizeof chip;if(sysctlbyname("machdep.cpu.brand_string",chip,&n,NULL,0))*chip=0;
    NSDictionary *d=NSBundle.mainBundle.infoDictionary;const NSOperatingSystemVersion v=NSProcessInfo.processInfo.operatingSystemVersion;char build[32]={};n=sizeof build;sysctlbyname("kern.osversion",build,&n,NULL,0);
    box::Facts a;a.app=((NSString*)d[@"HailuVersion"]?:@"工作区里直接跑的").UTF8String;a.pack=pack>0?[NSString stringWithFormat:@"要第 %d 版",pack].UTF8String:"";a.device=*chip?std::string(kind)+"，"+chip:kind;
    a.device+=[NSString stringWithFormat:@"，内存 %.0f GB",NSProcessInfo.processInfo.physicalMemory/1073741824.].UTF8String;
    a.system=[NSString stringWithFormat:@"%s %ld.%ld%@（%s）",TARGET_OS_IPHONE?"iOS":"macOS",(long)v.majorVersion,(long)v.minorVersion,v.patchVersion?[NSString stringWithFormat:@".%ld",(long)v.patchVersion]:@"",build].UTF8String;
    if(display_here()){char s[64];display_fine_say(s,sizeof s);a.look=s;}
    if(box::open([dir stringByAppendingPathComponent:@"logs"].fileSystemRepresentation,a,getenv("BOX")!=NULL))core_catch(box_state);      // BOX=1：接着终端、管道也写文件，查这一段用
}
