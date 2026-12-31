#pragma once
#include "model/complements.h"
#include <algorithm>
#include <cstdlib>
#include <cstdio>
struct Roster {
 int required, current, capacity, onDeck;
};
struct Muster {
 // One independent roster per vessel. The prototype lateen hull uses 01.
 static constexpr unsigned catalogue[]={6,1,1,2,3,5,4,28,27};
 int sailors[5][9];
 Muster(){
  for(int i=0;i<5;i++){
   char key[32];snprintf(key,sizeof key,i?"SAILORS_%d":"SAILORS",i);
   const char* value=getenv(key);
   for(int h=0;h<9;h++){
    const auto limits=standardCrew[catalogue[h]];
    sailors[i][h]=value?int(std::clamp(strtol(value,nullptr,10),0L,9999L)):limits.required;
   }
  }
 }
 static Roster assign(Complement fit,int actual,int posts){
  int current=std::clamp(actual,0,fit.capacity);
  // Manning below normal reduces the duty watch without hiring extra crew.
  int watch=current?std::min({current,posts,1+(posts-1)*current/std::max(1,fit.required)}):0;
  return {fit.required,current,fit.capacity,watch};
 }
 Roster get(int slot,unsigned lateen) const {
  return assign(standardCrew[catalogue[lateen]],sailors[slot][lateen],lateen==8?4:lateen==7?6:lateen&&lateen<5?6:8);
 }
 void adjust(unsigned lateen,int delta){
  auto r=get(0,lateen);
  sailors[0][lateen]=std::clamp(r.current+delta,0,r.capacity);
 }
};
