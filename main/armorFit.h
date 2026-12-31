#pragma once
#include <array>
#include <algorithm>
#include <cstdlib>
#include "yardRig.h"
#include "muster.h"

// Ship numbers in yardRecords are catalogue IDs. The rendering slots use
// a different order, and slot 1 is a non-catalogue prototype.
namespace Plating {
constexpr bool lateen(unsigned h){return h>=18 && h<=20;}
constexpr bool fleet34(unsigned h){return h==2||h==3||h==4||h==6||(h>=10&&h<=13)||(h>=21&&h<=28)||(h>=31&&h<=34);}
constexpr bool forged(unsigned h){return h<Chart::Count && h!=1;}
constexpr int factory(unsigned hull) {
 if(hull==1)return 0;
 const auto &row=yardRecords[Muster::catalogue[hull]];
 return int(bool(row.flags & 4)) + int(bool(row.flags & 8));
}
static_assert(factory(Chart::slot[33])==1 && factory(Chart::slot[15])==0);
struct Fit {
 std::array<std::array<int,Chart::Count>,crowd97> levels{};
 Fit(){
  for(auto &seat:levels) for(unsigned h=0;h<Chart::Count;++h)seat[h]=factory(h);
  // Legacy inspection override on the lead vessel. Explicit zero means
  // bare even if the catalogue supplies plating (33).
  if(auto v=std::getenv("LATINA_PLATE"))
   for(unsigned h=2;h<Chart::Count;++h)levels[0][h]=std::clamp(std::atoi(v),0,2);
 }
};
}
