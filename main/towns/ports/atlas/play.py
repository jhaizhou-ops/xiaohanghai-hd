"""Single launch list for the verified towns. Always copy a private test save."""
import csv, os, shutil, sys, tempfile
from contextlib import contextmanager
from pathlib import Path

atlas=Path(__file__).resolve().parent
ports=atlas.parent
host=ports.parent/'host'
historical={
    'P00': (ports/'eng/qa/save',4,'拉斐尔'),
    'P02': (ports/'qa/save',2,'丽璐'),
    'P07': (ports/'sto/qa/save',3,'赫德拉姆'),
    'P11': (host/'run/save',1,'里斯本起始档'),
}

def catalog():
    with (atlas/'ports.csv').open(encoding='utf-8',newline='') as file:
        return [r for r in csv.DictReader(file) if r['status'] in ('定稿','实机首版')]

def choices(rows,text):
    text=text.strip().upper()
    if text.startswith('P') and text[1:].isdecimal():text=text[1:]
    if text.isdecimal():
        key=f'P{int(text):02}'
        return [r for r in rows if r['id']==key]
    full=[r for r in rows if r['name']==text]
    return full or [r for r in rows if text in r['name']]

def display(rows):
    for kind in ('城市','港口','开局无广场'):
        group=[r for r in rows if r['kind']==kind]
        if not group:continue
        print(f'\n{kind}   {len(group)}')
        for i in range(0,len(group),4):
            print(''.join(f"{r['id'][1:]} {r['name']}"+" "*max(2,19-2*len(r['name'])) for r in group[i:i+4]).rstrip())

def source(key):
    return historical.get(key,(atlas/'cases'/key/'save',2,'拉斐尔'))

@contextmanager
def scratch(key):
    src,slot,_=source(key)
    file=src/f'sc_slot{slot-1:02}'
    if not file.is_file() or not (src/'system').is_file():
        raise FileNotFoundError(f'{key} 的隔离测试档不完整')
    with tempfile.TemporaryDirectory(prefix='play-',dir=atlas) as td:
        yield Path(shutil.copytree(src,Path(td)/'save'))

def check(rows):
    assert len({r['name'] for r in rows})==len(rows)>0
    for row in rows:
        key=row['id']
        for term in [row['name'],key,key[1:],str(int(key[1:]))]:
            assert choices(rows,term)==[row],term
        src,slot,_=source(key)
        with scratch(key) as private:
            file=f'sc_slot{slot-1:02}'
            assert (src/file).read_bytes()==(private/file).read_bytes()
            assert not (private/file).samefile(src/file)
            if key not in historical:assert (private/file).read_bytes()[295]==int(key[1:])
        assert not private.exists()
    print(f'PASS  {len(rows)} 个地点，名称和编号定位、存档复制与退出清理。')

def main(args):
    rows=catalog()
    if args==['--check']:return check(rows)
    if args==['--list']:return display(rows)
    if args:
        found=choices(rows,''.join(args))
        if len(found)!=1:
            display(found)
            raise SystemExit('请指定一个已完成的港口。')
    else:
        print('全港口试玩   方向键选择，J 确认，K 返回，回车切换底栏，⌘Q 退出。')
        display(rows)
        while True:
            try:text=input('\n输入编号或港名，回车进入里斯本，Q 退出　').strip()
            except EOFError:return
            if text.upper()=='Q':return
            found=choices(rows,text or '里斯本')
            if len(found)==1:break
            if found:display(found)
            else:print('没有匹配的港名，请重试。')
    row=found[0]
    key=row['id']
    _,slot,who=source(key)
    print(f"\n{row['name']}   载入 {slot:02}  {who}")
    print('试玩使用隔离存档，退出后不保留进度。')
    if key not in historical:
        print('保留首次到达时的剧情，尚未探索的商会和特产可能隐藏。')
    if row['kind']=='开局无广场':print('此处当前没有广场，可选择码头查看补给。')
    if key=='P88':raise SystemExit('这座港在海图上没有泊位，单独开不了，要从游戏里走到。')
    # 船停在这座港的高清海面上，直接进城；城里点出港就回到这片海
    sea=ports.parents[1]/'coasts/全港整船试航.command'
    os.execve(sea,[str(sea),key],dict(os.environ,TOWN_FIRST='1'))
if __name__=='__main__':main(sys.argv[1:])
