// 原程序那一侧（bridge.c）和画面那一侧（towns/host/town.m）共用的几样
#pragma once
#include <stdatomic.h>
// 贴图来历账里登记的包（bridge.c picOf），编号从 1 起：城镇底图、城镇招牌、整屏底图（第 13 张是广场挖了洞的皮面）、标题（2 是标题画，6–8 是法律声明和公司标志）、开始菜单（只有一张带框海图）；253、254 不是包，是 gift.h 画的卡片和小图；别的整张图都记成 LB_OTHER
#define LB_PACKS "TownGrp.DK4","mappoint.dk4","CmScreen.dk4","TitleSC.dk4","startup.dk4"
enum{LB_TOWNGRP=1,LB_MARKS,LB_SCREEN,LB_TITLE,LB_CHART,LB_STORY=250,LB_GIFT=253,LB_GIFTPIC,LB_OTHER,LB_HIDE=13};
extern _Atomic int lbGlass;                                // 0 平常 1 底子透明，睡着 2 值班中，画出来的都给海面看
