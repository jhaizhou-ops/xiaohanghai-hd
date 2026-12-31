// 换整副船壳的船，只此一张表：1–3 是三艘终极船（play/lantern），4 起是船厂卖的新船（play/shells）。次序进了存档，只许往后加。
// 骨架（零件名、桅、炮、关节）借 type 那一型的；mesh 是 model/legend/ 里的名字；metres 船模一格合几米；oars：桨照哪一型桨船的（船身槽位，16 是铁甲船），0 没有；covered：甲板有顶，值更的水手不画；shade：另烘了自己那份遮挡图（<名>_ao）
#pragma once
enum{KEEL_NONE,KEEL_RETURN,KEEL_DUTCH,KEEL_KING,KEEL_TURTLE,KEEL_PANOK,KEEL_GUANG,KEEL_JONG,KEEL_JOSE,KEEL_MUGHAL,KEEL_TUDOR,KEEL_NAU,KEEL_ACEH,KEEL_PASHA,KEEL_KIDD,KEEL_GHURAB,KEEL_ARMADA,KEEL_ALL,
    SHELL_OWN=KEEL_ALL,SHELL_LOOK=SHELL_OWN+5,SHELL_EASEL,SHELL_PEER,SHELLS=SHELL_PEER+5};      // 龟船 板屋船 广船 爪哇大船 圣何塞宝船 莫卧儿大船 都铎大舰 葡萄牙大黑船 亚齐大桨船 奥斯曼帕夏旗舰 冒险桨帆船 古拉布炮船 武装卡拉维尔
typedef struct{const char *mesh;int type;float metres;int oars,covered,shade;}Shell;
#define OWN_SHELL {"",29,1.25f,0,0,1}
static const Shell SHELL[SHELLS]={{0},{"return",29,2.15f,0},{"dutch",5,1.75f,0},{"king",15,2.f,0},{"turtle",28,1.22f,16,1,1},
    {"panok",28,1.15f,16,1,1},{"guang",29,1.42f,0,0,1},{"jong",29,1.45f,0,0,1},{"jose",15,1.6f,0,0,1},{"mughal",8,1.35f,0,0,1},{"tudor",15,1.5f,0,0,1},{"nau",4,1.3f,0,0,1},
    {"aceh",23,1.68f,0,0,1},{"pasha",22,1.5f,0,0,1},{"kidd",14,1.2f,13,0,1},{"ghurab",25,1.05f,0,0,1},{"armada",5,1.08f,0,0,1},
    // 玩家捏的船（forge/）：样子不在这张表里，照图纸现长，一格几米也问图纸。前五格是船队里的，后两格是船厂里正看着的、正在捏的，末五格（SHELL_PEER 起）是海上碰见的自家地方舰队、拖着的那几条
    OWN_SHELL,OWN_SHELL,OWN_SHELL,OWN_SHELL,OWN_SHELL,OWN_SHELL,OWN_SHELL,OWN_SHELL,OWN_SHELL,OWN_SHELL,OWN_SHELL,OWN_SHELL};
// 内核交给海面的船上标志字：低 16 位是原程序的。船壳号拆成两截，低两位占 16、17，高三位占 28–30；中间 18–27 是七件宝贝（goods.h）
static inline int shellBits(int shell){return (shell&3)<<16|(shell>>2&7)<<28;}
static inline int shellOf(int flags){const int s=(flags>>16&3)|(flags>>28&7)<<2;return s<SHELLS?s:0;}
// 船尾太高，后桅的三角帆会扎进船楼，造船时扔掉了，横帆顶在它的位子上（model/legend.py）：这几条的后桅，定成三角还是横帆，挂的都是这张横帆（内测 某位玩家：改成横帆，横帆反而没了）
static inline int aftSquare(int shell){return shell==KEEL_DUTCH||shell==KEEL_KING||shell==KEEL_JOSE;}
static inline int ownShell(int shell){return shell>=SHELL_OWN;}
static inline int legendOf(int flags){const int s=shellOf(flags);return s<=KEEL_KING?s:0;}      // 是哪艘终极船
