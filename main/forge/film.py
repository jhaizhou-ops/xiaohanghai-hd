"""小船厂宣传片。用法（在 main 里）：film.py 看 目录 [镜头…]｜出 目录 [镜头…]｜面板 目录 存图目录｜合 目录 成片.mp4 音效目录 [手机]
素材全是编辑器实时画的，不用旧片。整片次序：片头快闪（film_head.py，24 秒）→ 立骨架 → 真面板捏船（模拟器里 ios/film.inc 录的）→ 怪船下水和各种玩法。
面板那段配 5 号曲，后头配 1 号曲，剪点照 1 号曲的重拍排。CUT 每行：镜头、起点、压黑出字的时刻、大字、小字；后头那些的时刻是 1 号曲里的秒数。"""
import subprocess as sp,sys,os,glob
from concurrent.futures import ThreadPoolExecutor
HEAD=24.0;OPEN=6.4;RIBS=11.4;CARD=3.04                             # 片头快闪；立骨架连“小船厂”那张字；面板完了压黑出字那一截（1 号曲在它的 .35 秒处进）
D_=sys.argv[2] if len(sys.argv)>2 else '.';UI=(sum(int(x) for x in open(f'{D_}/ui.txt').read().split())/60) if os.path.exists(f'{D_}/ui.txt') else 37.5      # 面板录了多长
M0=HEAD+RIBS+UI+.35;END=98.0
CUT=[('ribs',-1,8.45,'小船厂','从一根龙骨开始'),
 ('odd0',2.69,None,'',''),('odd1',5.36,None,'',''),('odd2',8.92,None,'',''),('odd3',11.36,14.26,'帆','风往哪边吹，帆就往哪边张开'),
 ('square',16.71,None,'',''),('junk1',19.60,None,'',''),('fan1',22.72,None,'',''),('bat1',25.84,28.50,'画','帆上画的，隔着半片海也看得见'),
 ('paint',30.85,None,'',''),('pirate',36.60,40.98,'动力','没有风的日子，船也照样走'),
 ('wheel',43.43,None,'',''),('steam',47.20,None,'',''),('dragon',50.67,55.47,'用料','木头的、钢的、金子的，都能下水'),
 ('stuff',57.90,69.48,'下水','从天亮造到天黑，该出海了'),
 ('ice',71.95,None,'',''),('jade',74.60,None,'',''),('tri',76.54,None,'',''),('gold',78.38,None,'',''),('ghost',81.06,83.72,'晒船','船造好了，发一张图给朋友，他接着造'),
 ('share',86.33,None,'',''),('end',89.97,None,'','')]
W,H=1920,1080
def job(k):
    n,a,d,big,small=CUT[k]
    if n=='ribs':return n,RIBS,d,big,small
    b=CUT[k+1][1] if k+1<len(CUT) else END;return n,round((b-a)*60)/60,(1e9 if d is None else d-a),big,small
def look(D,k,t,o):n,L,d,b,s=job(k);r=sp.run(['forge/bin/film',n,'960','540',str(L),str(d),b,s,str(t),o],capture_output=True,text=True);return n,r.returncode,r.stderr[-300:]
def make(D,k):
    n,L,d,b,s=job(k);o=f'{D}/c_{n}.mp4';p=sp.Popen(['forge/bin/film',n,str(W),str(H),str(L),str(d),b,s],stdout=sp.PIPE,stderr=sp.DEVNULL)
    r=sp.run(['ffmpeg','-v','error','-y','-f','rawvideo','-pix_fmt','bgra','-s',f'{W}x{H}','-r','60','-i','-','-c:v','h264_videotoolbox','-b:v','60M','-pix_fmt','yuv420p','-colorspace','bt709','-color_primaries','bt709','-color_trc','bt709','-vf','scale=out_color_matrix=bt709',o],stdin=p.stdout);p.wait();return n,p.returncode or r.returncode,f'{L:.2f} 秒'
