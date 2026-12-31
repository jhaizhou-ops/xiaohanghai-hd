// 输入层，见 input.h
#import "view.h"
#import <GameController/GameController.h>
#include <stdatomic.h>
#include <stdlib.h>
#include "input.h"
#include "pad_apple.h"
#include "display.inc"
static _Atomic int last=STAGE_FINGER?HAND_TOUCH:HAND_KEYS,fixed_=-2,turns,make_;      // make_：手柄哪一家，1 任天堂 2 索尼 0 别的
static const char *const KEEP="handFixed";
int hand_fixed(void){
    int f=atomic_load(&fixed_);if(f!=-2)return f;const char *e=getenv("HAND");      // HAND=0/1/2：测试时按某一种出图
    NSNumber *n=[NSUserDefaults.standardUserDefaults objectForKey:@(KEEP)];f=e?atoi(e):n?n.intValue:-1;if(f<-1||f>HAND_KEYS)f=-1;atomic_store(&fixed_,f);return f;
}
int hand_now(void){const int f=hand_fixed();return f>=0?f:atomic_load(&last);}
int hand_turns(void){return atomic_load(&turns);}
void hand_used(int kind){if(atomic_load_explicit(&last,memory_order_relaxed)==kind)return;const int was=hand_now();atomic_store(&last,kind);if(hand_now()!=was)atomic_fetch_add(&turns,1);}
void hand_fix(int kind){const int was=hand_now();atomic_store(&fixed_,kind);[NSUserDefaults.standardUserDefaults setObject:@(kind) forKey:@(KEEP)];if(hand_now()!=was)atomic_fetch_add(&turns,1);}
// ---------- 名字：全程序的键名只写在这张表里 ----------
static const char *const NAME[ACT_N][5]={                    // 键盘；手柄：别的（Xbox 的字母）、任天堂、索尼。要按住的写成半句话，键帽自己带着 ⟦ ⟧，用的地方不再套
    [ACT_SWAP]={"C","RT","ZR","R2"},[ACT_SPIN]={"Z C","LT RT","ZL ZR","L2 R2"},[ACT_TRIM]={"T","LT","ZL","L2"},[ACT_HAUL]={"Q E","按住 ⟦LT⟧ 推右摇杆","按住 ⟦ZL⟧ 推右摇杆","按住 ⟦L2⟧ 推右摇杆"},[ACT_DECK]={"U","↓","↓","↓"},[ACT_OMEN]={"I","↑","↑","↑"},
    [ACT_OK]={"↵","A","A","×"},[ACT_BACK]={"Esc","B","B","○"},[ACT_MAIN]={"X","X","X","□"},[ACT_SIDE]={"Y","Y","Y","△"},
    [ACT_PREV]={"Q","LB","L","L1"},[ACT_NEXT]={"E","RB","R","R1"},[ACT_MENU]={"Tab","≡","+","≡"},[ACT_DROP]={"退格","⧉","−","⧉"},
    [ACT_CHART]={"M","X","X","□"},[ACT_LOG]={"L","Y","Y","△"},[ACT_SPEED]={"V","RB","R","R1"},[ACT_PAUSE]={"空格","LB","L","L1"},[ACT_LOCK]={"C","RS","右摇杆","R3"},[ACT_VIEW]={"F","LS","左摇杆","L3"},
    [ACT_HELP]={"H","⧉","−","⧉"},[ACT_TOWN]={"P","A","A","×"},[ACT_CAST]={"↵","Y","Y","△"},[ACT_SET]={"Esc","≡","+","≡"},[ACT_STEER]={"← →","左摇杆","左摇杆","左摇杆"},[ACT_LOOK]={"拖动","右摇杆","右摇杆","右摇杆"},[ACT_RESUME]={"N","RB","R","R1"},[ACT_HUNT]={"J","A","A","×"},[ACT_MOOR]={"Z","按住 ⟦B⟧","按住 ⟦B⟧","按住 ⟦○⟧"},[ACT_AUTO]={"N","X","X","□"},[ACT_FAST]={"2","RB","R","R1"},[ACT_SKIP]={"3","Y","Y","△"}};
