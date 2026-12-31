// 标题：logo 和选单浮在活的海面上（opening.inc）。选单有哪几项、光标在哪由规则内核说（app/link.h 的 CoreTitle），这里只画、只报点了哪一项。
@interface TitleBoard:NSView{CALayer *logo,*bar,*nook,*card;SVTitle seen;Screen on;double wide;bool busy;}
-(void)show:(const CoreTitle&)t;
-(int)pick:(NSPoint)p;                                     // 窗口里的点落在第几项，-1 没有
@end
@implementation TitleBoard
STAGE_LAYER
#if TARGET_OS_IPHONE
-(UIView*)hitTest:(CGPoint)p withEvent:(UIEvent*)e{return nil;}
#else
-(NSView*)hitTest:(NSPoint)point{return nil;}
#endif
-(BOOL)wantsUpdateLayer{return YES;}
-(void)updateLayer{}
-(Screen)screen{static const char *const as=getenv("HUD_SCREEN");if(as)return screen_named(as);NSSize z=self.bounds.size;NSEdgeInsets e=self.safeAreaInsets;double k=self.window?self.window.backingScaleFactor:2;return screen_make(int(z.width*k),int(z.height*k),z.width,z.height,e.left,e.top,e.right,e.bottom,STAGE_FINGER);}
-(void)show:(const CoreTitle&)t{
    const double W=self.bounds.size.width,H=self.bounds.size.height;if(W<2||H<2)return;
    if(!logo){
        logo=[CALayer layer];bar=[CALayer layer];nook=[CALayer layer];card=[CALayer layer];bar.opacity=nook.opacity=card.opacity=0;[self.layer addSublayer:logo];[self.layer addSublayer:bar];[self.layer addSublayer:nook];[self.layer addSublayer:card];
        CGImageSourceRef f=CGImageSourceCreateWithURL((__bridge CFURLRef)[NSURL fileURLWithPath:@"../../ui/logbook/art/scene/logo.png"],nil);CGImageRef m=f?CGImageSourceCreateImageAtIndex(f,0,nil):nil;logo.contents=(__bridge id)m;if(m)CGImageRelease(m);if(f)CFRelease(f);
    }
    const Screen now=self.screen;const double fit=min(W/1920,H/1080),k=fit*(self.window?self.window.backingScaleFactor:2);
    SVTitle v;memset(&v,0,sizeof v);if(t.up){v.n=t.n;v.at=t.at;for(int i=0;i<t.n;i++){v.item[i].id=t.item[i].id;v.item[i].on=t.item[i].on;memcpy(v.item[i].name,t.item[i].name,48);}memcpy(v.note,t.note,sizeof v.note);memcpy(v.fresh,t.fresh,sizeof v.fresh);memcpy(v.version,t.version,sizeof v.version);
#ifdef PORT_GAME
        if(!v.note[0])if(const char *q=gpu_title_say())strlcpy(v.note,q,sizeof v.note);      // 手机在标题页停过，这回不画船：说一回（port/gpu/mtl.mm）
#endif
    }
    const bool turned=memcmp(&now,&on,sizeof now)||W!=wide;      // 全屏着换到缩放不同的屏上：像素一样多，点数变了，也要重排
    if(!turned&&!memcmp(&v,&seen,sizeof v))return;if(busy)return;on=now;wide=W;seen=v;
    // logo 宽占中间那块的一半多，画布多大它跟着多大，和以前标题图上的位置一样
    // 宽 1060 改了，instruments.m 的 sv_title 里那句话折行的宽也要跟着改
    const double s=max(now.w/1920,now.h/1080);CGImageRef art=(__bridge CGImageRef)logo.contents;const double w=1060*s*fit,h=art?w*CGImageGetHeight(art)/CGImageGetWidth(art):0;
    [CATransaction begin];[CATransaction setDisableActions:YES];logo.bounds=CGRectMake(0,0,w,h);logo.position=CGPointMake(W/2,H/2+(540-318)*s*fit);[CATransaction commit];
    if(!v.n)return;busy=true;
    dispatch_async(sv_desk(),^{
        sv_screen(&now);sv_dusk(0);CGImageRef m=sv_title(&v,0,k),c=sv_title(&v,1,k),f=sv_title(&v,2,k);const CGRect r=sv_titleFrame(0),q=sv_titleFrame(1),g=sv_titleFrame(2);const SVHit *any;const bool open=sv_titleHits(2,&any)>0;      // “有新版了”那张纸摊没摊开
        dispatch_async(dispatch_get_main_queue(),^{
            [CATransaction begin];[CATransaction setDisableActions:YES];self->bar.contents=(__bridge id)m;self->bar.frame=CGRectMake(r.origin.x*fit,H-(r.origin.y+r.size.height)*fit,r.size.width*fit,r.size.height*fit);
            self->nook.contents=(__bridge id)c;self->nook.frame=CGRectMake(q.origin.x*fit,H-(q.origin.y+q.size.height)*fit,q.size.width*fit,q.size.height*fit);
            if(open){self->card.contents=(__bridge id)f;self->card.frame=CGRectMake(g.origin.x*fit,H-(g.origin.y+g.size.height)*fit,g.size.width*fit,g.size.height*fit);}[CATransaction commit];CGImageRelease(m);CGImageRelease(c);CGImageRelease(f);
            [CATransaction begin];[CATransaction setAnimationDuration:open?.6:.25];self->card.opacity=open;[CATransaction commit];
            [CATransaction begin];[CATransaction setAnimationDuration:.8];self->bar.opacity=self->nook.opacity=1;[CATransaction commit];self->busy=false;
        });
    });
}
-(int)pick:(NSPoint)p{
    const double fit=min(self.bounds.size.width/1920,self.bounds.size.height/1080),x=p.x/fit,y=(self.bounds.size.height-p.y)/fit;const SVHit *h;int got=-1;if(!bar.opacity)return -1;
    for(int s=0;s<3;s++)for(int i=0,n=sv_titleHits(s,&h);i<n;i++)if(CGRectContainsPoint(h[i].r,CGPointMake(x,y)))got=h[i].pick;return got;
}
@end
