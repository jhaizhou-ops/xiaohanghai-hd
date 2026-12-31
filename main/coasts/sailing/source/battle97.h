#pragma once
// A voyage meets another fleet: everything the battle needs to begin on the
// same water, and everything the voyage needs to go on from there. Places are
// ship lengths/35 from the player's ship, along her heading and to starboard;
// turns are relative to her heading. x, y, view and course belong to the chart.
struct Soul105 {Duelist105 d;int bust;bool me;char name[48];};      // everybody who has a berth aboard our flagship, `me` the captain himself; post -1 their admiral
struct Meeting97 {
 struct Ship {unsigned code;float ahead,abeam,turn,way;Duel::Scars98 scars;Duel::Fit103 fit;Duel::Master111 master;} ship[10]; // player, enemy flagship, friends, enemies
 int friends,enemies;       // besides the two flagships
 int weather;               // 0 to 5
 double x,y,view,course;
 float speed,hour,wind,gust,sail;     // speed、各船的 way 都按战钟的秒
 float lens[4];             // the flagship from the eye: across, away, below; horizon
 float sky[9];              // the weather's own clock, its sea and its clouds
 float tide,air[4],ripple[4]; // the clock of the swell, and how far clouds and ripples have run
 int identity;
 bool told;int lord[6];      // the town has said who commands them: port, gunnery, swordplay, luck, way, prey
 int duels;                 // how many duels the player has fought by hand in this voyage
 int tired[3],lookout; // fatigue of our fleet, theirs, the friends'; how well our look-out shoots
 bool demo,tale;             // tale: the story brought them here, and nothing will scare them off
 int souls;Soul105 soul[64];
 int allies,ally[6];        // how many of the friends are another fleet, the last of them, and who commands it
 int fort,arms,nerve;       // a harbour's battery, in place of the enemy flagship or, when a fleet holds the harbour, in the last seat: the port + 1, its armament, what holds the garrison
 bool raid;                 // we came to attack that harbour, rather than being fired on
 int beast;bool adrift;char figure[48];  // a beast in place of the enemy flagship, by the original number, and the figurehead it may eat
};
struct Parting97 {
 struct Ship {float ahead,abeam,turn,way,set[3];bool lost;Duel::Scars98 scars;int fate,left,full,deeds[4],face;bool aided;int order;} ship[10];      // order：布阵时签的打法，见 app/rules.h 的 RulesEnd。aided：友军俘下的。face：写名字、贴小图用的船号，战斗一散就记下，战报和战利品都看它
 int result;                // 0 left, 1 won, 2 lost, 3 parted
 int fate102,hands102;      // how the beaten flagship went; sailors taken with prizes
 bool purse103,hush=false;  // their flagship is one of the prizes; hush: silenced with M
                            // of each: 0 afloat, 1 sunk, 2 taken, 3 away; durability left and whole
 float seconds,speed;       // `set`: courses, upper sails, and what is asked of them
 double x,y,course;
 float sky[9],hour,tide,air[4],ripple[4];
 int duels;                 // duels the player fought by hand in this battle
 int hurts,tired105[2];struct{int id,hp,health,dazed;} hurt[32];      // who fought hand to hand or was hit by shot, as they are now; weariness for the side that lost
 int allies;                // how many of the friends were another fleet
 int fort,arms,armsWas;     // the port + 1 if there was a battery; what is left of its armament, and what there was
 bool struck,guard;         // it hauled down its flag; a fleet came out to hold the harbour
 int beast,nips,was;bool eaten,gone; // a beast: its bites, her points when it began, the figurehead eaten, a whale that went of itself
 unsigned char *shot;                // one moment of that fight, 1084 x 824 BGRA, the voyage's to free
};
#ifdef __OBJC__
// 海战接到航行的窗口里，做在 aboard97.inc，都在主线程调
void battle97Prepare(const Meeting97*);                     // 敌船还远时在后台把这一场造好，画面上什么都没有
void battle97Drop();                                        // 不打了，造好的撤掉
void battle97Names(int mine,const char *me,int theirs,const char *them,const char *fort);   // 两位提督的头像（-1 没有）和名字；打港口时是哪座港
typedef void (^Then120)(void);
// 打完以后分三步收，航行那边说什么时候走哪一步：under 战场挪到仪表层底下，照样活着画；spent 战报的纸盖上了，屏上留住最后一格，战场那片海当场还掉，还完在后台线程上叫 then；gone 海面重新画出来了，静图淡掉
struct Curtain120{void (^under)(NSView *hud);void (^spent)(Then120 then);void (^gone)(void);};
extern void (^battle97Deck)(void);                          // 停着时点“甲板”。单独开的海战没有船员，是空的
void battle97Lay(NSView *sheet);                            // 甲板那一页盖到战场上头；给 nil 是收起来，按键还给战场
void battle97Say(NSString *s);                               // 打着仗，海面底下浮一句，一秒自己收
struct Sea;Sea *battle97Sea();                               // 正在打的那片海，没在打是空的
bool battle97Late();                                       // 已经接战，那一场还没造好（头一次打开，着色器还没译完）
void battle97Open(NSWindow*,Meeting97(^start)(void),void(^ready)(void),void(^over)(const Parting97*,Curtain120));   // 盖到窗口上开打；start 问此刻各船在哪，ready 是已经盖满；over 是打完了，海面备好叫一声 shown，战场才化掉
int battle97Hear(float level);                              // 炮声多响，0 到 1；还回 1 是按 M 静了音，2 是胜负已分
#endif