const char *hand_word(int act){if(act<0||act>=ACT_N)return "";const int h=hand_now();return h==HAND_TOUCH?"":NAME[act][h==HAND_KEYS?0:1+atomic_load(&make_)];}
int hand_act(const char *k){static const char L[]="ABXYLR+-";if(!k||!k[0])return -1;if(!strcmp(k,"−")||!strcmp(k,"－"))return ACT_DROP;if(!strcmp(k,"＋"))return ACT_MENU;if(!strcmp(k,"ZR"))return ACT_SWAP;if(k[1])return -1;for(int i=0;L[i];i++)if(L[i]==k[0])return i;return -1;}
// ---------- W A S D 当方向键 ----------
// 按下时换成了什么，抬起就照样换：半路按上 Shift，也不会有一个方向一直算按着
int hand_key(int code,int down,int plain){
    static const struct{int k,to;}K[4]={{13,126},{0,123},{1,125},{2,124}};static int held;
    for(int i=0;i<4;i++)if(K[i].k==code){if(down){if(!plain)return code;held|=1<<i;return K[i].to;}const int was=held>>i&1;held&=~(1<<i);return was?K[i].to:code;}return code;
}
// ---------- 手柄 ----------
static void(*sinks[4])(const HandPad*);static int nSink;static HandPad now_;
void hand_pad_to(void(*sink)(const HandPad*)){for(int i=0;i<nSink;i++)if(sinks[i]==sink)return;if(nSink<4)sinks[nSink++]=sink;}
static HandPad one(GCExtendedGamepad *g){
    HandPad p={dm_pad_face(g),g.leftThumbstick.xAxis.value,g.leftThumbstick.yAxis.value,g.rightThumbstick.xAxis.value,g.rightThumbstick.yAxis.value};
    #define ON(e,bit) if((e).isPressed)p.down|=bit;
    ON(g.leftShoulder,DM_BTN_L)ON(g.rightShoulder,DM_BTN_R)ON(g.leftTrigger,DM_BTN_ZL)ON(g.rightTrigger,DM_BTN_ZR)ON(g.buttonMenu,DM_BTN_PLUS)ON(g.buttonOptions,DM_BTN_MINUS)ON(g.leftThumbstickButton,DM_BTN_LS)ON(g.rightThumbstickButton,DM_BTN_RS)
    ON(g.dpad.left,DM_BTN_LEFT)ON(g.dpad.up,DM_BTN_UP)ON(g.dpad.right,DM_BTN_RIGHT)ON(g.dpad.down,DM_BTN_DOWN)
    #undef ON
    return p;
}
// 插着几只就合成一只：钮都算，杆子听推得多的那只。从前谁报数就整个照谁的来，手柄软件多造出来的那只没人碰，自己一抖就把手里这只清了零：船推不动、停不下，说话也点不掉（2026-12-29，Windows 上造出来过）
static void tell(HandPad p,GCExtendedGamepad *but){
    for(GCController *c in GCController.controllers){GCExtendedGamepad *g=c.extendedGamepad;if(!g||g==but)continue;const HandPad q=one(g);p.down|=q.down;if(hypotf(q.lx,q.ly)>hypotf(p.lx,p.ly))p.lx=q.lx,p.ly=q.ly;if(hypotf(q.rx,q.ry)>hypotf(p.rx,p.ry))p.rx=q.rx,p.ry=q.ry;}
    now_=p;for(int i=0;i<nSink;i++)sinks[i](&p);
}
void hand_again(void){dispatch_async(dispatch_get_main_queue(),^{for(int i=0;i<nSink;i++)sinks[i](&now_);});}
static void read_(GCExtendedGamepad *g){
    const HandPad p=one(g);
    const float still=.35f;if(p.down||fabsf(p.lx)>still||fabsf(p.ly)>still||fabsf(p.rx)>still||fabsf(p.ry)>still){      // 摇杆歪一点点不算动过
        NSString *c=g.controller.productCategory;const int now=getenv("HAND_MAKE")?atomic_load(&make_):dm_pad_labelled(g.controller)?1:[c containsString:@"Dual"]?2:0;if(atomic_exchange(&make_,now)!=now)atomic_fetch_add(&turns,1);hand_used(HAND_PAD);}      // 换了一家的手柄，键名也要重画
    tell(p,g);
}
static void hold(GCController *c){c.extendedGamepad.valueChangedHandler=^(GCExtendedGamepad *g,GCControllerElement *e){read_(g);};}
#if !TARGET_OS_IPHONE
// ---------- 鼠标右键：点一下退一层，按住拖转视角 ----------
// 触控板双指点按系统就报成右键；按住 Control 点，系统报的是左键带着 Control，这里一起认。谁眼下收键就递给谁：各层的 stageBack，没有返回的自己不动；转视角的 stageTurn 只有海面和海战有。
// 抬起才算点，按多久都只退一次；挪过那道坎就是拖，抬手不再退，挪回原处也不退；左键正按着的时候按下的不算。用过的事件都吃掉，不弹系统的菜单
@interface NSResponder(Back) -(void)stageBack;-(void)stageTurn:(NSPoint)by first:(BOOL)on; @end
static NSResponder *stageOf(NSWindow *w){NSResponder *r=w.firstResponder;while(r&&![r respondsToSelector:@selector(stageBack)])r=r.nextResponder;return r;}      // 眼下收键的那一层；不是游戏的窗口（资源包那几个问句）是空的
static NSEvent *arrows(NSEvent *e){                          // 输入框拿着焦点就是在打字：原样放过去
    NSWindow *w=e.window;if([w.firstResponder isKindOfClass:NSTextView.class]||!stageOf(w))return e;
    const BOOL down=e.type==NSEventTypeKeyDown;const int c=hand_key(e.keyCode,down,!(e.modifierFlags&(NSEventModifierFlagShift|NSEventModifierFlagCommand|NSEventModifierFlagControl|NSEventModifierFlagOption)));if(c==e.keyCode)return e;
    NSString *s=@[@"\uF702",@"\uF703",@"\uF701",@"\uF700"][c-123];return [NSEvent keyEventWithType:e.type location:e.locationInWindow modifierFlags:e.modifierFlags timestamp:e.timestamp windowNumber:e.windowNumber context:nil characters:s charactersIgnoringModifiers:s isARepeat:down&&e.isARepeat keyCode:c];
}
static NSEvent *rightHand(NSEvent *e){
    static NSPoint at,was;static BOOL left,right,ctrl,mine,turn,swung;const NSPoint p=e.locationInWindow;NSWindow *w=e.window;
    const NSEventType t=e.type;const BOOL down=t==NSEventTypeRightMouseDown||(t==NSEventTypeLeftMouseDown&&e.modifierFlags&NSEventModifierFlagControl),up=t==NSEventTypeRightMouseUp||(t==NSEventTypeLeftMouseUp&&ctrl);
    if(t==NSEventTypeRightMouseDragged||t==NSEventTypeLeftMouseDragged){      // 右键按着的时候左键也按下了，系统报哪一种都是在转视角：左键那一下还是点
        if(!mine||!turn)return ctrl||t==NSEventTypeRightMouseDragged?nil:e;const BOOL first=!swung;if(first&&hypot(p.x-at.x,p.y-at.y)<6)return nil;
        if(first)swung=YES,was=at,hand_used(HAND_KEYS);NSResponder *r=stageOf(w);if([r respondsToSelector:@selector(stageTurn:first:)])[r stageTurn:NSMakePoint(p.x-was.x,was.y-p.y) first:first];was=p;return nil;}
    if(!down&&!up){if(t==NSEventTypeLeftMouseDown)left=CGRectContainsPoint(w.contentView.frame,p),right=NO;else if(t==NSEventTypeLeftMouseUp)left=NO;return e;}
    NSResponder *r=stageOf(w);if(!r)return e;
    if(down){mine=CGRectContainsPoint(w.contentView.frame,p);if(!mine)return e;ctrl=t==NSEventTypeLeftMouseDown;right=turn=!left;swung=NO;at=p;return nil;}
    if(!mine)return e;const BOOL go=right&&!swung&&hypot(p.x-at.x,p.y-at.y)<6;mine=ctrl=right=turn=swung=NO;if(go){hand_used(HAND_KEYS);[r stageBack];}return nil;
}
#endif
void hand_listen(void){
    static int once;if(once)return;once=1;const char *e=getenv("HAND_MAKE");if(e)atomic_store(&make_,atoi(e)%3);      // HAND_MAKE=0/1/2：测试时按哪一家的手柄出图
    for(GCController *c in GCController.controllers)hold(c);
    NSNotificationCenter *n=NSNotificationCenter.defaultCenter;
    [n addObserverForName:GCControllerDidConnectNotification object:nil queue:NSOperationQueue.mainQueue usingBlock:^(NSNotification *x){hold(x.object);}];
    [n addObserverForName:GCControllerDidDisconnectNotification object:nil queue:NSOperationQueue.mainQueue usingBlock:^(NSNotification *x){tell((HandPad){0},((GCController*)x.object).extendedGamepad);if(!GCController.controllers.count)hand_used(STAGE_FINGER?HAND_TOUCH:HAND_KEYS);}];      // 拔了：它按着的都松开，提示换回去
#if !TARGET_OS_IPHONE
    [NSEvent addLocalMonitorForEventsMatchingMask:NSEventMaskKeyDown|NSEventMaskLeftMouseDown|NSEventMaskScrollWheel handler:^(NSEvent *e){hand_used(HAND_KEYS);return e;}];
    [NSEvent addLocalMonitorForEventsMatchingMask:NSEventMaskLeftMouseDown|NSEventMaskLeftMouseUp|NSEventMaskLeftMouseDragged|NSEventMaskRightMouseDown|NSEventMaskRightMouseUp|1ull<<NSEventTypeRightMouseDragged handler:^(NSEvent *e){return rightHand(e);}];
    [NSEvent addLocalMonitorForEventsMatchingMask:1ull<<NSEventTypeKeyDown|1ull<<NSEventTypeKeyUp handler:^(NSEvent *e){return arrows(e);}];
#endif
}
