// 程序入口。带 VOYAGE97 是整个游戏的海上部分，build.py 按下面几个文件分开编；不带的是老的单独试航程序，一次编完
int battleLive();int battleShots(int argc,char **argv);int seaShots(int argc,char **argv);int seaLive();int warmOnly();
#ifndef VOYAGE97
#include "sea_make.mm"
#include "sea_step.mm"
#include "sea_draw.mm"
#include "sea_shapes.mm"
#include "sea_battle.mm"
int main(int argc,char **argv){return argc==1?battleLive():battleShots(argc,argv);}
#else
#include <stdlib.h>
#include <string.h>
#define BOX_HERE
extern "C" void core_catch(void (*left)(char how));             // app/link.h；这里只用它一样
#include "app/mac/start.inc"
int main(int argc,char **argv){
 core_catch(nullptr);      // 头一件事就装上：开机掉了也写得出掉在哪。从前只有写日志的和内核起来以后才有，离屏出图的一直没有（2026-12-29 有一局 0 拍就掉，什么都没留下）
 const bool fight=getenv("SEA_DUEL")!=nullptr;                  // 单独打一场，不经过航行
 if(argc==1){macStart();return fight?battleLive():seaLive();}
 if(!strcmp(argv[1],"warm"))return warmOnly();                  // 只照单子备一遍着色器，见 app/bake.sh
 return fight?battleShots(argc,argv):seaShots(argc,argv);
}
#endif
