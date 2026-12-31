#pragma once
// 家里架子上摆得出哪几件：七件珍宝看赌场那本账，怪鱼、大墨鱼、鲨鱼、白鲸看战利品墙那几位，霸者之证看有没有一张找到了、归在自己仓库里（归属 0；5、6 是没主，别家先找到的也不算）。送给伴侣的那件跟着人走，格子空着
static int hpHave(void){const int gift=love_gift();int have=(int)(casino_have()&~(gift<0?0:1u<<gift))|(int)(*trophies()>>24&15)<<7;for(int i=0;i<231;i++)if(ITEM(i)[0x2b]==8&&TAKEN(i)&&!ownerOf(i).kind)have|=1<<11;return have;}
static int loveWaits(void);                                 // 有没有一幕等着在家里演，见 watch.h
static int hpFull(void){return casino_due(0);}              // 七件齐了，人都请得来
// 最后一桌：坐到离桌，开场那段话听完了记下来，往后推门直接进屋。散场那一屏化完才算收桌，不然牌桌的画面没人放
static void hpLast(void){if(!hpFull())return;const int met=home_met();if(casino_last(home_site(),(unsigned)hpHave(),met)&&!met){home_meet();saveSoon=1;}
    for(int i=0;i<90&&casino_showing()&&lb_pump();i++);atomic_store(&lbOpen,0);}
static void hpTell(CoreBooks *b){if(!hp.has)return;proofTell(b);const HomeMore m=homeMore();b->homeLevel=home_level();b->homeOwed=m.owed;{const uint8_t *y=hp.on?hpDyn(hp.city):hp.dyn;b->homeDev=*(const uint16_t*)(y+0x1e);b->homeArms=*(const uint16_t*)(y+0x20);}b->homeHave=hpHave();{const int g=love_gift();const LoveLine *l=love_line(love_mate());if(g>=0&&l&&casino_have()>>g&1){b->homeGift=g+1;snprintf(b->homeMate,sizeof b->homeMate,"%s",l->mate);}}b->homeTable=hpFull()&&home_met();b->homeCall=loveWaits()||casino_due(home_met());utf8(b->homeName,sizeof b->homeName,home_name());}
// 日志的宝物页：赌场赢来的七件排在最前头，只给看（内测 某位玩家：赢了金碗，收下以后哪儿都找不到）。它们不在原版的宝物表里，号从 LB_HEIR 起，次序同 gems.h；bonus 记送没送人
static void heirs(void){
    const unsigned have=casino_have();const int gift=love_gift();const LoveLine *l=love_line(love_mate());
    for(int i=0;i<GEM_ALL;i++)if(have>>i&1){LBItem *t=&lb.items[lb.nItems++];char s[200];memset(t,0,sizeof *t);t->id=LB_HEIR+i;t->skill=0x18;t->owner=-1;t->bonus=gift==i;gbk(t->name,sizeof t->name,GEM_NAME[i]);gbk(t->kindName,sizeof t->kindName,"赌场赢来的");snprintf(s,sizeof s,"%s。",GEM_FROM[i]);gbk(t->text,sizeof t->text,s);
        const char *home=home_name();char at[48];utf8(at,sizeof at,home);if(gift==i&&l)snprintf(s,sizeof s,"在%s身上",l->mate);else if(home)snprintf(s,sizeof s,"%s，家里的架子上",at);else snprintf(s,sizeof s,"船上");gbk(t->holder,sizeof t->holder,s);}
}
