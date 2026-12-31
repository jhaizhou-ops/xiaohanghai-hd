// The original's gunnery, by catalogue number. One shot from a ship does
//   abeam      (piece * (3 * batteries + 1) + 0..2) / 2
//   bow, stern (piece + 0..2) / 2
// points of durability, whole numbers, the same for either side. No armour
// takes anything off: a course of plating only adds to her durability.
// qa/海战84/gunnery101.py checks these tables against the game's own.
#include "model/stocktab.h"
struct Hull101 {int stout,size;};
constexpr Hull101 hulls101[34]=STOCK_HULLS;
constexpr int course101[3]={6,8,10};
constexpr int durability101(unsigned code,int plates){return hulls101[code].stout+plates*course101[hulls101[code].size];}
// Pieces go by the original's own numbers everywhere: 0 saker, 1 culverin,
// 2 pedrero, 3 cannon, 4 heavy cannon, 5 carronade. The books carry them as they are.
constexpr int piece101[6]={1,2,3,4,5,5};
// Reach of a piece in the original's units, what a gunner adds to it, and how
// near is too near. Ships further apart than its field part company.
constexpr int shore102[6]={70,98,70,70,70,98};
constexpr int laying102(int gunnery){return gunnery<=100?-12:gunnery<=300?gunnery/75:gunnery/30;}
// One of those units is 2.325 metres, whoever sails. Ours is a piece of the
// flagship's hull, 1.55 metres on the 15, so there it makes one and a half, and
// more the smaller she is.
constexpr float grid102(float metres){return 1.5f*(1.55f/metres);}      // metres: what one of our units is with this flagship
constexpr int shot101(int gun,int batteries,bool abeam,int luck,int extra=0){return ((piece101[gun]+extra)*(abeam?3*batteries+1:1)+luck)/2;}
// How one of our own ships is really fitted, as the town's yard left her: the
// original's own flag word and figurehead number. Without it she is as built.
// The model may show fewer batteries than she has; the shot counts them all.
struct Fit103 {
 int gun=-1,banks=0,flags=0,figure=13,mast[3]{},need=0,cap=0,stout=0;
 constexpr bool any()const{return gun>=0;}
 constexpr int plates()const{return (flags>>2&1)+(flags>>3&1);}
 constexpr int ends()const{return flags>>6&3;}              // 1 bow, 2 stern
 constexpr bool ram()const{return flags&256;}
 constexpr unsigned rig()const{return unsigned(mast[0]|mast[1]<<4|mast[2]<<8|(flags&195)<<12|int(ram())<<20);}
};
// 一条船的炮术、剑术、运气：管这条船的人的，照原程序取。
#include "talk119.inc"
struct Master111 {int gunnery=0,fight=0,luck=0,steer=0,lead=0,who=-1;char name[40]{};int order=0;};      // steer：旗舰舵手的本事
// The figureheads at sea count for the whole fleet: the eagle a tenth more way,
// the cursed one a fifth less, the piglets bread for ten feeds twelve.
// Those that count in a fight: the white whale's ten points are in
// `stout` already; the dragon adds two to every piece, the king a fifth to
// each blow alongside, the cursed one will not let her sink, the
// grim fish scares the enemy as the fight opens (dread103), and the envoy keeps
// the last timber and the last man of a ship that is not our own (last103).
enum Figure103 {Eagle103=0,Piglets103=1,Dragon103=4,Afloat103=7,King103=8,Grim103=10,Envoy103=11};
