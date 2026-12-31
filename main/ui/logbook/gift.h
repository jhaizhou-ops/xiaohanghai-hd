// 剧情里亮出来的宝物卡片（原来是 80e20 画的旧小窗），和「得到了什么」那句话旁边的小图。原程序照旧摆它的窗口，画面侧认出那张贴图，换上这里画的。
static uint8_t *gfPix[2];static const int GF[2]={660,300};_Atomic int lbGiftVer[2];      // 卡片、小图各多大，和原程序那两张画布一样
void lb_gift_copy(int k,void *to){pthread_mutex_lock(&lbLock);memcpy(to,gfPix[k],GF[k]*GF[k]*4);pthread_mutex_unlock(&lbLock);}
static void gfItem(int id,CGFloat x,CGFloat y,CGFloat w,CGFloat h){CGImageRef m=art(F(@"real/item/%03d.webp",id));if(!m)return;const CGRect r=footed(m,x,y,w,h);pool(x+r.size.width*.03,y-3,r.size.width*.54,MAX(7,r.size.width*.085),HEX(0x2a1406,.55));image(m,r);}
static void gfCard(LBItem *t){                              // 一张羊皮纸：上面是东西，下面是它叫什么、有什么用
    const CGRect r=CGRectMake(34,26,592,600);sheet(r);const CGFloat a=78,b=582;
    gfItem(t->id,330,322,420,270);
    fit(zh(t->name),330,386,BRUSH,50,WINE,C_,480);NSString *u=zh(t->kindName);const CGFloat w=widthOf(u,KAI,22);text(u,330,420,KAI,22,SEPIA,C_);rule(a,412,330-w/2-16,412,HEX(0x8a6030,.45),1.2);rule(330+w/2+16,412,b,412,HEX(0x8a6030,.45),1.2);
    para([zh(t->text) stringByReplacingOccurrencesOfString:@"\n" withString:@""],a+4,434,496,112,25,35,INK);
    NSString *p=effect(t),*q=*t->post?F(@"相关职务　%@",zh(t->post)):@"";if(p.length)text(p,b,590,KAI,23,LEAF,R_);if(q.length)text(q,a,590,KAI,23,SEPIA,L_);
}
void logbook_gift(int k,LBItem *t){                         // k：0 卡片 1 小图。游戏线程来叫，画完才回去
    dispatch_sync(easel(),^{@autoreleasepool{
        const int n=GF[k];static CGContextRef own[2];CGContextRef was=cx;const CGFloat wasTight=tightK;if(!own[k]){CGColorSpaceRef s=CGColorSpaceCreateDeviceRGB();own[k]=CGBitmapContextCreate(NULL,n,n,8,n*4,s,(CGBitmapInfo)kCGImageAlphaPremultipliedLast);CGColorSpaceRelease(s);CGContextTranslateCTM(own[k],0,n);CGContextScaleCTM(own[k],1,-1);CGContextSetShouldSmoothFonts(own[k],false);}
        cx=own[k];tightK=1;CGContextClearRect(cx,CGRectMake(0,0,n,n));CGContextSaveGState(cx);if(k)gfItem(t->id,150,276,262,258);else gfCard(t);CGContextRestoreGState(cx);
        pthread_mutex_lock(&lbLock);if(!gfPix[k])gfPix[k]=malloc(n*n*4);memcpy(gfPix[k],CGBitmapContextGetData(cx),n*n*4);pthread_mutex_unlock(&lbLock);atomic_fetch_add(&lbGiftVer[k],1);cx=was;tightK=wasTight;}});
}
