from base import *
from PIL import Image
def capture(port,folder,allshots=True):
    d=runtime(port)
    cfg=project(port)
    folder.mkdir(exist_ok=True,parents=True)
    for i,(x,h,sea,title) in enumerate(cfg['shots']):
        if i>3 and not allshots:break
        a=sp.check_output(['bin/ocean','raw','1','2560','1','60','3'],env=env(cfg,CHART_X=x,HOUR=h,SEA=sea,DAY_CYCLE=228 if i==6 else 0),cwd=d,stderr=sp.DEVNULL)
        im=Image.frombytes('RGB',(2560,1440),a,'raw','BGRX').resize((1280,720),Image.Resampling.LANCZOS)
        im.save(folder/f'{i+1}.png')
if __name__=='__main__':capture(sys.argv[1],QA/sys.argv[1]/sys.argv[2],False)
