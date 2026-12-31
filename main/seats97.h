#pragma once
// The flagship and up to nine others share one sea: a fleet is five ships at
// most, and two fleets may meet.
constexpr int seats97=10,mates97=seats97-1;
// 航行时海面上最多几条：我方五条，别家三支各五条。前 seats97 条水面、着色器、战场都认得；后头的是远处的船，只画船身：
// 不切水、不推浪、不画倒影，影子图刚露面时画一回就留着，水迹隔几张算一回
// 俘来拖着走的船另有专座，排在 trail97 往后：离我们近，影子、倒影照画（tug104.inc）
constexpr int trail97=19,Tows104=2,crowd97=1+trail97+Tows104;
#define EACH104(j) for(int j=bow104();j<stern104();j=hop104(j))      // 海面上跟着的每一条，连拖着的（fleet.inc）
