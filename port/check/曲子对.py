"""“平时的曲子”关着，城里、剧情、海战各走一段：每首报的是谁叫的、算剧情还是平时、真录下来有没有声，Mac 和 Windows 跑同一份，逐首对。
曲子对.py 输出目录 [只跑：城,剧情,仗]。在 main 里跑；Windows 走 runwin.py。照 main/qa/声音/平时的曲子.py，只换两样：进城撞上剧情也重开、换成 10 号城，曲子记录全打出来"""
import sys;from pathlib import Path
M=Path('.').resolve() if Path('qa').is_dir() else Path(__file__).resolve().parents[2]/'main'
f=M/'qa/声音/平时的曲子.py';f=f if f.exists() else Path(__file__).with_name('平时的曲子.py');t=f.read_text(encoding='utf-8');sys.path[:0]=[str(f.parent),str(M/'qa/输入')]
for a,b in(('except AssertionError','except (AssertionError,TimeoutError)'),("g.log())[:4]","g.log())"),("g.log())[:6]","g.log())"),("w.log())[-4:]","w.log())"),("AIR_OFF=关,","AIR_OFF=关,TUNE_LOG='1',"),('T.arrive(g,50,0)','T.arrive(g,10,0)'),("AIR_OFF='1',DM_AUDIO_DUMP=str(O/'仗.pcm')","AIR_OFF='1',TUNE_LOG='1',DM_AUDIO_DUMP=str(O/'仗.pcm')")):assert a in t,a;t=t.replace(a,b)
只=sys.argv[2].split(',') if len(sys.argv)>2 else []
if 只:
    i=t.index("for 关 in('0','1'):");j=t.index('# 剧情：');k=t.index('w=仗(');e=t.index("print('不对',bad)");头=t[:i]+'from 开一仗 import 仗\n';t=头+(t[i:j] if '城' in 只 else '')+(t[j:k] if '剧情' in 只 else '')+(t[k:e] if '仗' in 只 else '')+t[e:]
exec(compile(t,str(f),'exec'),{'__name__':'__main__','__file__':str(f)})
