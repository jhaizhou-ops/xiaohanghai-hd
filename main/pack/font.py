"""正文字体霞鹜文楷 → 只留用得到的字，26 → 13 MB。用法：font.py [--root main目录] [--check]。
留下 GBK 全部汉字和符号（原程序的文字就是 GBK，玩家起名也打得出），加上拉丁字母和界面自己用的几个符号。笔画、字宽、行高一点不动，字体的名字也不改，程序照旧。
原件在 towns/navigation/fonts/原件/，头一次跑会自己拷过去；精简的放在原来的位置。"""
import argparse,shutil
from pathlib import Path
from fontTools import subset
from fontTools.ttLib import TTFont
NAME='LXGWWenKaiScreen.ttf';EXTRA='−⇧•²↔⌘›‹'
def wanted():
    K={ord(c) for c in EXTRA}|set(range(0x20,0x250))
    for a in range(0x81,0xff):
        for b in range(0x40,0xff):
            try:K.add(ord(bytes([a,b]).decode('gbk')))
            except UnicodeDecodeError:pass
    return K
def main():
    p=argparse.ArgumentParser();p.add_argument('--root',type=Path,default=Path(__file__).resolve().parents[1]);p.add_argument('--check',action='store_true');o=p.parse_args()
    d=o.root/'towns/navigation/fonts';small=d/NAME;full=d/'原件'/NAME
    if not o.check:
        if not full.exists():full.parent.mkdir(exist_ok=True);shutil.copy2(small,full)
        q=subset.Options();q.layout_features=['*'];q.name_IDs=['*'];q.name_languages=['*'];q.notdef_outline=True;q.glyph_names=False;q.hinting=True
        f=subset.load_font(str(full),q);s=subset.Subsetter(q);s.populate(unicodes=wanted());s.subset(f);t=small.with_suffix('.part');subset.save_font(f,str(t),q);t.replace(small)
    a,b=TTFont(full),TTFont(small);A,B=a.getBestCmap(),b.getBestCmap();ga,gb=a.getGlyphSet(),b.getGlyphSet();want=wanted()&set(A);bad=[]
    from fontTools.pens.recordingPen import DecomposingRecordingPen as Pen
    for c in want:
        if c not in B:bad.append(c);continue
        x,y=Pen(ga),Pen(gb);ga[A[c]].draw(x);gb[B[c]].draw(y)
        if x.value!=y.value or a['hmtx'][A[c]]!=b['hmtx'][B[c]]:bad.append(c)
    same=all(getattr(a[t],k)==getattr(b[t],k) for t,k in (('hhea','ascent'),('hhea','descent'),('hhea','lineGap'),('head','unitsPerEm'),('OS/2','sTypoAscender'),('OS/2','sTypoDescender'),('OS/2','usWinAscent'),('OS/2','usWinDescent')))
    print(f'{full.stat().st_size/1e6:.1f} → {small.stat().st_size/1e6:.1f} MB，{len(want)} 个字，笔画或字宽和原件不同的 {len(bad)}，行高{"一致" if same else "不一致"}');raise SystemExit(bool(bad) or not same)
if __name__=='__main__':main()
