// 海怪的形体：鲨鱼、大墨鱼、怪鱼、白鲸的网格，只在造海战时算一次
#include <array>
#include <simd/simd.h>
#include <algorithm>
#include <cmath>
#include <cstdint>
#include "seats97.h"
#include "duel105.h"
#include <map>
#include <string>
#include <vector>
#include "shark.h"
#include "beastform.h"
namespace Shark{Form shape(int id){return id==0xca?makeMaw():id==0xcb?makeKraken():id==0xcd?makeWhale():make();}}
