"""加装的帆照哪块布做：竹骨硬帆的船，从船模里读它自己那几面主帆的颜色，写成着色器用的表 model/reedcloth.inc。船模重出以后跑一遍。
每条船三行：平常的布色；补过、晒浅的那一档，第四位是占几成；竹条的颜色。前四行是旧船（槽号 8、7、9、17），后面按船壳号（shells.h）"""
import re
from pathlib import Path
import numpy as np
H=Path(__file__).resolve().parent;壳=re.findall(r'\{"(\w+)",(\d+),',(H.parent/'play/shells/shells.h').read_text());旧=['naval34/coasterOpen','naval34/junkOpen','naval34/traderOpen','naval34/sue']
def 料(路):
    v=np.fromfile(路,'<u4').reshape(-1,6);s=v[:,3];uv=v[:,4:].copy().view('<f4');j=s>>28;料=s>>24&15;rgb=np.stack([s>>16&255,s>>8&255,s&255],1)/255.;自=(j>=1)&(j<=3)&(uv[:,1]<50)
    硬=np.isin(j,[q for q in(1,2,3) if uv[自&(料==5)&(j==q),1].max(initial=0)>2.])      # 竹骨硬帆一格一格记到五格以上；整块的方帆只到 1
    布=rgb[自&硬&(料==5)];竹=rgb[自&硬&(料==0)];亮=布@[.25,.62,.13];浅=亮>=np.quantile(亮,.8);高=亮>(亮.min()+亮.max())/2;杆,数=np.unique(竹,axis=0,return_counts=True);大=数>数.max()*.15;杆=杆[大][np.argmax(杆[大].sum(1))]
    平=布[~浅].mean(0) if (~浅).any() else 布.mean(0);补=布[浅].mean(0) if (~浅).any() else 平*1.12
    return 平,补,float(np.clip(高.mean(),.12,.34)),杆
行=[]
for n in 旧+['legend/'+n for n,_ in 壳]:
    路=H/f'{n}.vtx'
    if n.startswith('legend/') and int(壳[[x for x,_ in 壳].index(n[7:])][1]) not in(27,28,29,32):行.append('{float4(0),float4(0),float4(0)}, // '+n);continue
    a,b,k,c=料(路);行.append('{float4(%.3f,%.3f,%.3f,0),float4(%.3f,%.3f,%.3f,%.2f),float4(%.3f,%.3f,%.3f,0)}, // %s'%(*a,*b,k,*c,n))
(H/'reedcloth.inc').write_text('// model/reedcloth.py 从船模里读的，别手改\nstruct ReedCloth{float4 cloth,patch,cane;};\nconstant ReedCloth reedCloths[]={\n'+'\n'.join(行)+'\n};\n');print('\n'.join(行))
