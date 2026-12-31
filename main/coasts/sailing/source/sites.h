// 海图上一共几处：97 座城，后面接原版 24 个补给站，再后面是我们加的（121 海南）。加一处只改这里，再备好那一处的数据。
// 程序、着色器、烘焙脚本（sites.py）都读这一个数。长大的城的各档排在它后面，见 growth.py。
// app/rules.h 的 RULES_SITES 是原版内核自己的站数，海图上加站它不变。
#pragma once
#define CHART_SITES 122
