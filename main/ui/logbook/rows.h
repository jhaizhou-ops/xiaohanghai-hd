// ROW_LOG=1：走查用，每画完一页报一行 ROWS：哪一页、光标停在哪行、每处能点的写着什么字、在屏幕百分之几。走查照名字找行（qa/认行.py），页上添一行不用再改走查。
// 字都从 text() 过，选中框都从 hrGroove() 过，所以各页什么都不用写。没有框的页，看哪一行的字换了朱色
static struct{CGRect r;CGFloat z;int red;char s[96];}rowW[400];static int nRowW,nRowOn;static CGRect rowOn[8];
static void rowWord_(NSString *s,CGRect r,CGFloat z,Ink c){
    if(nRowW>=400||!s.length)return;rowW[nRowW].r=onCanvas(r);rowW[nRowW].z=z;const Ink w=WINE;rowW[nRowW].red=fabs(c.r-w.r)<.01&&fabs(c.g-w.g)<.01;strlcpy(rowW[nRowW].s,s.UTF8String,sizeof rowW[0].s);for(char *p=rowW[nRowW].s;*p;p++)if(*p=='\t'||*p=='\n'||*p=='/')*p=' ';nRowW++;}
static void rowGroove_(CGRect r){if(nRowOn<8)rowOn[nRowOn++]=onCanvas(r);}
static void rowClear_(void){nRowW=nRowOn=0;}                // 翻新页：别处画的（街上那张城牌）不算这一页的
__attribute__((constructor)) static void rowsUp(void){if(getenv("ROW_LOG"))rowWord=rowWord_,rowGroove=rowGroove_,rowClear=rowClear_;}
static CGPoint rowMid(CGRect r){return CGPointMake(CGRectGetMidX(r),CGRectGetMidY(r));}
static void rowsTold(const char *who){                      // ROWS 页 \t 光标几 \t 种类:几号:x:y:字/字/字 …　字号最大的那几个字排头
    if(!rowWord)return;static char t[24000];size_t n=0;int at=-1,red=-1,reds=0;char q[1200];
    for(int k=0;k<nRowOn;k++){double least=1e18;for(int i=0;i<nHit;i++)if(CGRectContainsPoint(hit[i].r,rowMid(rowOn[k]))){const double a=fabs(hit[i].r.size.width*hit[i].r.size.height-rowOn[k].size.width*rowOn[k].size.height);if(a<least)least=a,at=i;}}      // 认和框差不多大的那块：音量那行里头还有一排刻度
    t[0]=0;for(int i=0;i<nHit;i++){
        int own[24],m=0;for(int w=0;w<nRowW&&m<24;w++){const CGPoint c=CGPointMake(MIN(CGRectGetMaxX(rowW[w].r),MAX(CGRectGetMinX(rowW[w].r),CGRectGetMidX(rowW[w].r))),CGRectGetMidY(rowW[w].r));if(CGRectContainsPoint(hit[i].r,c))own[m++]=w;}
        for(int a=1;a<m;a++)for(int b=a;b>0&&rowW[own[b]].z>rowW[own[b-1]].z+.5;b--){const int x=own[b];own[b]=own[b-1];own[b-1]=x;}
        q[0]=0;for(int a=0;a<m;a++)if(!strstr(q,rowW[own[a]].s)||strlen(rowW[own[a]].s)>6){if(*q)strlcat(q,"/",sizeof q);strlcat(q,rowW[own[a]].s,sizeof q);}
        if(m&&rowW[own[0]].red&&hit[i].what!=HIT_KEY)red=i,reds++;
        n+=snprintf(t+n,sizeof t-n,"\t%d:%d:%.4f:%.4f:%s",hit[i].what,hit[i].arg,(CGRectGetMidX(hit[i].r)+MX)/canvas.w,(CGRectGetMidY(hit[i].r)+MY)/canvas.h,q);if(n>=sizeof t-1)break;
    }
    fprintf(stderr,"ROWS %s\t%d%s\n",who,at>=0?at:reds==1?red:-1,t);rowClear_();
}
