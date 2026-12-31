// Windows 无画面这一版没带进来的：页面、赌场、纹章、录音。无害的回 0；页面走到就报名字停住，不装作办成了。再加一件事：开机把“谁按哪种约定”登记给 port/win/abi.c
#include <stdio.h>
#include <stdlib.h>
#include <stdint.h>
#include "inc/apple.h"
typedef struct{const char *name;void *fn;}hle_ent;      // 和 hle.h 一致；不包含它，免得和下面的名字撞
#include "abi.h"
#define NIL(n) uint64_t n(void){return 0;}
#define SKIP(n) uint64_t n(void){static int told;if(!told++)fprintf(stderr,"[Windows] 只管画的 %s，跳过\n",#n);return 0;}
#define NO(n) void n(void){fprintf(stderr,"[Windows] 走到了没带进来的 %s\n",#n);abort();}
NO(arm32_cntpct_trampoline)NO(arm32_enter)NO(arm32_fallback_trampoline)NO(arm32_hle_trampoline)NO(arm32_svc_trampoline)
#ifndef PORT_GAME
const char *_Atomic lbWho="";const char *hand_word(int act){return "";}      // 下面几样只有画面那边有，没有画面时空着
NIL(casino_keys)NIL(casino_leave)float casino_music(void){return 1;}NO(casino_open)NIL(casino_over)NIL(casino_showing)NIL(casino_shut)NIL(crest_worn)NIL(crest_page_on)NIL(forge_put)NIL(forge_lost)NIL(forge_shut)NIL(forge_tell)NIL(forge_again)NIL(forge_warm)NIL(forge_start)NIL(lb_sayNext)NIL(lb_sayWarm)NIL(crest_fingers)NIL(crest_slot_loaded)NIL(crest_slot_none)NIL(crest_slot_saved)NIL(den_sound)NIL(town_mix)NIL(town_where)_Atomic unsigned long long dm_ls_pcm;
#include "../../main/play/crest/crest.h"
void crest_look(CrestLook *to){*to=(CrestLook){0};}      // 没画过纹章。要填的，不能只回 0：叫它的人照着填回来的看
#endif
NIL(dm_diag_samplers_start)NIL(dm_native_image_blank)NIL(dm_native_image_blank_free)NIL(thread_selfcounts)
#ifndef PORT_GAME
NIL(own_prog_record)NIL(lb_rest)NIL(lb_tidy)NIL(objc_autoreleasePoolPop)NIL(objc_autoreleasePoolPush)
NIL(logbook_curtain)NIL(logbook_lamp_close)
NIL(gate_asleep)NO(logbook_enlist)NO(logbook_lamp_blade)NO(logbook_lamp_faces)NO(logbook_lamp_got)NO(logbook_lamp_sheet)NO(logbook_merge)NO(logbook_relics)static _Atomic uint64_t frame0;_Atomic uint64_t *const gate_frame=&frame0;_Atomic int townQuay;
NIL(logbook_ahead)NO(logbook_asked)NO(logbook_album)NO(logbook_album_rest)NO(logbook_birthday)NO(logbook_chart)NO(logbook_can_restore)NO(logbook_cheat)NO(logbook_part)NO(logbook_court)NO(logbook_crest)NO(logbook_rite)NO(logbook_deck)NO(logbook_den)NO(logbook_fleet)NO(logbook_func)NO(logbook_gain)NO(logbook_heroes)NO(logbook_info)NO(logbook_invest)NO(logbook_keep)NO(logbook_lamp)NO(logbook_lamp_coins)NO(logbook_lamp_hold)NO(logbook_lamp_pick)NO(logbook_lamp_ware)NO(logbook_load)NO(logbook_love)NO(logbook_love_book)NO(logbook_dues)NO(logbook_grant)NO(logbook_market)SKIP(logbook_panel)NO(logbook_quest)NO(logbook_refit)NO(logbook_roads)NO(logbook_ruin)NO(logbook_sail)NO(logbook_salon)NO(logbook_ships)NO(logbook_songs)NO(logbook_squad)SKIP(logbook_strip)NO(logbook_title)NO(logbook_yard)NO(logbook_yard_ask)
#endif
extern const int nvn_doors;void *nvn_door(int i);       // 画图接口的函数表（kernel/gfx/nvn/nvn.c）
__attribute__((constructor)) static void say(void){
    unsigned long long n;const hle_ent *h=(void*)getsectiondata(NULL,"__DATA","swhle",&n);const int a=(int)(n/sizeof *h);for(int i=0;i<a;i++)if(h[i].fn)port_say_abi(h[i].fn,"s");
    const hle_ent *f=(void*)getsectiondata(NULL,"__DATA","swforce",&n);const int b=(int)(n/sizeof *f);for(int i=0;i<b;i++)if(f[i].fn)port_say_abi(f[i].fn,"s");
    h=(void*)getsectiondata(NULL,"__DATA","swms",&n);const int c=(int)(n/sizeof *h);for(int i=0;i<c;i++)port_say_abi(h[i].fn,h[i].name);      // C 库的：“i” 全是一类参数，“fi” 先浮点后整数
    for(int i=0;i<nvn_doors;i++)port_say_abi(nvn_door(i),"s");
    if(a<40||b<40||c<40||a<c)      // 防的是整段没收到，不是数对不对：宿主层还在瘦（2026-12-25 一天里 b 从一千多到 181 再到 126），卡紧了反而好好的开不了机
        {fprintf(stderr,"[Windows] 登记表没收齐：%d %d %d\n",a,b,c);abort();}
}
