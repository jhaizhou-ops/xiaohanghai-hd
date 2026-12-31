// 七家和最后一桌。试玩（try.m）和游戏（room.m）共用
#include "havana.inc"
#include "osaka.inc"
#include "london.inc"
#include "calicut.inc"
#include "venice.inc"
#include "elmina.inc"
#include "jakarta.inc"
#include "last.inc"
static const City *const CITIES[]={&CITY_HAVANA,&CITY_LONDON,&CITY_VENICE,&CITY_ELMINA,&CITY_CALICUT,&CITY_JAKARTA,&CITY_OSAKA};enum{TOWNS=sizeof CITIES/sizeof*CITIES};      // 次序同 gambler.h
