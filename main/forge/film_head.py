"""宣传片的片头、快闪、片尾。用 ~/pal98-hd/.venv 的 python（有 cv2），在 main 里跑：
film_head.py 出 目录（里头要有 c_end.mp4、ui.mp4；尾＝只出片尾，卡＝只出面板后头那张字）｜格 目录 秒,秒… 图.png（负数从片尾那段倒着数）
夜海、海战这些垫底画面是官网宣传片录好的 材/，只读；清单是 film_log.txt，版本号从官网 制作/问题页.py 的 AT 取。"""
import ast,math,os,subprocess as sp,sys
from concurrent.futures import ThreadPoolExecutor
from functools import lru_cache
from pathlib import Path
import cv2,numpy as np
from PIL import Image,ImageDraw,ImageFont,ImageFilter
cv2.setNumThreads(2);W,V,FPS=1920,1080,60;F=np.float32;H=Path(__file__).resolve().parent;R=H.parent
SITE=next(Path('./.claude/worktrees').glob('site-*/官网'));M=SITE/'宣传片/材';BR,KA=str(H/'art/brush.ttf'),str(H/'art/text.ttf')
OPEN,HEAD=6.4,24.0                                               # 片头多长；连快闪、标题一共多长。快闪配 19 号曲，从片头完那一刻进，剪点是曲子的重拍
A1,A2,A3,A4,A5=1.23,4.43,8.01,10.77,14.38
GOLD,BONE=np.array([1.,.80,.42],F),np.array([1.,.965,.90],F)
def ease(x):x=min(1,max(0,x));return x*x*(3-2*x)
def soft(a,b,x):return ease((x-a)/(b-a))
def out3(x):x=min(1,max(0,x));return 1-(1-x)**3
class Clip:
    def __init__(s,p):s.v=cv2.VideoCapture(str(p));s.k=-1;s.f=None
    def at(s,t):
        k=max(0,int(round(t*60)))
        if k!=s.k:
            if not 0<k-s.k<40:s.v.set(cv2.CAP_PROP_POS_FRAMES,k);s.k=k-1
            while s.k<k:
                ok,f=s.v.read();s.k+=1
                if ok:s.f=f
        return s.f
@lru_cache(None)
def clip(n):return Clip(n if '/' in n else M/f'{n}.mp4')
def shot(n,t,z=1.,cy=.5,k=1.):                                   # 从录好的画面里取一块铺满
    f=clip(n).at(t);h,w=f.shape[:2];s=w/W/z;A=F([[s,0,w/2-s*W/2],[0,s,min(max(h*cy-s*V/2,0),h-s*V)]]);return cv2.cvtColor(cv2.warpAffine(f,A,(W,V),flags=cv2.INTER_LINEAR|cv2.WARP_INVERSE_MAP),cv2.COLOR_BGR2RGB).astype(F)/255*k
@lru_cache(256)
def word(s,z,font=BR,gap=.03):                                    # 一行字的形状和它身后的暗影
    f=ImageFont.truetype(font,z);L=[f.getlength(c) for c in s];w=int(sum(L)+z*gap*len(s)+z*1.6);h=int(z*2);im=Image.new('L',(w,h));d=ImageDraw.Draw(im);x=z*.8
    for c,l in zip(s,L):d.text((x,h/2),c,font=f,fill=255,anchor='lm');x+=l+z*gap
    return np.asarray(im).astype(F)/255,np.clip(np.asarray(im.filter(ImageFilter.GaussianBlur(z*.13))).astype(F)/255*1.9,0,1)
def lay(o,a,x,y,s=1.,al=1.,col=BONE,sh=None,dark=.6):              # 把字印上去，(x,y) 是中心
    if al<=.003:return
    if s!=1:a=cv2.resize(a,None,fx=s,fy=s,interpolation=cv2.INTER_AREA if s<1 else cv2.INTER_LINEAR);sh=None if sh is None else cv2.resize(sh,(a.shape[1],a.shape[0]))
    h,w=a.shape;x0,y0=int(round(x-w/2)),int(round(y-h/2));X0,X1,Y0,Y1=max(0,x0),min(W,x0+w),max(0,y0),min(V,y0+h)
    if X1<=X0 or Y1<=Y0:return
    c=(slice(Y0-y0,Y1-y0),slice(X0-x0,X1-x0));q=o[Y0:Y1,X0:X1]
    if sh is not None:q*=(1-sh[c]*dark*al)[...,None]
    m=(a[c]*al)[...,None];q*=1-m;q+=m*col
