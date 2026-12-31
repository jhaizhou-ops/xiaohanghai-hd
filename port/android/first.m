// 链接时排头一个。ELF 上对象系统的登记和普通的初始化混在一条队里、按链接的先后跑：头一个带类的文件一到，整个库的类就都登记好了，紧跟着的 root.cpp 才补得上根类那几个方法
#import "../gpu/inc/fnd.h"
@interface UwFirst:NSObject @end @implementation UwFirst @end
