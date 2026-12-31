// 认场景只看状态：港口和建筑该显示哪张城镇图由原程序自己算，装进哪张贴图记在来历账里（ui/logbook/bridge.c），这里按贴图序号去查。
static int harborPlate;
extern int lb_pic(uint64_t serial,int pack);
// 11 水边、12 街上、13 第三处景，0 不是城镇。每个图号只属于一座城的一处；11、12 是里斯本
static int sceneIdentify(uint64_t serial,int *pack) {
    int raw=lb_pic(serial,LB_TOWNGRP);
    *pack=PORT_LEGACY;
    if(raw==11||raw==12)return raw;
    for(int city=1;raw>2&&city<PORT_COUNT;city++)for(int k=0;k<3;k++)
        if(portSpec[city].raw[k]==raw){*pack=city;return 11+k;}
    if(raw>2&&raw<60){static uint64_t told;if(!(told>>raw&1)){told|=1ull<<raw;MLOG("[RED] 街景退回原版底图：第 %d 张城镇图没有对应的城",raw);}}
    return 0;
}
static BOOL lisbon_matches(uint64_t serial, uint64_t now) {
    int pack,plate=sceneIdentify(serial,&pack);
    int prevPlate=harborPlate;
    // Plate identity and facility identity are independent. Reuse the four
    // transition endpoints without treating a menu cursor as a scene change.
    int oldPack=townPack;
    harborPlate=plate;
    townPack=pack;
    BOOL leaving=ls_leaving(now);
    if(!harborPlate && leaving){
        townPack=oldPack;
        atomic_store(&portGap[now%8],now);
    }
    if(oldPack!=townPack)MLOG("[town] pack %d",townPack);
    int native=harborPlate;
    harborPlate=ls_resolve_place(native);
    // 标题比底图早一帧提交下一座建筑的菜单：画面没换之前沿用街上那一帧
    if(leaving && harborPlate==prevPlate && native!=(townPack?(int)portSpec[townPack].primary:11))atomic_store(&facilityLead[now%8],now);
    if(harborPlate!=prevPlate)MLOG("[port] plate %d",harborPlate);
    return harborPlate!=0;
}