def sound(D,A):                                                # 木头声落在肋骨就位、手指按下的那一刻，别的都压在音乐底下
    import wave,numpy as np
    R=48000;N=int((M0+END)*R);mix=np.zeros((N,2));op=lambda f:wave.open(f);rd=lambda n:np.frombuffer((w:=op(f'{A}/{n}.wav')).readframes(w.getnframes()),'<i2').reshape(-1,2)/32768
    def put(s,at,g,fi=.003,fo=.05):
        i=int(at*R);s=s[max(0,-i):].copy();i=max(0,i);s=s[:max(0,N-i)];n=len(s)
        if not n:return
        a,b=min(n,int(fi*R)),min(n,int(fo*R));s[:a]*=np.linspace(0,1,a)[:,None];s[n-b:]*=np.linspace(1,0,b)[:,None];mix[i:i+n]+=s*g
    cut=lambda n,a,l:rd(n)[int(a*R):int((a+l)*R)];bgm=lambda n,l:(lambda w:np.frombuffer(w.readframes(int(l*R)),'<i2').reshape(-1,2)/32768)(op(f'{A}/../{n}.wav'))
    rng=np.random.default_rng(4);hits=[.02,.62,1.31,1.96,2.54,3.43,4.36,5.02,5.77,6.45,7.05,7.87,8.56,9.31,10.23];tap=lambda at,g:put(cut('stick',hits[rng.integers(len(hits))],.42),at-.03,g*rng.uniform(.75,1.1))
    # 片头：4 号曲垫着浪；快闪：19 号曲，一刀一声闷响
    put(bgm('bgm04',OPEN+.1),0,.72,.6,.9);put(cut('waves',20,OPEN),0,.9,1.2,1.0);put(cut('shim',.18,2.2),1.65,.30,.02,1.2);put(bgm('bgm19',某位玩家),OPEN,.80,.005,1.5)
    for x,g in((1.23,.9),(4.43,.7),(8.01,.7),(10.77,.95),(14.38,.8),(15.54,1.0)):put(cut('thud',2.22,2.2),OPEN+x-.10,g*.75,.004,1.4)
    for i in range(30):put(cut('bits',.10,.10),OPEN+1.65+.052*i,.16,.002,.04)
    k=sum(l[0]=='新' for l in open('forge/film_log.txt'))
    for i in range(k):put(cut('bits',.10,.10),OPEN+4.75+2.13*i/k,.12,.002,.04)
    put(rd('wind'),OPEN+10.45,2.2,.02,.3);put(rd('wind'),OPEN+13.55,2.6,.02,.3);put(cut('shim',1.13,2.0),OPEN+11.1,.22,.1,1.0)
    # 立骨架：只有水声和敲木头
    put(cut('soft',2,12.5),HEAD,.9,1.5,3);put(cut('thud',2.22,2.6),HEAD+2.0,.50,.004,1.2);put(cut('thud',13.25,2.4),HEAD+2.92,.34,.004,1.2)
    for i in range(17):tap(HEAD+3.52+3.85*i/16,.62)
    # 面板：5 号曲，从“小船厂”那张字起；手指按下、点着、划完都有一声
    a=HEAD+8.45;U0=HEAD+RIBS;put(bgm('bgm05',M0-a+.9),a-.30,.78,.01,1.3);skip=4                      # 录的头四格没存
    for l in open(f'{D}/marks.txt'):
        k,n=l.split(' ',1);x=U0+(int(k)-skip)/60;n=n.strip()
        if x<U0 or x>U0+UI:continue
        if n in('按','换步'):put(cut('bits',.10,.12),x+.06,.42,.002,.05)
        elif n=='点':tap(x,.50)
        elif n in('拉宽','拉高','船头','船尾','拉过头','提楼','撇开'):
            for j in range(5):tap(x+.12+.20*j,.17)
        elif n=='划':put(rd('wind'),x,1.1,.05,.4);put(cut('seal',.86,1.0),x+.75,.28)
        elif n=='拖头':tap(x+.3,.2)
    # 后头：1 号曲
    T=lambda m:M0+m;at={c[0]:T(c[1]) for c in CUT};put(bgm('bgm',99),T(0),.80,.002,1.6)
    for n in('odd0','square','junk1','fan1','bat1'):put(cut('cloth',.08,.6),at[n]+.42,.55);put(cut('cloth',.08,.6),at[n]+.80,.34)
    for n,last in(('odd0','paint'),('pirate','wheel'),('steam','stuff'),('ice','share'),('end',None)):
        e=at[last] if last else T(END);put(cut('waves',8+3*len(n)*2%60,e-at[n]),at[n],.55 if last else .8,.25,.5 if last else 2.2)
    put(cut('seal',.80,1.4),at['paint']+2.98,.7);put(cut('seal',.80,1.2),at['paint']+4.02,.34)
    for i in range(9):tap(at['wheel']+.45+1.6*i/9,.40)
    for x,g in((1.9,.75),(4.0,.40)):put(rd('fire'),at['dragon']+x-.8,g)
    for i in range(8):put(cut('shim',[.18,1.13,2.07,3.11,4.46,5.68,6.65,.41][i],1.3),at['stuff']+11.58/8*i+.12,.16,.02,.8)
    put(cut('seal',.86,1.4),at['share']+.52,.40)
    mix=np.tanh(mix*1.02)/np.tanh(1.02)*.97 if np.abs(mix).max()>1 else mix;o=wave.open(f'{D}/声.wav','wb');o.setnchannels(2);o.setsampwidth(2);o.setframerate(R);o.writeframes((np.clip(mix,-1,1)*32767).astype('<i2').tobytes());o.close();return float(np.abs(mix).max())
