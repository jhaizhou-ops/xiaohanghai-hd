#pragma once
#include "model/complements.h"
#include "model/atlas41.h"
#include <algorithm>
#include <cstdlib>
#include <cstdio>
struct Roster {
 int required, current, capacity, onDeck;
};
struct Muster {
 // One independent roster per vessel. The prototype lateen hull uses 01.
 static constexpr unsigned catalogue[]={6,1,1,2,3,5,4,28,27,29,21,20,22,23,30,31,33,32,24,25,26,0,7,8,9,10,11,12,13,14,15,16,17,18,19};
 static_assert(sizeof(catalogue)/sizeof(unsigned)==Chart::Count);
 int sailors[crowd97][Chart::Count]; // below nought: whatever her outfit calls for
 Muster(){
  for(int i=0;i<crowd97;i++){
   char key[32];snprintf(key,sizeof key,i?"SAILORS_%d":"SAILORS",i);
   const char* value=getenv(key);
   for(int h=0;h<Chart::Count;h++){
    sailors[i][h]=value?int(std::clamp(strtol(value,nullptr,10),0L,9999L)):-1;
   }
  }
 }
 static Roster assign(Complement fit,int actual,int posts){
  int current=actual<0?fit.required:std::min(actual,fit.capacity);
  // Manning below normal reduces the duty watch without hiring extra crew.
  int watch=current?std::min({current,posts,1+(posts-1)*current/std::max(1,fit.required)}):0;
  return {fit.required,current,fit.capacity,watch};
 }
 Roster get(int slot,unsigned lateen) const {
  return assign(standardCrew[catalogue[lateen]],sailors[slot][lateen],Chart::watch(lateen));
 }
};
