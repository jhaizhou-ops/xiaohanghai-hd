// 海图上发现过的地方画什么：山、名胜、出钱盖的奇观各一个小记号，和城、营帐同一套笔法（ui/logbook/marks.h）；城里有看过的遗迹，城的右上角添一对断柱。由 instruments.m 引入
enum{SPOT_CITY,SPOT_CAMP,SPOT_PEAK,SPOT_SITE,SPOT_WONDER};     // SVPort 的 kind
static void sightSign(CGFloat x,CGFloat y,CGFloat k,int kind){
    const CGFloat was=tightK;y=YY(y);tightK=1;const Ink o=HEX(0x2e1c10,1),w=HEX(0xfaeecb,1),sh=HEX(0xd3b57c,1);CGContextSaveGState(cx);CGContextTranslateCTM(cx,x,y);CGContextScaleCTM(cx,k,k);
    CGContextSaveGState(cx);CGContextScaleCTM(cx,1,.26);box(CGRectMake(-17,28,36,16),8,HEX(0x2a1608,.34));CGContextRestoreGState(cx);
    if(kind==SPOT_PEAK){                                     // 山：背光的一面压暗，山头一顶雪
        CGPoint b[3]={{2,9},{11,-7},{20,9}},a[3]={{-19,9},{-3,-18},{13,9}},d[4]={{-3,-18},{13,9},{1,9},{-1,-6}},s[7]={{-3,-18},{-8.4,-9},{-5.4,-10.6},{-3.4,-7.6},{-1,-10.6},{0.8,-8},{2.4,-9}};
        shape(b,3,HEX(0xb89a68,1),o,1.2);shape(a,3,HEX(0xcdb07a,1),o,1.4);shape(d,4,HEX(0x9a7a4c,1),HEX(0x9a7a4c,1),.2);shape(s,7,HEX(0xfffaf0,1),o,1);CGPoint e[3]={{-19,9},{-3,-18},{13,9}};ink(o,1.4);CGContextBeginPath(cx);CGContextAddLines(cx,e,3);CGContextClosePath(cx);CGContextStrokePath(cx);
    }else{                                                   // 名胜：三根柱子一道山花；奇观再插一面旗
        const Ink top=kind==SPOT_WONDER?HEX(0xe2b04a,1):sh;CGPoint t[3]={{-16,-6},{0,-17},{16,-6}};slab(-17,6,34,4,w,o,1.3);for(int i=0;i<4;i++)slab(-14+i*8,-6,4,12,w,o,1.1);shape(t,3,top,o,1.4);
        if(kind==SPOT_WONDER){rule(0,-17,0,-31,o,1.8);CGPoint f[4]={{0,-31},{13,-28.5},{10,-26},{0,-23.5}};shape(f,4,HEX(0xa8261f,1),o,1);}
    }
    CGContextRestoreGState(cx);tightK=was;
}
static void ruinSign(CGFloat x,CGFloat y,CGFloat k){          // 断柱
    const CGFloat was=tightK;y=YY(y);tightK=1;const Ink o=HEX(0x2e1c10,1),w=HEX(0xfaeecb,1);CGContextSaveGState(cx);CGContextTranslateCTM(cx,x,y);CGContextScaleCTM(cx,k,k);
    CGPoint a[5]={{-8,8},{-8,-9},{-5.6,-7},{-3,-10},{-3,8}},b[5]={{2,8},{2,-2},{4.4,-4},{7,-1},{7,8}};shape(a,5,w,o,1.4);shape(b,5,w,o,1.4);slab(-10,7,20,3.4,HEX(0xe2b04a,1),o,1.2);CGContextRestoreGState(cx);tightK=was;
}