if __name__=='__main__':
    how,D=sys.argv[1:3];os.makedirs(D,exist_ok=True);names=sys.argv[3:] if sys.argv[1]!='合' else [];ks=[k for k,c in enumerate(CUT) if (not names or how=='合' or c[0] in names)]
    if how=='看':
        J=[(k,f) for k in ks for f in(.42,.80)]
        with ThreadPoolExecutor(5) as e:
            for r in e.map(lambda j:look(D,j[0],job(j[0])[1]*j[1],f'{D}/{j[0]:02d}_{CUT[j[0]][0]}_{int(j[1]*100)}.png'),J):
                if r[1]:print(r)
    if how=='出':
        with ThreadPoolExecutor(5) as e:
            for r in e.map(lambda k:make(D,k),ks):print(*r)
    if how=='面板':                                              # 模拟器录的一格格图 → 片子，另记多少格
        P=sys.argv[3];n=len(glob.glob(f'{P}/*.jpg'));m=[l.split(' ',1) for l in open(f'{P}/marks.txt',errors='replace').read().splitlines()];m=[(int(k),v.strip()) for k,v in m]
        fast=[k for k,v in m if v=='点珠'][0]-4+6,[k for k,v in m if v=='拖头'][0]-4-14;keep=[i for i in range(n) if not(fast[0]<=i<fast[1] and i%2)]      # 连点好几下“粗些”那截快放一倍；录的头四格没存
        at={i:j for j,i in enumerate(keep)};new=lambda k:4+at[max(i for i in(k-4,k-5) if i in at or i<0)] if k-4<n and k>4 else k
        open(f'{D}/ui.txt','w').write(str(len(keep)));open(f'{D}/marks.txt','w').write('\n'.join(f'{new(k)} {v}' for k,v in m if k-4<n));open(f'{D}/keep.txt','w').write(''.join(f"file '{P}/{i:05d}.jpg'\nduration 0.0166666667\n" for i in keep));n=len(keep)
        sp.run(['ffmpeg','-v','error','-y','-f','concat','-safe','0','-i',f'{D}/keep.txt','-fps_mode','cfr','-vf','crop=1920:1080:0:0,scale=out_color_matrix=bt709:out_range=tv','-c:v','h264_videotoolbox','-b:v','60M','-pix_fmt','yuv420p','-r','60','-colorspace','bt709','-color_primaries','bt709','-color_trc','bt709',f'{D}/ui.mp4'],check=True);print(n,'格',n/60,'秒')
    if how=='合':
        out,A=sys.argv[3:5];print('声音峰值 %.2f'%sound(D,A));f=sorted(glob.glob(f'{D}/head_*.mp4'))+[f'{D}/c_ribs.mp4',f'{D}/ui.mp4',f'{D}/card.mp4']+[f'{D}/c_{c[0]}.mp4' for c in CUT[1:-1]]+sorted(glob.glob(f'{D}/tail_*.mp4'));ins=sum((['-i',x] for x in f),[])
        g=''.join(f'[{i}:v]' for i in range(len(f)))+f'concat=n={len(f)}:v=1:a=0,scale=1280:720:flags=lanczos,format=yuv420p[v]'
        color=['-r','60','-colorspace','bt709','-color_primaries','bt709','-color_trc','bt709'];phone='手机' in sys.argv;h265=lambda n:['-c:v','libx265','-preset','medium','-tag:v','hvc1','-b:v','1200k','-x265-params',f'log-level=error:pass={n}:stats=x265.log:vbv-maxrate=4500:vbv-bufsize=9000:rc-lookahead=50']
        D=os.path.abspath(D);out=os.path.abspath(out);ins=[os.path.abspath(x) if x!='-i' else x for x in ins]
        if phone:sp.run(['ffmpeg','-v','error','-y',*ins,'-filter_complex',g,'-map','[v]',*h265(1),*color,'-f','null','-'],check=True,cwd=D)      # 压两遍，大小才压得准：远程收文件上限 30 MB
        sp.run(['ffmpeg','-v','error','-y',*ins,'-i',f'{D}/声.wav','-filter_complex',g,'-map','[v]','-map',f'{len(f)}:a',*(h265(2) if phone else ['-c:v','libx264','-preset','fast','-crf','22','-maxrate','5M','-bufsize','10M']),*color,'-af','loudnorm=I=-15:TP=-1.5:LRA=12','-ar','48000','-c:a','aac','-b:a','160k','-shortest','-movflags','+faststart',out],check=True,cwd=D);print(out,f'{os.path.getsize(out)/1e6:.1f} MB')
