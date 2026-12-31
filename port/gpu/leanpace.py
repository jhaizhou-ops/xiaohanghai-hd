"""“老电脑”锁三十张，快慢和六十张对拍：leanpace.py 输出目录 [每段几秒=16] [几遍=2] [档0,档1,档2,打仗]。同一处外海，三档倍速各开性能模式、老电脑；打仗一局，比打的钟和墙上的钟。
过：每秒走多远、过几天，两档差不过 2%；老电脑真是三十张"""
import math,os,re,shutil,statistics as st,sys,time;from pathlib import Path
import runwin_;from runwin_ import townwalk as T
H=Path(__file__).resolve().parent;O=H/sys.argv[1];shutil.rmtree(O,ignore_errors=True);O.mkdir(parents=True);A=sys.argv[2:]+['']*2;秒=float(A[0] or 16);遍=int(A[1] or 2);场们=(sys.argv[4] if len(sys.argv)>4 else '档0,档1,档2,打仗').split(',');坏=0;R={}
战=dict(WORLD_TEST='1',SHOT='3',SEA='1',PORT_SCENE='1',OCEAN_CAPE='1',INSIGNIA='1',STREAM_LOG='1',SHIP_CODE='29',ENEMY_CODE='14',MATES='15,28,14,5',FOES='14,8,25,14',ORIGIN='18',DEST='47',HOUR='14.5',AT97='94560,37920,2.0',SEA_DUEL='1',STEADY='1',DUEL_DEMO='1',TITLE_FIRST='',AT_ANCHOR='',TOWN_TEST='',HP_TEST='')
for i in range(遍):
    for 场 in 场们:
        for 画 in '03':
            d=O/f'{场}画{画}第{i}';d.mkdir();海=场!='打仗'
            g=T.Game(d,2,**(dict(ORIGIN='11',DEST='50',AT97='36700,40000,3.6',GEAR=场[-1],RATE='0',AT_ANCHOR='0',HOUR='10',MATES='14,15',LOFT_LOG='1',STREAM_LOG='1',TOWN_TEST='',HP_TEST='',OPENING='0',TITLE_FIRST='0',VIEW_FREE='999',WIND='1.2') if 海 else 战),FINE=画);t=time.time()
            while (g.log().count('LOFT ') if 海 else g.log().count('BATTLE_MS clock'))<(60 if 海 else 3) and time.time()-t<150 and g.p.poll() is None:g.tap('A',.3) if 海 else None;time.sleep(.3)
            if 海:
                time.sleep(6);m=len(g.log());time.sleep(秒);L=[tuple(map(float,a)) for a in re.findall(r'^LOFT \d+ \S+ (\S+) (\S+) (\S+) (\S+) (\S+) .* (\S+)$',g.log()[m:],re.M)]
                对=[(a,b) for a,b in zip(L,L[1:]) if 0<b[2]-a[2]<1 and a[0]==L[-1][0]==b[0]];用=sum(b[5]-a[5] for a,b in 对) or 1;B={};[B.setdefault(int(a[5]-L[0][5]),[]).append((a,b)) for a,b in 对];秒们=[(sum(math.dist(a[3:5],b[3:5]) for a,b in v)/sum(b[5]-a[5] for a,b in v),(v[-1][1][2]-v[0][0][2])/(v[-1][1][5]-v[0][0][5])) for v in B.values() if sum(b[5]-a[5] for a,b in v)>.9];r=(st.median(a for a,_ in 秒们),st.median(b for _,b in 秒们),len(L)/(L[-1][5]-L[0][5]),L[-1][0])      # 海上来了事会停住，停着的、还在提速的都不算。按整秒算再取中位：日志里日历只有三位小数，按每一张算会舍出一成多的假差
            else:
                钟=lambda:float(re.findall(r'BATTLE_MS clock=([\d.]+)',g.log())[-1]);n=lambda:g.log().count('BATTLE_MS')
                def 等():
                    k=n();z=time.time()+30
                    while n()==k and time.time()<z:time.sleep(.004)
                    return 钟(),time.time(),g.log().count('gpu_ms=')
                a=等();time.sleep(秒);b=等();r=((b[0]-a[0])/(b[1]-a[1]),0,(b[2]-a[2])/(b[1]-a[1]),0)
            R.setdefault((场,画),[]).append(r);print(场,'老电脑' if 画=='3' else '性能模式',f'第 {i} 遍　每秒走 {r[0]:.3f}　每秒过 {r[1]:.4f} 天　每秒 {r[2]:.1f} 张　倍数 {r[3]}',flush=True);g.p.kill();g.p.wait()
for 场 in 场们:
    a,b=([st.mean(x[k] for x in R[场,画]) for k in range(3)] for 画 in '03');差=[100*(b[k]/a[k]-1) if a[k] else 0 for k in (0,1)];好=max(map(abs,差))<2 and 28<b[2]<31.5;坏+=not 好;print('过　' if 好 else '不过',场,f'老电脑比性能模式：走 {差[0]:+.2f}%，日子 {差[1]:+.2f}%；每秒 {a[2]:.0f} 对 {b[2]:.0f} 张',flush=True)
print('不过',坏);print('走完')
