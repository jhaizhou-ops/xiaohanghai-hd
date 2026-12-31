// 标题附录的规矩，照原程序：曲子和音效的编号（7a590、7a670）、摄影沙龙的点数（7836c）、谁的画能看（787e0）
#define MARKS (*AT(uint8_t**,0x549f38))                    // 跨存档的记录：+0x40 点数，+0x42 谁的另外几张买过，+0x4e 谁的来历买过
#define MUSIC (*AT(void**,0x549900))
void lb_tune(int i){
    CALL(void,0x130590,void*,int)(MUSIC,0);CALL(void,0x1316a0,void*)(MUSIC);if(i<0)return;
    if(i<24)tuneAsk=1,CALL(void,0x1302b0,float,void*,int,int,int)(0,MUSIC,i+2,0,1),tuneAsk=-1;else CALL(void,0x130430,float,void*,int,int,int)(0,MUSIC,AT(int*,0x408a80)[i-24],1,1);
}
void lb_noise(int i){lb_tune(-1);if(!(CALL(int,0x131a10,void*)(MUSIC)&255))CALL(void,0x130430,float,void*,int,int,int)(0,MUSIC,i==58?0x47:i==59?0x4c:i,2,1);}
static const char *const BLANK[42]={[1]="结束",[2]="乘风",[5]="印度之风",[11]="阿拉伯的城市",[12]="非洲的城市",[13]="印度的城市",[14]="东南亚的部落",[15]="中国的城市",[16]="日本的城市",[17]="新大陆的城市",[21]="真正的宝物",[23]="标题",[24]="激情的火焰",[25]="拉斐尔",[27]="丽璐和卡米尔",[32]="快乐的伙伴",[40]="巨大胜利"};
const char *lb_song(int i,int *ours){const char *s=CALL(const char*,0x8e9c0,int)(0x101f+i);*ours=!*s&&BLANK[i];return *ours?BLANK[i]:s;}   // 简体原文这几首名字是空的，照繁体版补上
static void songHall(void){logbook_songs();CALL(void,0x131670,void*)(MUSIC);LOG("[附录] 音乐厅");}   // 收场以后标题那个循环自己把标题曲续上
static const char *const AGES[70]={                          // 年龄、身高、星座：简体原文只剩一条，照繁体版补齐
    "17岁 167cm 双鱼座","27岁 185cm 巨蟹座","16岁 158cm 狮子座","23岁 162cm 双子座","25岁 178cm 天蝎座","25岁 176cm 双子座","19岁 166cm 摩羯座",
    "19岁 179cm 双鱼座","18岁 180cm 处女座","68岁 161cm 水瓶座","17岁 165cm 射手座","20岁 170cm 摩羯座","16岁 172cm 天秤座","53岁 172cm 双子座",
    "25岁 175cm 天蝎座","19岁 173cm 金牛座","21岁 170cm 双鱼座","19岁 196cm 金牛座","20岁 177cm 白羊座","37岁 184cm 狮子座","19岁 178cm 金牛座",
    "22岁 178cm 摩羯座","41岁 169cm 水瓶座","22岁 179cm 白羊座","26岁 179cm 白羊座","16岁 164cm 双子座","39岁 174cm 巨蟹座","17岁 163cm 蝎子座",
    "14岁 152cm 处女座","17岁 177cm 摩羯座","22岁 169cm 巨蟹座","26岁 174cm 水瓶座","22岁 167cm 白羊座","20岁 165cm 金牛座","17岁 161cm 双子座",
    "狮子座","22岁 176cm 射手座","17岁 168cm 天秤座","13岁 154cm 摩羯座","24岁 179cm 双鱼座","48岁 摩羯座","42岁 天秤座",
    "36岁 处女座","46岁 狮子座","31岁 水瓶座","34岁 205cm 处女座","40岁 巨蟹座","49岁 摩羯座","40岁 双鱼座",
    "39岁 双鱼座","32岁 天秤座","41岁 射手座","46岁 水瓶座","33岁 白羊座","35岁 双子座","32岁 射手座",
    "22岁 179cm 射手座","22岁 177cm 处女座","28岁 天秤座","70岁 157cm","一切不详","19岁","21岁 175cm",
    "17岁 164cm","20岁","19岁 164cm 摩羯座","30岁 160cm","32岁 177cm","47岁","16岁",
};
void lb_sitter(int i,LBSitter *s){
    memset(s,0,sizeof *s);const int *row=AT(int*,0x408170)+i*3;const char **n=CALL(const char**,0x1795b0,int)(row[0]);const uint8_t bit=1<<(i&7);
    cp(s->name,sizeof s->name,CALL(const char*,0xe3c40,const char*,const char*,const char*)(n[0],n[2],n[1]));
    s->more=row[1];s->first=row[2];s->points=*(uint16_t*)(MARKS+0x40);s->known=(MARKS[i/8+0x4e]&bit)!=0;s->open=(MARKS[i/8+0x42]&bit)!=0;
    if(s->known){s->age=AGES[i];cp(s->story,sizeof s->story,CALL(const char*,0x8e9c0,int)(0xf93+i));}
}
int lb_sitter_buy(int i,int extra){                        // 来历 1 点；另外的画，有几张就是几点再加一
    const int cost=extra?AT(int*,0x408170)[i*3+1]+1:1;if(*(uint16_t*)(MARKS+0x40)<cost)return 0;
    MARKS[i/8+(extra?0x42:0x4e)]|=1<<(i&7);CALL(void,0x7be60,void*,int)(MARKS,cost);LOG("[附录] %d 号%s，花 %d 点",i,extra?"另外的画":"来历",cost);return 1;
}
static void (*oldRest)(int,int*);static void rest(int ticks,int *key){if(key&&under(0x76fa0,0x771a8))*key=logbook_album_rest(ticks);else oldRest(ticks,key);}   // 等几拍或者一个键：照相馆放映时要看见返回签
static void salon(const uint8_t *won){                      // 有些人的来历，通关过就白送
    if(won[0]||won[1]||won[2]||won[3])MARKS[0x55]|=0x40;if(won[4]||won[5]||won[6]){MARKS[0x52]|=0x20;MARKS[0x54]|=0x81;MARKS[0x56]|=0x20;}
    logbook_salon();LOG("[附录] 摄影沙龙");
}
