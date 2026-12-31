// “有新版”在 iPhone、iPad、Mac 上：NSURLSession 取文件，系统的浏览器开网页（fresh_do.h）。carry_apple.inc 引入
#include "fresh.h"
#include "fresh_do.h"
#if TARGET_OS_IPHONE
static const char *const freshWho="ios";
#elif defined(__arm64__)
static const char *const freshWho="mac";
#else
static const char *const freshWho="mac-intel";
#endif
void fresh_get(const char *url,void(^then)(const void*,size_t,const char*)){
    NSURLSessionConfiguration *c=NSURLSessionConfiguration.ephemeralSessionConfiguration;c.timeoutIntervalForRequest=c.timeoutIntervalForResource=FRESH_WAIT;c.HTTPCookieStorage=nil;c.HTTPShouldSetCookies=NO;c.URLCache=nil;c.requestCachePolicy=NSURLRequestReloadIgnoringLocalCacheData;c.waitsForConnectivity=NO;
    c.HTTPAdditionalHeaders=@{@"User-Agent":@FRESH_AGENT,@"Accept-Language":@"zh-Hans"};      // 不写的话，系统会把应用版本、系统版本、玩家用什么语言一起报出去
    NSURL *u=[NSURL URLWithString:@(url)];if(!u){then(NULL,0,"网址不对");return;}NSURLSession *s=[NSURLSession sessionWithConfiguration:c];
    [[s dataTaskWithURL:u completionHandler:^(NSData *d,NSURLResponse *r,NSError *e){
        const long k=[r isKindOfClass:NSHTTPURLResponse.class]?long(((NSHTTPURLResponse*)r).statusCode):0;
        if(e)then(NULL,0,[NSString stringWithFormat:@"%@ %ld",e.domain,long(e.code)].UTF8String);else if(k!=200)then(NULL,0,[NSString stringWithFormat:@"回的是 %ld",k].UTF8String);else if(!d.length)then(NULL,0,"空的");else then(d.bytes,d.length,NULL);}] resume];[s finishTasksAndInvalidate];
}
bool fresh_open(const char *url){NSURL *u=[NSURL URLWithString:@(url)];
#if TARGET_OS_IPHONE
    [UIApplication.sharedApplication openURL:u options:@{} completionHandler:nil];return true;
#else
    return [NSWorkspace.sharedWorkspace openURL:u];
#endif
}
