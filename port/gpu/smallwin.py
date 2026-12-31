"""把显存装小了再走别的走查：smallwin.py 几兆 脚本 参数…"""
import os,sys;from pathlib import Path
os.environ['SMALL_VRAM']=sys.argv[1];f=Path(__file__).with_name(sys.argv[2]);sys.argv=[str(f),*sys.argv[3:]]
exec(compile(f.read_text(encoding='utf-8'),str(f),'exec'),{'__name__':'__main__','__file__':str(f)})
