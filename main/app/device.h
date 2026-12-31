// 老手机档：内存 4 GB 及以下的机器。全程序只在这里判断，别处只读 old_phone()。C、C++、ObjC 都能包含，Mac 和 iOS 一份。
// 只许拿它减画面的开销（影子、特效画布的大小这类）；规则、内容、操作两档完全一样，别的机器一点不变。
// Mac 和模拟器上设环境变量 OLD_PHONE=1 装成老手机，OLD_PHONE=0 装成新的。程序开着的时候不会变，每一格问也行。
#pragma once
#include <stdbool.h>
#include <stdint.h>
#include <stdlib.h>
#include <sys/sysctl.h>
static inline bool old_phone(void){
    static int kind;if(!kind){                              // 几条线同时头一次来问也没关系，算出来都一样
        const char *s=getenv("OLD_PHONE");uint64_t all=0;size_t n=sizeof all;sysctlbyname("hw.memsize",&all,&n,NULL,0);
        kind=(s&&*s?atoi(s)>0:all&&all<5000000000ull)?1:2;}      // 系统报的数和标称差一点，所以卡在 4 和 6 GB 中间
    return kind==1;
}
