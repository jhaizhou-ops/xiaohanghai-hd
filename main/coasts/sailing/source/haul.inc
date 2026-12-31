// ---------- 自己调帆：开关和手 ----------
// 规则在 trim120.inc。右上角「自动帆」点一下变「手动帆」，罗盘上的帆就放开了：按住罗盘任何一处绕着转，帆跟着转几度就是几度；键盘 Q、E，手柄按住 LT 推右摇杆。罗盘以外照旧转镜头。
// 垫在帆底下的一圈，绿的一段吃得满风；转进绿里手上轻轻一顿，罗盘上头写着吃到几成。
-(BOOL)hauling:(NSPoint)u{return sea->trim120.live&&!hud->bare&&[self onRose:u];}
-(void)trimFlip{
    if(!sea||!hud)return;const bool on=!sea->trim120.hand;sea->takeTrim(on);handTrim(on);[self grasp];
    NSString *key=@(hand_word(ACT_HAUL));[hud say:!on?@"水手调帆　总在最好的角度":*hand_word(ACT_HAUL)?[NSString stringWithFormat:hand_now()==HAND_PAD?@"自己调帆　拖罗盘，或%@":@"自己调帆　拖罗盘，或用 %@",key]:@"自己调帆　拖着罗盘转" at:CGPointMake(self.sheet.width/2,self.sheet.height*.36) mark:0 of:0];hud->cueEnd+=1;
    [self refreshRoute];
}
-(void)trimBy:(float)by{                                    // 原版的单位，一圈 256
    auto &t=sea->trim120;if(!t.live)return;[self grasp];auto green=[&]{const float d=t.off();return d<=t.high&&d>=-t.low;};const bool was=green();sea->haulTrim(by);[hud haul];
    if(!was&&green())notch();
}
-(void)trimFrom:(NSPoint)a to:(NSPoint)b{                    // 手指绕着圆心走了多少，帆就转多少；太靠圆心时角度不作准，不算
    [hud mine];const CGPoint o=sv_dial(NULL);const double near=20*sv_scale();if(hypot(a.x-o.x,a.y-o.y)<near||hypot(b.x-o.x,b.y-o.y)<near)return;
    [self trimBy:-float(remainder(atan2(b.y-o.y,b.x-o.x)-atan2(a.y-o.y,a.x-o.x),2*M_PI)*128/M_PI)];
}
