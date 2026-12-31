"""单挑界面要的小图：界面/材料/单挑图标/ 和海上图标 → melee/board/*.png，裁净、缩到用得着的大小。"""
from pathlib import Path
import sys
import numpy as np
from PIL import Image
HERE=Path(__file__).resolve().parent;ROOT=Path(sys.argv[1]) if len(sys.argv)>1 else HERE.parents[2];SRC=ROOT/'界面/材料/单挑图标';OUT=HERE.parent/'board'
def trim(im):a=np.asarray(im)[...,3]>10;y,x=np.nonzero(a);return im.crop((x.min(),y.min(),x.max()+1,y.max()+1))
def save(im,n,w=0,h=0):
    k=min(w/im.width if w else 9,h/im.height if h else 9);im.resize((round(im.width*k),round(im.height*k)),Image.LANCZOS).save(OUT/f'{n}.png')
if __name__=='__main__':
    OUT.mkdir(exist_ok=True);im=Image.open(SRC/'图标.png').convert('RGBA');w=im.width/3
    for i,n in enumerate(('hand','clock','skip')):save(trim(im.crop((round(i*w),0,round((i+1)*w),im.height))),n,256,192)
    save(trim(Image.open(ROOT/'main/ui/logbook/art/sea/speed.png').convert('RGBA')),'ship',256,192);save(trim(Image.open(SRC/'环.png').convert('RGBA')),'ring',768,768);save(trim(Image.open(SRC/'绳.png').convert('RGBA')),'rope',0,64);save(trim(Image.open(SRC/'盾.png').convert('RGBA')),'shield',192,192)