def say(o,s,x,y,z,al=1.,k=1.,font=BR,col=BONE,left=False,dark=.6):
    a,sh=word(s,z,font);lay(o,a,x+(a.shape[1]/2-z*.8 if left else 0),y,k,al,col,sh,dark)
def shine(o,g=.55,cut=.72):                                      # 亮处溢光
    b=cv2.resize(np.clip(o-cut,0,1),(W//4,V//4),interpolation=cv2.INTER_AREA);b=cv2.GaussianBlur(b,(0,0),9)*1.6+cv2.GaussianBlur(b,(0,0),26)*1.5;o+=cv2.resize(b,(W,V),interpolation=cv2.INTER_LINEAR)*g
RN=np.random.default_rng(7);SP=RN.random((170,6)).astype(F)
@lru_cache(None)
def dot(r):y,x=np.mgrid[-1:1:(2*r+1)*1j,-1:1:(2*r+1)*1j];return np.clip(np.exp(-(x*x+y*y)*4.5)-.012,0,1).astype(F)[...,None]
def sparks(o,t,al,burst=None):                                    # 金屑往上飘；burst 那一刻往外炸
    for a in SP:
        x=(a[0]*W+60*math.sin(t*a[2]*2+a[3]*6))%W;y=(V*1.05-(a[1]*V+t*(60+150*a[2]))%(V*1.1));r=2+int(a[4]*5);l=al*(.35+.65*abs(math.sin(t*(1.5+3*a[5])+a[3]*6)))
        if burst is not None and t>burst:
            u=t-burst;g=a[3]*6.283;d=1500*out3(u/1.5)*(.25+a[1]);x=W/2+math.cos(g)*d;y=V/2+math.sin(g)*d*.62;l=al*2.2*math.exp(-u*1.9);r+=2
        x,y=int(x),int(y)
        if r<x<W-r-1 and r<y<V-r-1:o[y-r:y+r+1,x-r:x+r+1]+=dot(r)*GOLD*l
# ---------- logo ----------
@lru_cache(None)
def logo():
    im=Image.open(R/'ui/logbook/art/scene/logo.png').convert('RGBA');im=im.resize((1120,int(im.height*1120/im.width)),Image.LANCZOS);a=np.asarray(im).astype(F)/255;return a[...,:3],a[...,3]
def mark(o,x,y,al,k,sweep):
    c,a=logo();h,w=a.shape;A=F([[k,0,x-w*k/2],[0,k,y-h*k/2]]);C=cv2.warpAffine(c,A,(W,V),flags=cv2.INTER_LINEAR);m=cv2.warpAffine(a,A,(W,V),flags=cv2.INTER_LINEAR);g=cv2.resize(cv2.GaussianBlur(cv2.resize(m,(W//4,V//4)),(0,0),12),(W,V));o*=(1-.55*np.clip(g*1.4,0,1)*al)[...,None]
    if 0<sweep<1:yy,xx=np.mgrid[0:V,0:W].astype(F);C=C+(np.exp(-((xx+.45*yy-(x-w*.75+sweep*w*1.9+.45*y))/46)**2)*.85)[...,None]
    m=(m*al)[...,None];o*=1-m;o+=C*m
def opening(T):
    o=shot('归航',10.8+T,1.25,.60,.95)*(.62*ease(T/1.6));k=1-soft(OPEN-.75,OPEN-.05,T);mark(o,W/2,V*.385,soft(.7,1.5,T)*k,1.05-.05*out3((T-.7)/1.6),(T-1.7)/1.1)
    for i,c in enumerate('内测已开放'):a=soft(2.35+.10*i,2.75+.10*i,T)*k;say(o,c,W/2+(i-2)*112,V*.685+(1-a)*14,104,a)
    say(o,'example.com',W/2,V*.795,58,soft(3.15,3.7,T)*k,font=KA,col=GOLD);shine(o,.35);return o*k
# ---------- 快闪 ----------
L=[l.strip() for l in open(H/'film_log.txt') if l[0] in '新修'];NEW=[l[2:] for l in L if l[0]=='新'];FIX=[l[2:] for l in L if l[0]=='修']
def versions():
    for n in ast.parse((SITE/'制作/问题页.py').read_text()).body:
        if isinstance(n,ast.Assign) and getattr(n.targets[0],'id','')=='AT':at=ast.literal_eval(n.value);break
    v={}
    for d in at.values():
        for k,t in d.items():v[k]=min(v.get(k,'99'),'27 '+t.zfill(5) if ' ' not in t else t)
    for l in open(H/'film_log.txt'):
        if l[0]=='版':v.setdefault(int(l[2:]),'')      # 刚放、官网还没登记几点的
    return sorted(v.items())
VER=versions()
def number(o,n,u,t0,x,y,z,tail,al=1.):                           # 数字滚上去，落定时一顿
    f=out3((u-t0)/.85);s=str(int(round(n*f)));k=(1+.55*(1-out3((u-t0)/.28)))*(1+.10*math.exp(-((u-t0-.86)/.09)**2))
    say(o,s,x,y,z,al,k,col=GOLD);say(o,tail,x+z*.62,y+z*.17,int(z*.36),al*soft(t0+.25,t0+.55,u),left=True)
def tone(b,k,c=(.62,.78,1.)):return b*k*F(c)
@lru_cache(None)
def wall(cols,rows,cw,rh,z,both):                                # 一整面字：灰的一张、点亮的一张
    im=Image.new('L',(cols*cw,rows*rh));d=ImageDraw.Draw(im);f=ImageFont.truetype(KA,z);it=([('修',s) for s in FIX]+[('新',s) for s in NEW]) if both else [('修',s) for s in FIX]
    tick=Image.new('L',im.size);dt=ImageDraw.Draw(tick)
    for i in range(cols*rows):
        k,s=it[i%len(it)];x,y=(i//rows)*cw+int(z*1.5),(i%rows)*rh+rh//2
        if i<len(it) or not both:d.text((x,y),s,font=f,fill=255,anchor='lm');q=z*.34;X,Y=x-z*.72,y;dt.line([(X-q,Y),(X-q*.25,Y+q*.75),(X+q,Y-q*.8)],fill=255,width=max(2,z//9),joint='curve')
    return np.asarray(im).astype(F)/255,np.asarray(tick).astype(F)/255
def flash(u):
    if u<A1:                                                     # 暗里一行小字
        o=np.zeros((V,W,3),F);say(o,'上线才一天',W/2,V*.5,84,soft(.12,.5,u)*(1-soft(A1-.2,A1,u)));sparks(o,u,.35);return o
    if u<A2:
        t=u-A1;o=tone(shot('海战',22+t,1.05+.10*t/3.2),.34);number(o,len(VER),u,A1,W*.36,V*.33,430,'个版本')
        for i,(v,at) in enumerate(VER):
            a=out3((u-A1-.42-.052*i)/.22)
            if a>0:n=len(VER);x=W/2+(i%10-(min(10,n-i//10*10)-1)/2)*178;y=V*.66+(i//10)*112+(1-a)*46;say(o,f'0.1.{v}',x,y,31,a,1+.25*(1-a),KA,GOLD*(1-a)+BONE*a);say(o,f'{at[:2]} 日 {at[3:]}' if at else '最新一版',x,y+33,22,a*.72,1,KA)
        sparks(o,u,.8);k=1.5*math.exp(-t*5.5)
    elif u<A3:
        t=u-A2;o=tone(shot('伊市',1+t*1.2,1.02+.10*t/3.6),.30,(1.,.80,.62));number(o,len(NEW),u,A2,W*.27,V*.165,250,'项新功能')
        for i,s in enumerate(NEW):
            R=-(-len(NEW)//3);a=out3((u-A2-.32-2.13*i/len(NEW))/.26)
            if a>0:x=W*.045+(i//R)*W*.317;y=V*.315+(i%R)*702/R;say(o,s,x+(1-a)*150,y,34,a,1,KA,GOLD*(1-a)+BONE*a,True)
        sparks(o,u,.8);k=1.3*math.exp(-t*6)
    elif u<A4:                                                   # 斜着的一面字，贴着飞过去
        t=u-A3;o=tone(shot('雨战',13+t,1.1),.26);a,b=wall(3,30,1130,104,60,False);h,w=a.shape;p=(t/(A4-A3));y0=300+1450*ease(p*.96);z=1.25-.30*p
        src=F([[0,y0-300],[w,y0-300],[w,y0+1360],[0,y0+1360]]);cx=W/2+90*math.sin(p*2);dst=F([[cx-W*.40*z,V*.16],[cx+W*.40*z,V*.16],[cx+W*1.12*z,V*1.25],[cx-W*1.12*z,V*1.25]]);P=cv2.getPerspectiveTransform(src,dst)
        yy=np.linspace(0,1,V,dtype=F)[:,None];fade=np.clip((yy-.17)/.35,0,1)*soft(.25,.7,t);m=cv2.warpPerspective(a,P,(W,V),flags=cv2.INTER_LINEAR)*fade;g=cv2.warpPerspective(b,P,(W,V),flags=cv2.INTER_LINEAR)*fade;band=np.exp(-((yy-.80+.25*math.sin(t*3))/.16)**2)
        o=o*(1-m[...,None]*.95)+m[...,None]*(BONE*.72*(1-band)+GOLD*band*1.15)[:,None,:];o=o*(1-g[...,None])+g[...,None]*GOLD*1.2
        q=soft(.95,1.55,t);number(o,len(FIX),u,A3,W*(.40-.17*q),V*(.44-.29*q),int(430-230*q),'处修复');sparks(o,u,.9);k=1.3*math.exp(-t*6)
    elif u<A5:                                                   # 猛地退出来：全在这儿了，一道金光把它们一条条打上勾
        t=u-A4;o=tone(shot('雨战',15.8+t*.7,1.1),.13);a,b=wall(4,-(-(len(NEW)+len(FIX))//4),630,71*20//-(-(len(NEW)+len(FIX))//4),33 if len(NEW)+len(FIX)<=80 else 31,True);h,w=a.shape;f=out3(t/.55);go=max(0,(t-2.55)/1.05);z=(W*.95/w)*(1+.9*(1-f))*(1+.018*t)*(1+3.6*go**2.6);A=F([[z,0,W/2-z*w/2],[0,z,V/2-z*h/2]]);m=cv2.warpAffine(a,A,(W,V),flags=cv2.INTER_AREA);g=cv2.warpAffine(b,A,(W,V),flags=cv2.INTER_AREA)
        yy,xx=np.mgrid[0:V,0:W].astype(F);s=(xx+.55*yy)/(W+.55*V);e=-.1+1.35*ease((t-.25)/1.75);lit=np.clip((e-s)/.05,0,1);edge=np.exp(-((s-e)/.035)**2);al=f*(1-soft(.35,1.,go))
        o+=(m*al)[...,None]*(BONE*.46*(1-lit)[...,None]+BONE*.92*lit[...,None]+GOLD*1.5*edge[...,None]);o+=(g*al*lit)[...,None]*GOLD*1.15;o+=(edge*.10*al)[...,None]*GOLD;sparks(o,u,.9*(1-go),A4+2.75);k=1.2*math.exp(-t*7)
        o*=1-soft(.55,1.,go)
    else:                                                        # 作者 给的标题，一字不改
        t=u-A5;o=np.zeros((V,W,3),F);x=1-soft(某位玩家-A5-.45,某位玩家-A5-.05,t);a=out3(t/.22);say(o,'嫌船不够？',W/2,V*.385,150,a*x,1+.35*(1-a)+.012*t)
        for i,c in enumerate('自己的船自己造！'):b=out3((t-1.16-.055*i)/.20);say(o,c,W/2+(i-3.5)*196+(24 if c=='！' else 0),V*.60,212,b*x,1+.45*(1-b)+.010*t,col=GOLD)
        sparks(o,u,.9*x,A5+1.16);k=.35*math.exp(-t*7)+(.45*math.exp(-(t-1.16)*6) if t>1.16 else 0)
    shine(o,.55);return o+k*F([1.,.93,.80])*(.55 if u>=A5 else 1)
def tail(D,t,n):                                                 # 片尾：龙船飞过去，暗下来，logo 和网址
    o=shot(str(D/'c_end.mp4'),t);d=soft(3.35,3.95,t);o*=1-.86*d;k=1-soft(n-1.1,n-.15,t);mark(o,W/2,V*.385,soft(3.65,4.25,t),1.05-.05*out3((t-3.65)/1.6),(t-4.5)/1.1)
    say(o,'内测已开放',W/2,V*.685,104,soft(4.3,4.8,t));say(o,'example.com',W/2,V*.795,58,soft(4.7,5.2,t),font=KA,col=GOLD);shine(o,.35);return o*k
def card(D,t):                                                    # 面板录完最后一格暗下去，出“奇形怪状”
    global LAST
    if LAST is None:c=Clip(D/'ui.mp4');n=int(c.v.get(7));LAST=cv2.cvtColor(c.at((n-2)/60),cv2.COLOR_BGR2RGB).astype(F)/255
    o=LAST*(1-.92*soft(0,.42,t));k=1-soft(CARD-.28,CARD-.02,t)
    for i,c in enumerate('奇形怪状'):a=soft(.30+.07*i,.70+.07*i,t);say(o,c,W/2+(i-1.5)*190,V*.47+(1-a)*14,168*1,a*k,1+.015*t)
    say(o,'捏成什么样，都能下水',W/2,V*.625,46,soft(.85,1.35,t)*k,font=KA,col=np.array([.89,.81,.64],F));return o
LAST=None;CARD=3.04
def pic(D,T,E):o=tail(D,T-HEAD,E) if T>=HEAD else opening(T) if T<OPEN else flash(T-OPEN);return (np.clip(o,0,1)*255+.5).astype('u1')
if __name__=='__main__':
    how,D=sys.argv[1],Path(sys.argv[2]);v=cv2.VideoCapture(str(D/'c_end.mp4'));E=v.get(7)/60
    if how=='格':
        I=[cv2.resize(pic(D,float(x) if float(x)>=0 else HEAD+E+float(x),E),(960,540),interpolation=cv2.INTER_AREA) for x in sys.argv[3].split(',')];I+=[np.zeros_like(I[0])]*(-len(I)%3);Image.fromarray(np.vstack([np.hstack(I[i:i+3]) for i in range(0,len(I),3)])).save(sys.argv[4])
    elif how in('段','卡'):
        a,b,o=(0,int(round(CARD*60)),str(D/'card.mp4')) if how=='卡' else (int(sys.argv[3]),int(sys.argv[4]),sys.argv[5]);p=sp.Popen(['ffmpeg','-v','error','-y','-f','rawvideo','-pix_fmt','rgb24','-s',f'{W}x{V}','-r','60','-i','-','-c:v','h264_videotoolbox','-b:v','70M','-pix_fmt','yuv420p','-vf','scale=out_color_matrix=bt709','-colorspace','bt709','-color_primaries','bt709','-color_trc','bt709',o],stdin=sp.PIPE)
        for i in range(a,b):p.stdin.write(((np.clip(card(D,i/60),0,1)*255+.5).astype('u1') if how=='卡' else pic(D,i/60,E)).tobytes())
        p.stdin.close();sys.exit(p.wait())
    else:
        n=int(HEAD*60);m=int(round(E*60));J=([] if how=='尾' else [(a,min(n,a+160),D/f'head_{a:04d}.mp4') for a in range(0,n,160)])+[(n+a,n+min(m,a+160),D/f'tail_{a:04d}.mp4') for a in range(0,m,160)]
        with ThreadPoolExecutor(6) as e:print('坏的',sum(e.map(lambda j:sp.run([sys.executable,'-B',__file__,'段',str(D),*map(str,j)]).returncode!=0,J)),'共',len(J),'段',n,m,'格')
