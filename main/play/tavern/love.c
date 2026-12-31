// 见 love.h。步子只往前走，不倒退：
//   0 没开头　1 托了第一样　2 第一样在手　3 托了后两样（拿到哪样记在 got）　4 两样都在手　5 约了下次　6 表白了，等人指路　7 去赌场　8 答应了　9 上了船　10 成亲　11 做了一辈子的朋友（只有两条线里没被定下的那条走到这里）
#include "love.h"
#include "../../app/sidebook.h"
#include "../homeport/ranks.h"
#include <string.h>
#include "lines.inc"
enum{LOVE_ST_NONE,LOVE_ST_ASK1,LOVE_ST_HAVE1,LOVE_ST_ASK2,LOVE_ST_HAVE2,LOVE_ST_DATE,LOVE_ST_TOLD,LOVE_ST_GEM,LOVE_ST_SWORN,LOVE_ST_ABOARD,LOVE_ST_WED,LOVE_ST_PAL};
enum{LOVE_VERSION=1,LOVE_LATE=6,LOVE_KNOWS=8};             // got 里：后两样都到手；这一位已经知道他定下了别人
static const LoveBook loveNone={.version=LOVE_VERSION};static LoveBook loveBk[2]={{.version=LOVE_VERSION},{.version=LOVE_VERSION}};
int loveTurn;
int love_on(void){static int on=-1;if(on<0){const char *s=getenv("LOVE");on=!(s&&*s=='0');}return on;}   // 开着（作者 2026-12-24 定）。LOVE=0 关掉，只给测试
const LoveLine *love_line(int id){return id>=0&&id<LOVE_LINES?&loveLines[id]:NULL;}
int love_id(int hero,int line){return hero<0||hero>6?-1:!line?hero:line==1&&hero==1?7:-1;}
LoveBook love_book(int line){return loveBk[line];}
void love_set(int line,LoveBook b){loveBk[line]=b.version==LOVE_VERSION&&b.step>=0&&b.step<=LOVE_ST_PAL&&b.hero>=0&&b.hero<=7?b:loveNone;}
static int loveTaken(void){for(int i=0;i<2;i++)if(loveBk[i].step>=LOVE_ST_SWORN&&loveBk[i].step<=LOVE_ST_WED)return i;return -1;}      // 定下了第几条，还没有是 -1。两条的先后只看这一处
int love_mate(void){const int i=love_on()?loveTaken():-1;return i<0?-1:love_id(loveBk[i].hero-1,i);}
static LoveBook *bookOf(const LoveNow *w){return &loveBk[w->line];}
static int lovePal(const LoveNow *w){const int i=loveTaken();return i>=0&&i!=w->line;}      // 定下的是另一位：这一条往友谊走
static const LoveLine *loveAt(const LoveNow *w){return love_on()&&(!bookOf(w)->hero||bookOf(w)->hero==w->hero+1)?love_line(love_id(w->hero,w->line)):NULL;}
static int spotOfLine(const LoveLine *l){return l->place?l->place:LP_TAVERN;}
static const char *spotName(const LoveLine *l){return l->place==LP_DOCK?"码头":"酒馆";}
static int loveRipe(const LoveNow *w,const LoveLine *l){return !w->away&&w->years>=l->years&&(!l->story||w->ready)&&(spotOfLine(l)!=LP_TAVERN||(l->bust>=0?w->tier>=2:bookOf(w)->meet>=LOVE_MEET));}      // 能不能开头
int love_next(const LoveNow *w){
    const LoveLine *l=loveAt(w);if(!l||w->away)return -1;const LoveBook *b=bookOf(w);const int with=w->place==spotOfLine(l)&&w->town==l->town,dock=w->place==LP_DOCK,pal=lovePal(w),rested=w->day-b->since>=LOVE_REST;
    if(pal&&with&&!(b->got&LOVE_KNOWS)&&b->step<LOVE_ST_SWORN&&(b->step||loveRipe(w,l)))return !b->step?LS_NEW:b->step<LOVE_ST_TOLD?LS_HEARD:LS_TOLD;      // 先当面把话说开，再接着办没办完的事
    if(pal&&b->step>=LOVE_ST_DATE)return b->step<LOVE_ST_SWORN&&with&&rested?LS_PAL:-1;      // 事都办完了，隔些日子再来：不表白，也不求婚
    switch(b->step){
        case LOVE_ST_NONE:return with&&loveRipe(w,l)?LS_OPEN:-1;
        case LOVE_ST_ASK1:return dock&&w->town==l->task[0].town?LS_GOT0:-1;
        case LOVE_ST_HAVE1:return with?LS_BACK1:-1;
        case LOVE_ST_ASK2:for(int i=1;i<3;i++)if(dock&&w->town==l->task[i].town&&!(b->got>>i&1))return i==1?LS_GOT1:LS_GOT2;return -1;
        case LOVE_ST_HAVE2:return with?LS_BACK2:-1;
        case LOVE_ST_DATE:return with&&rested?LS_LAST:-1;
        case LOVE_ST_TOLD:if(!(w->gems>>l->gem&1))return with?LS_TIP:-1;return with&&w->day>b->since?LS_VOW:-1;   // 珍宝早就赢到手了：不用谁来指路，也别表白当天就求婚
        case LOVE_ST_GEM:return with&&w->gems>>l->gem&1?LS_VOW:-1;
        case LOVE_ST_SWORN:return LS_ABOARD;
        case LOVE_ST_ABOARD:return w->place==LP_HOME&&w->home>=LOVE_HOME?LS_WED:-1;
    }
    return -1;
}
void love_done(const LoveNow *w,int scene){
    if(!loveAt(w)||scene!=love_next(w))return;LoveBook *b=bookOf(w);   // 只认眼下该演的那一幕，重复叫不会多走一步
    if(scene==LS_NEW||scene==LS_HEARD||scene==LS_TOLD)b->got|=LOVE_KNOWS;else if(scene==LS_PAL)b->step=LOVE_ST_PAL;
    else if(scene==LS_GOT1||scene==LS_GOT2){b->got|=scene==LS_GOT1?2:4;if((b->got&LOVE_LATE)==LOVE_LATE)b->step=LOVE_ST_HAVE2;}else b->step=scene==LS_VOW?LOVE_ST_SWORN:b->step+1;
    b->since=w->day;b->hero=w->hero+1;
}
void love_visit(const LoveNow *w){                         // 同一天里进进出出只算一回
    const LoveLine *l=loveAt(w);if(!l||w->away)return;LoveBook *b=bookOf(w);if(b->step||l->bust>=0||spotOfLine(l)!=LP_TAVERN||w->place!=LP_TAVERN||w->town!=l->town||w->years<l->years||b->meet>=LOVE_MEET||(b->meet&&b->met==w->day))return;b->meet++;b->met=w->day;b->hero=w->hero+1;
}
const char *love_again(const LoveNow *w){
    const LoveLine *l=loveAt(w);if(!l||w->away||w->place!=LP_TAVERN||spotOfLine(l)!=LP_TAVERN||w->town!=l->town||love_next(w)>=0)return NULL;const int pal=lovePal(w);
    switch(bookOf(w)->step){case LOVE_ST_ASK1:return l->again[0];case LOVE_ST_ASK2:return l->again[1];case LOVE_ST_DATE:return pal?NULL:l->again[2];case LOVE_ST_GEM:return pal?NULL:l->again[3];}return NULL;
}
static const struct{int id;const char *name;}loveTowns[]={{0,"伦敦"},{2,"阿姆斯特丹"},{7,"斯德哥尔摩"},{11,"里斯本"},{15,"热那亚"},{18,"威尼斯"},{19,"雅典"},{22,"伊斯坦布尔"},{24,"贝鲁特"},{25,"亚历山大"},{29,"圣乔治"},{34,"索法拉"},{36,"莫桑比克"},{38,"巴士拉"},{41,"霍尔木兹"},{42,"卡利卡特"},{47,"马六甲"},{49,"马尼拉"},{50,"雅加达"},{54,"杭州"},{55,"泉州"},{57,"汉城"},{58,"长崎"},{59,"大阪"},{60,"那霸"},{61,"哈瓦那"},{62,"圣多明尼各"},{65,"委拉克鲁斯"},{67,"波托韦洛"},{87,"阿布哈兹"}};
const char *love_town(int id){for(unsigned i=0;i<sizeof loveTowns/sizeof *loveTowns;i++)if(loveTowns[i].id==id)return loveTowns[i].name;return NULL;}
const LoveWish *love_wish(const LoveNow *w){const LoveLine *l=loveAt(w);return l&&!bookOf(w)->step&&l->bust>=0&&w->tier==1?&l->wish:NULL;}
static const char *const loveShore[6]={"纳尔维克","卡里比布","鳕角","孟特维的亚","塔希提","海南"};      // 能买下做大本营的六处，次序同 ranks.h 的 HSITE
static const char *const loveShoreBy[6]={"奥斯陆以北","罗安达以南","哈瓦那东北","伯南布哥西南","太平洋当中","澳门西南"};      // 各在哪儿：照着旁边那座城说
const char *love_shore(int k,int by){return by?loveShoreBy[k]:loveShore[k];}
static int loveCost(int from){long long n=0;for(int i=from;i<=LOVE_HOME;i++)n+=HRANK[i].cost;return (int)(n/10000);}      // 从第几级盖到能办婚礼那一级，一共几万金币
int love_todo(const LoveNow *w,LoveTodo to[3],char next[LOVE_NEXT]){
    const LoveLine *l=loveAt(w);*next=0;if(!l)return -1;const LoveBook *b=bookOf(w);if(!b->step&&((l->story&&!w->ready)||!(spotOfLine(l)!=LP_TAVERN?loveRipe(w,l):l->bust>=0?w->tier:b->meet)))return -1;const char *home=love_town(l->town),*spot=spotName(l);int n=0;
    #define SAY(...) snprintf(next,LOVE_NEXT,__VA_ARGS__)
    #define GO(t,p,x) to[n++]=(LoveTodo){t,p,x,0}
    if(w->away&&b->step<LOVE_ST_WED)SAY(l->who==12?"%s为了库恩商会的事走了。打垮或者收编库恩商会，他就会回来，到时候再接着办。":"%s不在船上。等人回来了，再接着办。",l->mate);      // 丽璐和卡米尔在雅加达闹翻，他会离开一阵
    else if(lovePal(w)&&b->step>=LOVE_ST_DATE&&b->step<LOVE_ST_SWORN){      // 等着去看这位朋友
        const int left=b->got&LOVE_KNOWS?LOVE_REST-(w->day-b->since):0;GO(l->town,spot,l->mate);if(left>0)SAY("过 %d 天再去%s的%s看%s。",left,home,spot,l->mate);else SAY("去%s的%s看看%s。",home,spot,l->mate);
    }else switch(b->step){
        case LOVE_ST_NONE:{                                // 还没开头：想要的东西去哪儿拿；拿到了、见够了，回酒馆去
            const LoveWish *q=love_wish(w);if(q&&!w->held){for(int i=0;i<3&&q->step[i].place;i++)GO(q->step[i].town,q->step[i].place,q->step[i].what);SAY("%s想要%s。拿到以后，回%s的%s，请%s喝一杯。",l->mate,q->name,home,spot,l->mate);break;}
            GO(l->town,spot,l->mate);if(q)SAY("%s在手里了。回%s的%s，请%s喝一杯。",q->name,home,spot,l->mate);else if(w->years<l->years)SAY("再过 %d 年，去%s的%s看%s。",l->years-w->years,home,spot,l->mate);
            else if(l->bust<0&&spotOfLine(l)==LP_TAVERN&&b->meet<LOVE_MEET)SAY("过一天，再去%s的%s坐坐。",home,spot);else SAY("去%s的%s，%s有话想说。",home,spot,l->mate);}break;
        case LOVE_ST_ASK1:GO(l->task[0].town,"码头",l->task[0].what);SAY("去%s的码头，找%s，再回%s的%s。",love_town(l->task[0].town),l->task[0].what,home,spot);break;
        case LOVE_ST_ASK2:for(int i=1;i<3;i++){GO(l->task[i].town,"码头",l->task[i].what);to[n-1].done=b->got>>i&1;}
            if(!(b->got&LOVE_LATE))SAY("去%s的码头找%s，去%s的码头找%s，再一起带回%s的%s。",love_town(l->task[1].town),l->task[1].what,love_town(l->task[2].town),l->task[2].what,home,spot);
            else{const LoveTask *t=&l->task[b->got&2?2:1];SAY("还差%s，在%s的码头。找到以后，回%s的%s。",t->what,love_town(t->town),home,spot);}break;
        case LOVE_ST_HAVE1:case LOVE_ST_HAVE2:GO(l->town,spot,l->mate);SAY("东西都齐了，回%s的%s找%s。",home,spot,l->mate);break;
        case LOVE_ST_DATE:{const int left=LOVE_REST-(w->day-b->since);GO(l->town,spot,l->mate);if(left>0)SAY("过 %d 天再去%s的%s看%s。这回什么都不用带。",left,home,spot,l->mate);else SAY("去%s的%s看%s。这回什么都不用带。",home,spot,l->mate);}break;
        case LOVE_ST_TOLD:GO(l->town,spot,l->mate);if(w->gems>>l->gem&1)SAY("%s已经在手里。改天带着它，再去%s的%s找%s。",l->gemName,home,spot,l->mate);else SAY("回%s的%s找%s，那儿有人知道求婚该带什么、去哪儿拿。",home,spot,l->mate);break;
        case LOVE_ST_GEM:if(w->gems>>l->gem&1){GO(l->town,spot,l->mate);SAY("带着%s，回%s的%s找%s。",l->gemName,home,spot,l->mate);}else{GO(l->gemTown,"酒馆里的赌桌",l->gemName);SAY("去%s的酒馆，选“去赌桌”。把对手的钱赢光，他会押上%s，再赢一把就归你。拿到以后，回%s的%s找%s。",love_town(l->gemTown),l->gemName,home,spot,l->mate);}break;
        case LOVE_ST_SWORN:case LOVE_ST_ABOARD:
            if(!w->home)SAY("买一处海岸做大本营，盖到 %d 级，就能办婚礼。图上这六处能买，要自己开过去停靠。买下 %d 万金币，盖到 %d 级再花 %d 万。一生只能买一处。",LOVE_HOME,loveCost(1)-loveCost(2),LOVE_HOME,loveCost(2));
            else if(w->home<LOVE_HOME)SAY("%s已经在船上。你的大本营在%s，现在 %d 级，盖到 %d 级就能办婚礼，还要花 %d 万金币。开回去停靠，点“动工”接着盖。",l->mate,loveShore[w->site],w->home,LOVE_HOME,loveCost(w->home+1));
            else SAY("%s的大本营够 %d 级了。开回去停靠，点“自己家”，就能办婚礼。",loveShore[w->site],LOVE_HOME);break;
        case LOVE_ST_WED:SAY("%s和你成了亲，在船上。",l->mate);break;
        case LOVE_ST_PAL:SAY("%s是一辈子的朋友，有空常去%s的%s看看。",l->mate,home,spot);break;
    }
    #undef SAY
    #undef GO
    return n;
}
int love_gift(void){const LoveLine *l=love_line(love_mate());return l?l->gem:-1;}
int love_host(const LoveNow *w){const LoveLine *l=loveAt(w);return l&&l->male&&w->place==LP_TAVERN&&w->town==l->town&&w->years>=l->years&&bookOf(w)->step<LOVE_ST_SWORN?300+w->hero:-1;}
int love_aboard(void){return love_mate()>=0;}
int love_wed(void){return love_mate()>=0&&loveBk[loveTaken()].step>=LOVE_ST_WED;}
// ---- 跟着存档走（app/sidebook.h）----
static const char *const loveFile[2]={"love","love2"};
void love_slot_saved(int slot){if(love_on())for(int i=0;i<2;i++){const LoveBook *b=&loveBk[i];side_save(loveFile[i],slot,b,b->step||b->meet||b->got?sizeof *b:0);}}      // 没开始就不留前一位的
void love_slot_none(void){loveBk[0]=loveBk[1]=loveNone;}
void love_slot_loaded(int slot){
    love_slot_none();if(love_on())for(int i=0;i<2;i++){LoveBook b;const long n=side_load(loveFile[i],slot,&b,sizeof b);
        if(n==sizeof b)love_set(i,b);else if(n>=0)fprintf(stderr,"[爱情线] 第 %d 格的%s记录坏了，当作没开始\n",slot+1,i?"第二条":"");}
}
