"""捏的船停过就退回底船（Windows）：crafthold.py 输出目录 [默认,换掉,停过,卡死]。要有 csN/档/捏新（五条都捏，停在海上）、fx74N/局/voyage（一条捏了，人在城里）。OWN_LOG=1 时每条捏船的画法头一回绑都写一行
默认：没有记号就画捏的船，先记 4，稳十秒改 3；上一代的旧账作废；十秒内照常退出也算 3；图纸不变
停过：装作掉线，记 2；重开照底船画，说一回，记 5；台子上点“再试一回”，记 3，出海又画
卡死：打起来（造海战），刚记 4 就强关；重开当停过，照底船画"""
import re,subprocess as sp,sys,os,time;from pathlib import Path
src=(Path(__file__).with_name('craftlost.py')).read_text(encoding='utf-8');选=(sys.argv[2] if len(sys.argv)>2 else '默认,换掉,停过,卡死').split(',');sys.argv=sys.argv[:2]+['无'];exec(compile(src[:src.index("捏=H/'csN")],'craftlost.py','exec'));走=选;跑=0;_ok=ok
def ok(*a):global 跑;跑+=1;_ok(*a)
捏=H/'csN/档/捏新';城=H/'fx74N/局/voyage';os.environ['OWN_LOG']='1';号=lambda:记.read_text().split()[1] if 记.exists() else None;海绑=lambda x=None:len(re.findall(r'\[捏船\] 绑了 .*在海上',x if x is not None else g.log()));捏行=lambda:re.findall(r'\[捏船\](?! 绑了)[^\n]*',g.log())
try:
    if '默认' in 走:                                         # 上一代的旧账（5184 记的 5）作废，照画
        开('先看驱动',捏,None);z=time.time()+60
        while '画稳了' not in g.log() and time.time()<z and 活():g.tap('A',.5);time.sleep(.5)
        ok('默认：海上画捏的船，先记正在试，稳了记 3',活() and 海绑()>0 and '先记着正在试' in g.log() and 号()=='3',(海绑(),号(),捏行()[-3:]));驱=记.read_text().split()[0] if 记.exists() else '0';关()
        记.write_text(f'{驱} 5 1\n');v0=书(捏);开('旧账',捏,None);time.sleep(8);shot('旧账海上');ok('默认：5184 的旧账作废，照画，不说话',活() and 海绑()>0 and not any('告诉玩家' in l for l in 捏行()),捏行()[:2]);ok('默认：图纸没变',书(d/'voyage')==v0 or set(书(捏).values())<=set(书(d/'voyage').values()),'');关()
        记.unlink(missing_ok=True)                              # 上一档是强关的，多半还记着 4，别带进来
        开('快退',捏,None);z=time.time()+40
        while '先记着正在试' not in g.log() and time.time()<z:time.sleep(.1)
        四=号();say('quit',0)
        try:码=g.p.wait(40)
        except Exception:码='没退'
        ok('默认：十秒内照常退出，记 3',四=='4' and 号()=='3' and 码==0,(四,号(),码));关()
    if '换掉' in 走:                                         # 画了三秒就换成底船：再过十秒记号要清掉，不许一直留着“正在试”
        记.unlink(missing_ok=True);os.environ['OWN_OFF']='3';开('换掉',捏,None);os.environ.pop('OWN_OFF');z=time.time()+60
        while '先记着正在试' not in g.log() and time.time()<z:g.tap('A',.3)
        time.sleep(6);四=号();z=time.time()+30
        while '不画它有十秒了' not in g.log() and time.time()<z and 活():time.sleep(.5)
        ok('换掉：还没过十秒留着 4，过了改 3',活() and 四=='4' and 号()=='3' and '画稳了十秒' not in g.log(),(四,号(),捏行()[-3:]));关()
    if '停过' in 走:
        开('掉线',捏,'1');z=time.time()+90
        while 活() and time.time()<z:time.sleep(.3)
        ok('停过：掉了线，记成 2',not 活() and 号()=='2',(g.p.poll(),号(),re.findall(r'\[掉线\][^\n]{0,160}',g.log())[:1]));关()
        开('停过后',捏,None);time.sleep(6);shot('停过后');time.sleep(6);ok('停过：重开照底船画，说一回',活() and 海绑()==0 and 号()=='5',(号(),捏行()[:3]));关()
        开('再试',城,None);time.sleep(3);g.tap('A',1);进船厂();m=g.log().count('HITS logbook_pinch');click(find(0,16),0);z=time.time()+90
        while g.log().count('HITS logbook_pinch')<=m and time.time()<z:time.sleep(.2)
        time.sleep(4);shot('停过台子');click(find(4,6),2);ok('停过：台子上点再试一回，记成 3',号()=='3',(号(),捏行()[-1:]));click(find(0,2),3);出海();z=time.time()+60
        while '画稳了' not in g.log().rsplit('先记着正在试',1)[-1] and time.time()<z and 活():g.tap('A',.5);time.sleep(.5)
        ok('停过：再试以后出海画捏的船',活() and 海绑()>0 and 号()=='3',(海绑(),号(),捏行()[-3:]));关()
    if '卡死' in 走:
        记.unlink(missing_ok=True)
        e=dict(os.environ,GAME_HOME=(H/'home').as_posix(),SILENT='1',DM_AUDIO_MUTE='1');图=H/'src/main/qa/捏船/近身.py';p=sp.Popen([sys.executable,'-B',str(H/'craftmore.py'),'近身',sys.argv[1]+'/近身','三体'],stdout=sp.DEVNULL,stderr=sp.DEVNULL,env=e);f=O/'近身/log.txt';L=lambda:f.read_text(encoding='utf-8',errors='replace') if f.exists() else '';z=time.time()+150
        while L().count('绑了 solvePose')<2 and time.time()<z:time.sleep(.03)      # 第二套：造海战那条线程正排练头一张
        k=L().count('绑了 solvePose')
        s=号();sp.run(['taskkill','/f','/im','小航海时代.exe','/fi',f'windowtitle ne 无'],capture_output=True) if 0 else [q.kill() for q in __import__('psutil').process_iter() if q.name()=='小航海时代.exe' and str(H) in (q.exe() or '')] if __import__('importlib').util.find_spec('psutil') else sp.run(['powershell','-NoProfile','-Command',f"Get-Process 小航海时代|?{{(Split-Path $_.Path) -eq '{H}'}}|Stop-Process -Force"],capture_output=True);p.kill();time.sleep(2)
        ok('卡死：打起来的时候正记着 4，强关',s=='4' and 号()=='4',(s,号(),k,re.findall(r'\[备战\][^\n]*|BATTLE97[^\n]*',L())[-2:]));v=书(捏);开('卡死后',捏,None);time.sleep(6);shot('卡死后');ok('卡死：重开当停过，照底船画，图纸没变',活() and 海绑()==0 and not any(船().values()) and set(v.values())<=set(书(d/'voyage').values()),捏行()[:2]);关()
except BaseException as x:
    坏+=1;print('没走完',repr(x)[:300],flush=True)
    if g:活() and shot('坏');print([l[:140] for l in g.log().splitlines()][-4:],flush=True);关()
finally:记.unlink(missing_ok=True)
print('跑了',跑,'项，不对',坏 if 跑 else '：一项没跑');print('走完',flush=True)
