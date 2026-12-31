// 伙伴升级的小纸签：窗口最上头的一层，城里、海上同一套，不接点按（只是图层，不是控件）。
// 只在城里街上、海面上空着的时候出：打着仗、摊着战报、翻着页、有人说话，都等着，收了场再出。一张三秒自己淡掉，被打断就停表，回来接着数。
// 一回最多三张往下排，再多的合成一句。升级是内核记的（ui/logbook/risen.h），原程序那张小签和那两句话都不出了
struct Risen97{CALayer *l;CGSize z;double age;};
static std::vector<Risen97> risen97;static CALayer *risenBox;
// 这三张签（升级、没存上、手上几件事）挂在海面视图自己的图层上，位置照 Mac 从左下角算。iPhone、iPad 的视图从左上角算，指示牌那些视图建的时候翻过，海面视图没翻：
// 签上下倒过来，“手上 2 件事”压在总督府招牌上，点得到的地方却还在底条上头（内测 某位玩家）。所以三张都挂在这一层里，这一层在 iOS 上翻过来。别再直接往 self.layer 上加
-(CALayer*)loft{
    static CALayer *l;if(!l){l=[CALayer layer];l.zPosition=898;
#if TARGET_OS_IPHONE
        l.geometryFlipped=YES;
#endif
    }
    if(l.superlayer!=self.layer)[self.layer addSublayer:l];if(!CGRectEqualToRect(l.frame,self.bounds)){[CATransaction begin];[CATransaction setDisableActions:YES];l.frame=self.bounds;[CATransaction commit];}return l;
}
-(int)risenRoom{                                           // 眼下能不能出：0 不能 1 城里街上 2 海面上
    if(static const char *const hold=getenv("RISEN_HOLD");hold&&access(hold,F_OK))return 0;      // 走查用：等这个文件出现再出
    if(!hud||titled||waking120||leaping||turning)return 0;if(townTask)return !core_street().hidden&&core_street().alphaValue>.99&&core_risen_street();
    return sea&&!engaged.load()&&!duty.up&&hud.unpaged?2:0;
}
-(void)risenShow{
    if(static const bool why=getenv("RISEN_WHY");why){static int b;if(++b%60==0&&core_risen_left())fprintf(stderr,"[升级签] 等着：海 %d 标题 %d 醒 %d 跳 %d 换 %d 城 %d 街藏 %d 淡 %.2f 街上 %d 仗 %d 页 %d 空 %d\n",sea!=nullptr,(int)titled,(int)waking120.load(),(int)leaping,(int)turning,townTask,(int)core_street().hidden,(double)core_street().alphaValue,core_risen_street(),(int)engaged.load(),duty.up,hud?(int)hud.unpaged:-1);}      // 走查用：为什么还没出
    static double was,calm;static int seen;const double now=CACurrentMediaTime(),dt=min(.1,now-was);was=now;const int room=[self risenRoom];
    if(!room){calm=now;if(risenBox&&risenBox.opacity>0){[CATransaction begin];[CATransaction setDisableActions:YES];fade97(risenBox,0);[CATransaction commit];}return;}
    if(risen97.empty()){
        const int n=core_risen_left();if(!n){seen=0;return;}if(n!=seen){seen=n;calm=now;return;}if(now-calm<.5)return;      // 停稳半秒，等一起升的都记完
        CoreRisen r[3];const int got=core_risen(r,3),more=core_risen_drop();const Screen on=[hud screen];const NSSize z=self.bounds.size;const double fit=z.width/on.w,back=self.window?self.window.backingScaleFactor:2;double u=on.ui;
        [CATransaction begin];[CATransaction setDisableActions:YES];
        if(!risenBox){risenBox=[CALayer layer];risenBox.zPosition=900;}if(risenBox.superlayer!=self.loft)[self.loft addSublayer:risenBox];risenBox.frame=self.bounds;
        CGPoint at=room==1?CGPointMake(on.w*.345,on.h*.36):CGPointMake(on.w*.5,on.h*.30);
        __block double wide=240;for(int i=0;i<got;i++){const CoreRisen one=r[i];dispatch_sync(sv_desk(),^{sv_screen(&on);wide=max(wide,sv_risenWide(&one));});}if(room==1)u=min(u,on.w*.385/wide);at.x-=(wide/2)*u;const double k=fit*u*back;      // 几张同宽，左边对齐。城里左右两列招牌当中只有这么宽，涨了五六样的（连升几级才有）等比缩一点
        for(int i=0;i<got+(more>0);i++){const CoreRisen one=i<got?r[i]:CoreRisen{};__block CGImageRef m=nil;__block CGSize s;dispatch_sync(sv_desk(),^{sv_screen(&on);sv_dusk(0);m=sv_risen(&one,i<got?0:more,wide,k,&s);});
            CALayer *l=[CALayer layer];l.contents=(__bridge id)m;CGImageRelease(m);l.opacity=0;l.bounds=CGRectMake(0,0,s.width*u*fit,s.height*u*fit);l.position=CGPointMake((at.x+(s.width/2-20)*u)*fit,z.height-(at.y+s.height*u/2)*fit);at.y+=(s.height-32)*u;[risenBox addSublayer:l];risen97.push_back({l,s,-.12*i});}
        fprintf(stderr,"[升级签] %s 出 %d 张，另有 %d 位\n",room==1?"城里":"海上",got,more);seen=0;[CATransaction commit];
    }
    [CATransaction begin];[CATransaction setDisableActions:YES];fade97(risenBox,1);
    for(auto &c:risen97){c.age+=dt;fade97(c.l,float(c.age<0?0:c.age<.2?c.age/.2:c.age<3?1:max(0.,1-(c.age-3)/.4)));}
    if(risen97.back().age>3.4){if(getenv("RISEN_WHY"))fprintf(stderr,"[升级签] 收了\n");for(auto &c:risen97)[c.l removeFromSuperlayer];risen97.clear();}
    [CATransaction commit];
}
// 城里没存上：海上那句条子被街景盖着，在最上头这一层挂一张，话是同一句（sv_unsaved）。街上空着就挂着，翻页、有人说话时先收起来；又存上了（账本报 0）自己淡掉
-(void)unsavedShow{
    static CALayer *l;static int put;static double seen,was;const double now=CACurrentMediaTime(),dt=min(.1,now-was);was=now;
    const int why=unsaved==1||unsaved==2?unsaved:0;if(!why&&!l)return;const bool room=[self risenRoom]==1;
    if(why&&room&&(put!=why||!l||l.superlayer!=self.loft)){
        const Screen on=[hud screen];const NSSize z=self.bounds.size;const double fit=z.width/on.w,back=self.window?self.window.backingScaleFactor:2;double u=on.ui;__block CGImageRef m=nil;__block CGSize s;
        dispatch_sync(sv_desk(),^{sv_screen(&on);sv_dusk(0);CGImageRelease(sv_saidSlip(sv_unsaved(why),.1,&s));});u=min(u,on.w*.385/(s.width-40));const double k=fit*u*back;dispatch_sync(sv_desk(),^{sv_screen(&on);sv_dusk(0);m=sv_saidSlip(sv_unsaved(why),k,&s);});
        [CATransaction begin];[CATransaction setDisableActions:YES];[l removeFromSuperlayer];l=[CALayer layer];l.zPosition=899;l.contents=(__bridge id)m;CGImageRelease(m);l.opacity=0;
        l.bounds=CGRectMake(0,0,s.width*u*fit,s.height*u*fit);l.position=CGPointMake(on.w*.345*fit,z.height-on.h*.30*fit);[self.loft addSublayer:l];[CATransaction commit];put=why;      /* 两列招牌当中，升级小签的正上方 */ seen=0;fprintf(stderr,"[没存上] 城里挂出来：%s\n",sv_unsaved(why).UTF8String);
    }
    if(!l)return;seen=min(1.,max(0.,seen+(why&&room?dt/.2:why?-1:townTask?-dt/.4:-1)));[CATransaction begin];[CATransaction setDisableActions:YES];fade97(l,float(seen));
    if(!why&&seen<=0){[l removeFromSuperlayer];l=nil;put=0;fprintf(stderr,"[没存上] 收了\n");}[CATransaction commit];
}
// 还没办完的事（内测 某位玩家：谁托过什么，过后没处查）：海上挂在日志底下（instruments.m 的 drawTools），城里挂在底条“情报”上头。手上有事才挂，点了翻开那一页；翻页、有人说话时先收起来
-(void)dueShow{
    int ready=0;const int n=core_due(&ready);if(hud&&(hud->dues!=n||hud->ready!=ready)){hud->dues=n;hud->ready=ready;hud.needsDisplay=YES;}
    static CALayer *l;static int put=-1;static double seen,was;static CGSize s;static double u;const double now=CACurrentMediaTime(),dt=min(.1,now-was);was=now;float x=0,y=0;
    const bool room=n&&[self risenRoom]==1&&core_rack(3,&x,&y);if(static const bool why=getenv("RISEN_WHY");why&&townTask)if(static int b;++b%30==0)fprintf(stderr,"[签] 街上：手上 %d，空着 %d，底条 %d\n",n,[self risenRoom],core_rack(3,&x,&y));
    if(!room&&!l)return;const Screen on=[hud screen];const NSSize z=self.bounds.size;const double fit=z.width/on.w;const int key=n*100+ready;
    static double wide;if(room&&(put!=key||!l||l.superlayer!=self.loft||wide!=z.width)){
        const double back=self.window?self.window.backingScaleFactor:2,k=fit*on.ui*back;u=on.ui;wide=z.width;__block CGImageRef m=nil;__block CGSize q;dispatch_sync(sv_desk(),^{sv_screen(&on);sv_dusk(0);m=sv_dueSlip(n,ready,k,&q);});s=q;
        [CATransaction begin];[CATransaction setDisableActions:YES];const bool fresh=!l||l.superlayer!=self.loft;if(fresh){[l removeFromSuperlayer];l=[CALayer layer];l.zPosition=898;l.opacity=0;seen=0;[self.loft addSublayer:l];}
        l.contents=(__bridge id)m;CGImageRelease(m);l.bounds=CGRectMake(0,0,s.width*u*fit,s.height*u*fit);[CATransaction commit];put=key;fprintf(stderr,"[签] 城里挂出来 %.4f %.4f：%d 件，能办 %d\n",x,y-(s.height-40)*u/2/on.h,n,ready);
    }
    const double w=(s.width-40)*u*fit,h=(s.height-40)*u*fit;[CATransaction begin];[CATransaction setDisableActions:YES];
    if(room){const double top=y*z.height-h-2*u*fit;l.position=CGPointMake(x*z.width,z.height-top-h/2);const double tall=max(h,on.tap*fit);core_due_box(x-w/2/z.width,(top+h-tall)/z.height,w/z.width,tall/z.height);}else core_due_box(0,0,0,0);
    seen=min(1.,max(0.,seen+(room?dt/.2:-dt/.1)));fade97(l,float(seen));if(!room&&seen<=0&&!townTask){[l removeFromSuperlayer];l=nil;}[CATransaction commit];
}
