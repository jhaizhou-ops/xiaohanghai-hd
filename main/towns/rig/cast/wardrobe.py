"""Lisbon pedestrian wardrobe. K contains camera-space pose in metres and a three-point shoe rig."""
import functools,json,math
import numpy as np
from pathlib import Path
import textile
from textile import legacy,mesh
from loadwalk import U,project,unit,right,joint
here=Path(__file__).resolve().parent
layers=json.loads((here/'map.json').read_text())
@functools.lru_cache(None)
def palette():return np.load(here/'palette.npy',mmap_mode='r')
roles=['merchant','basketwoman','lady','porter','noble','boy','friar']
alts=['trader','vendor','matron','laborer','scribe','apprentice']
for tag,col in {'tan':'a27750','maple':'986540','walnut':'684830','blond':'976a3e','straw':'cead7e','brass':'c8a05a','iron':'5f6263','milk':'eee1c5','corded':'eadaba','umber':'715644','russet':'974f43','oak':'b18659','binding':'584127','wine':'834535','string':'dcceac','slate':'58696a','inksoft':'454745','spinach':'51614c','clasp':'e2c190'}.items():legacy.swatches[tag]=(np.array(list(bytes.fromhex(col)),float),None,None)
# Variant-specific substitutions in garment space
variants=[{'jacket':'fern','coat':'fawn','jade':'fawn','velvet':'jade','rustic':'calfwhite','calfwhite':'ash'}, {'market':'celadon','green':'olive','apron':'slate','rose':'gold','white':'cap'}, {'bride':'blue','cloak':'iris','silk':'white','white':'hood'}, {'pottery':'saffron','umber':'ash','cap':'jade','band':'jade'}, {'blue':'wine','puff':'rustic','velvet':'caramel','silk':'taupe','calfwhite':'pale'},{'courier':'garnet','tunic':'sand','rust':'jade','rustic':'green'}]

def make(name,K,action='walk',t=0.):
    if name=='sailor': return textile.Figure(K).make()
    variant=name in alts
    role=(alts if variant else roles).index(name)
    return Citizen(role,variant,K,action,t).assemble()

class Citizen(textile.Figure):
 def __init__(self,role,alt,K,action,t):
    self.role,self.alt,self.action,self.t=role,alt,action,t
    self.wardrobe=variants[role] if alt else {}
    self.dress=role in (1,2,6)
    self.woman=role in (1,2)
    self.idle=float(K.get('idle',0))
    self.gesture=float(K.get('gesture',0))
    self.turn=float(K.get('turn',.42*K.get('attention',0)))
    self.phase=math.tau*K['phase']
    self.swing=math.cos(self.phase-.15)*(1-self.idle)
    self.ripple=math.sin(self.phase-.74)*(1-self.idle)
    self.loaded=role==3 and action=='carry'
    P=K['pelvis'];a=K['a'];f=K['f']
    # Correct the one-sided load bearing pose of the sailor before setting character status.
    full=role==3
    span=[.193,.174,.17,.212,.191,.167,.184][role]
    self.span=span
    forward=[.031,.028,.014,.087 if self.loaded else .046,.017,.062,.038][role]
    fwd=f*forward
    shrug=(.003*math.sin(2*self.phase+.2)*(1-self.idle)+.005*math.sin(t*1.68+role))
    self.S=S=P+U*(.478+shrug)+fwd + a*(.009*self.ripple+(-.014 if role in (0,1) else 0.0))
    self.A=A=unit(a+f*((.040 if self.dress else .088)*self.swing-.34*self.turn)+U*(.023*self.ripple-.03*(role==1)))
    self.B=B=unit(np.cross(A,U))
    headf=unit(f*math.cos(self.turn)+a*math.sin(self.turn)+.35*(K['look']-f))
    K=dict(K)
    K['adjust']=0
    K['head']=S+(.196+.004*math.cos(t*1.8+role)+(role==4)*.009-(role==6)*.011)*U+(.04+.032*self.loaded)*headf
    # A broader mantle of cloth meets the jaw in every view, including when
    # the silhouette is reduced to ~50 pixels. Head moves with the upper spine.
    if role==3:
        K['head']=S+(.157+.002*math.cos(t*1.8+role))*U+(.028+.017*self.loaded)*B+.015*headf
    K['neck']=S+.059*U+.016*f
    K['look']=headf
    K['Lshoulder']=S-span*A;K['Rshoulder']=S+span*A
    super().__init__(K)
    self.P=P
 def loft(self,mat,O,A,B,profile,group,ns=20):
    if mat=='face':actual='face'+str(self.role)
    else:actual=self.wardrobe.get(mat,mat)
    if actual not in layers:return super().loft(actual,O,A,B,profile,group,ns)
    proxy='face' if mat=='face' else ('hat' if group==22 else ('sleeve' if group in (28,29,30,31) else 'shirt' if group==1 else 'bag' if group in (5,6,26) else 'belt'))
    super().loft(proxy,O,A,B,profile,group,ns)
    v=self.v[-1];v[:,5]=-1-layers[actual]
    if proxy=='hat':v[:,6:9]+=np.array([10,17,15])
    if proxy=='bag':v[:,6:9]+=8
    if mat=='face' and self.role in (0,3,6):v[:,6:9]-=7
 def section(self,m,centre,a,b,cross,g,theta0=0.,theta1=math.tau,folds=.044,ns=24,texture=None):
    # Sleeve, cloak, apron and robe panels can be open at either side. Three-dimensional folds
    # are carried by the rings; the front and back of the skirt follow separate knees.
    m=self.wardrobe.get(m,m)
    if m in ('calfwhite','jade','velvet'): pass
    mm=len(cross);z=np.asarray(cross);ts=z[:,0]
    p=((ts-ts[0])/(ts[-1]-ts[0]))[:,None]
    ang=np.linspace(theta0,theta1,ns)[None,:]
    co,si=np.cos(ang),np.sin(ang)
    wrinkle=ang*9+p*1.9-.22*np.sin(self.phase+3*p)*p*(1-self.idle)
    rad=1+folds*(np.sin(wrinkle)+.40*np.cos(15*ang-2*p))
    cor=np.stack([centre(t) for t in ts])[:,None,:]
    V=cor+a*(rad*co*z[:,1,None])[...,None]+b*(rad*si*z[:,2,None])[...,None]
    V+=U*((.009*np.sin(5*ang+.55)+.005*np.cos(10*ang))*p**3)[...,None]
    patch=np.empty((mm,ns,10))
    patch[...,:2]=project(V);patch[...,2]=100+V[...,1]
    patch[...,3]=np.mod(ang/math.tau,1) if texture is None else texture
    patch[...,4]=p;patch[...,5]=-1-layers[m]
    ramp=(legacy.light@a)*co+(legacy.light@b)*si
    wash=(np.cos(wrinkle)*12.+ramp*15.-2.)[...,None]+np.minimum(0,ramp)[...,None]*[10,6,0]
    patch[...,6:9]=wash;patch[...,9]=g
    self.v.append(patch.reshape(-1,10))
    self.tr.append(openmesh(mm,ns)+self.n);self.n+=mm*ns
    return V
 def stripe(self,mat,pts,width,g):
    self.strand(mat,pts,width,g,6)
 def cap(self,h,f):
    role=self.role;alt=self.alt;a=right(f)
    # Hairstyle and face use the C3 head rig, with distinct painted facial features.
    super().head(h,f)
    # Remove its cap ring for the independent headdresses below.
    self.n-=len(self.v.pop());self.tr.pop()
    if role in (0,3,6) and not alt:
        self.loft('hair',lambda y:h+U*y+f*.072,a,f,[(-.055,.077,.026),(-.093,.067,.044),(-.12,.044,.04),(-.15,.012,.016)],21,16)
    if role in (0,4) and not alt or role==5 and alt:
        m='velvet' if role!=5 else 'rust'
        R=.148 if role in (0,5) else .174
        self.loft(m,lambda y:h+U*y-a*.018-f*.024,a,f,[(.151,.026,.024),(.132,.098,.115),(.098,.128,.131),(.069,.117,.135),(.066,R,R+.037),(.043,R-.004,R+.029),(.034,.09,.115)],22,26)
        self.loft('amber',lambda y:h+U*y-a*.018-f*.024,a,f,[(.088,.123,.136),(.069,.121,.138)],23,22)
        if role==4:
            start=h+.122*U-.109*a
            self.stripe('milk',[start+.014*a,start-.053*a+.054*U,start-.142*a+.025*U,start-.202*a-.062*U,start-.241*a-.10*U],.028,23)
    elif role in (1,2):
        m='white' if role==1 else 'white'
        self.loft(m,lambda y:h+U*y-.028*f,a,f,[(.156,.013,.038),(.141,.082,.093),(.099,.113,.139),(.05,.111,.135),(.038,.105,.121)],22,26)
        if role==1:
            self.loft(m,lambda y:h+y*U-.131*f,a,f,[(.091,.032,.036),(.038,.087,.09),(-.028,.082,.082),(-.072,.046,.056),(-.078,.013,.023)],22,16)
        else:
            self.section(m,lambda y:h-y*U-(.046+.34*max(0,y-.055))*f,a,f,[(-.104,.099,.103),(.024,.118,.119),(.137,.127,.137),(.259,.184,.176),(.345,.222,.141)],22,math.pi-.15,math.tau+.16,.045)
    elif role==6:
        self.loft('neck',lambda y:h+y*U-.015*f,a,f,[(.132,.003,.008),(.123,.047,.055),(.10,.081,.099),(.069,.093,.107),(.035,.093,.119)],20,18)
        self.loft('hair',lambda y:h+y*U-.017*f,a,f,[(.103,.072,.087),(.085,.095,.112),(.052,.098,.12),(.044,.09,.109)],21,20)
    else:
        m='cap' if role==3 else 'rust' if role==5 else 'velvet'
        self.loft(m,lambda y:h+y*U-f*y*.4,a,f,[(.139,.013,.021),(.128,.077,.103),(.089,.099,.123),(.043,.106,.134),(.028,.103,.129)],22)
        if role==3:
            self.stripe(m if m in legacy.swatches else 'umber',[h-.079*f+.067*U,h-.107*f+.033*U,h-.108*f-.001*U,h-.096*f-.056*U],.028,22)
 def legs(self):
    a=self.a;f=self.f;K=self.K;P=self.P
    for k,c in enumerate('LR'):
        hip=K[c+'hip'];kn=K[c+'knee'];ank=K[c+'ankle'];ft=K['feet'][c]
        self.boot(ft,k)
        if self.dress:
            self.tube('calfwhite',kn,ank,[(.52,.041,1.08),(.69,.039,1.09),(.84,.033,1.1),(1.04,.031,1.05)],8+k,14)
        else:
            calf='calfwhite' if self.role in (0,4,5) else 'calf'
            self.tube(calf,kn,ank,[(-.1,.048,1),(.27,.067,1.2),(.59,.048,1.17),(.95,.034,1.11),(1.07,.035,1.05)],8+k,14)
            m={0:'rustic',3:'umber',4:'puff',5:'rustic'}[self.role]
            r={0:.103,3:.111,4:.133,5:.101}[self.role]
            self.tube(m,hip,kn,[(-.19,.069,1.09),(.04,.109,1.14),(.25,r,1.15),(.56,r*1.04,1.12),(.84,r,1.21),(1.02,r*.93,1.08),(1.1,.066,1)],5+k,20)
            self.tube(m,kn,ank,[(-.12,r*.87,1.18),(.02,r*.9,1.22),(.14,r*.82,1.11),(.25,.068,1.03)],5+k,16)
            self.tube(m,kn,ank,[(.19,.074,1.07),(.214,.082,1.09),(.284,.08,1.08),(.298,.072,1)],10+k,16)
    if not self.dress:
        self.loft(m,lambda y:P+y*U,a,f,[(.096,.18,.117),(.023,.196,.134),(-.08,.171,.123),(-.129,.048,.06)],5)
    else:self.skirt()
 def skirt(self):
    K=self.K;P=self.P;a=self.a;f=self.f
    hem=(.112 if self.role!=2 else .079)+.008*self.ripple
    def axes(z):
        def centre(c):
            hip=K[c+'hip'];kn=K[c+'knee'];ank=K[c+'ankle']
            u,v=(hip,kn) if z>kn[2] else (kn,ank)
            return u+(z-u[2])/(v[2]-u[2])*(v-u)
        l=centre('L');r=centre('R');delta=r-l
        u=np.clip((.99-z)/.91,0,1)
        pos=l*.5+r*.5
        pos=(.24*(1-u)+.56*u)*(pos-P)+P
        # Deflect folds in the direction of the advancing knee and keep full calf clearance.
        ns=.194+u*.087
        hw=.155+u*.156+abs(delta@f)*.33
        return pos+(z-pos[2])*U+f*(.010*math.sin(self.phase-.72)*u),ns,hw
    levels=np.linspace(P[2]+.106,hem,11)
    centers=[axes(z) for z in levels]
    rows=[(j,q[1],q[2]) for j,q in enumerate(centers)]
    center=lambda z:centers[int(z)][0]
    m={1:'green',2:'cloak',6:'monk'}[self.role]
    V=self.section(m,center,a,f,rows,5,folds=.062,ns=38)
    if self.role==1:
        apron=[(j,w+.025,h+.026) for j,w,h in rows[:10]]
        self.section('apron',center,a,f,apron,6,.60,2.57,.039,24)
    if self.role==2:
        for j in (8,11):self.stripe('brass',V[:,j],.006,5)
    self.stripe('trim',V[-1],.0055,5)
 def torso(self):
    A=self.A;B=self.B;P=self.P;S=self.S
    m=['jacket','market','bride','pottery','blue','courier','cowl'][self.role]
    def center(u):return S+(P-S+.07*U)*u
    r=self.span; fw=.15 if not self.woman else .133
    waist=.147 if self.woman else (.20 if self.role in (0,3,6) else .165)
    self.loft(m,center,A,B,[(-.12,.068,.072),(-.083,.138,.092),(-.016,r,.123),(.098,r+.012,fw),(.237,r+.008,fw+.008),(.37,r,fw),(.5,r-.009,fw-.005),(.69,waist,.13),(.86,waist+.011,.138),(1.02,waist+.013,.129),(1.07,waist,.115)],1,30)
    self.tube('neck',S-.028*U,self.K['head'],[(0,.078,1),(.49,.064,1.12),(.87,.059,1.17),(1,.058,1.12)],17)
    if self.role==3:
        # Shoulder yoke, trapezius and rolled collar share the same local axis
        # as the torso and cap. The neck emerges from the coat, not a thin post.
        top=self.K['head']
        self.loft('neck',lambda u:S*(1-u)+top*u,A,B,
            [(-.21,.108,.098),(.05,.105,.090),(.26,.087,.079),(.62,.074,.076),(.9,.067,.061)],17,28)
        self.loft('pottery',lambda u:S*(1-u)+top*u,A,B,
            [(-.37,.211,.136),(-.09,.203,.126),(.096,.155,.114),(.23,.113,.098),(.31,.095,.091)],1,28)
        self.loft('band',lambda u:S*(1-u)+top*u,A,B,
            [(.095,.127,.107),(.145,.125,.115),(.208,.112,.102),(.311,.100,.10),(.362,.083,.091)],4,27)
        self.stripe('maple',[S-.106*A+.045*U+.061*B,S-.078*A+.012*U+.112*B,S-.051*A-.059*U+.146*B,S-.034*A-.098*U+.17*B],.021,4)
    if self.role!=6:
        mm= ['belt','rose','gold','band','belt','belt'][self.role]
        r=.09 if self.role in (1,3) else .05
        self.loft(mm,lambda z:P+U*z,self.a,self.f,[(.05+r,.204,.164),(.05+.64*r,.216,.172),(.05+.25*r,.211,.169),(.05,.204,.166)],4)
        if self.role in [4,5]:self.stripe('clasp',[P+self.f*.15+U*z+self.a*q for q,z in [(-.03,.06),(-.03,.094),(.03,.094),(.03,.06),(-.03,.06)]],.006,4)
    if self.role in [0,4]:
        self.loft('ivory',lambda y:S+y*U+.025*B,A,B,[(.103,.092,.092),(.076,.117,.115),(.034,.097,.102)],19,20)
    elif self.role in [1,2,5]:
        self.loft('ivory',lambda y:S+y*U+.05*B,A,B,[(.060,.074,.066),(.027,.116,.098),(-.045,.137,.106)],19)
    if self.role==0:
        # Open overcoat, cut away from the forward-stepping knee.
        V=self.section('coat',lambda t:P-t*U+self.f*(.015+.012*math.sin(self.phase)*t),self.a,self.f,
          [(-.155,.191,.126),(-.1,.209,.147),(.025,.227,.176),(.14,.25,.215),(.32,.267,.293),(.491,.286,.346),(.535,.297,.353)],26,2.35,7.07,.042)
        for x in (V[:,0],V[:,-1],V[-1]):
            self.stripe('brass',x,.007,26)
    elif self.role==2:
        self.section('silk',lambda y:S-y*U-B*(.065+.102*y),A,B,[(-.049,.146,.091),(.016,.221,.147),(.128,.257,.161),(.176,.267,.17),(.282,.254,.151),(.424,.233,.161)],26,2.72,6.64,.059)
    elif self.role==4 and not self.alt:
        # Half-cape held on left shoulder, delayed behind the lower torso.
        ctr=lambda y:S-A*(.069+.087*y)-U*y-B*(.124+.118*y)+self.ripple*y*.02*A+(.012*math.cos(2*self.phase))*y*U
        V=self.section('blue',ctr,A,B,[(-.023,.123,.058),(.086,.213,.149),(.221,.218,.098),(.366,.231,.102),(.52,.255,.124),(.693,.269,.174),(.84,.258,.164),(.93,.271,.198)],26,2.45,5.96,.056)
        self.stripe('brass',V[-1],.009,26)
        self.stripe('brass',V[:,0],.006,26)
    elif self.role in (4,5):
        self.loft('tunic' if self.role==5 else 'coat',lambda z:P+z*U-.25*z*self.f,self.a,self.f,[(.047,.196,.154),(-.082,.221,.194),(-.165,.238,.265),(-.203,.251,.292)],26)
    elif self.role==6:
        self.loft('hood',lambda y:S+y*U,A,B,[(.089,.113,.105),(.066,.157,.162),(.02,.226,.177),(-.105,.293,.216),(-.127,.299,.209)],26)
        self.loft('cowl',lambda y:S+y*U-.132*B,A,B,[(.095,.131,.106),(.052,.156,.124),(-.134,.125,.127),(-.28,.031,.025)],24)
        self.loft('ivory',lambda y:P+y*U,self.a,self.f,[(.117,.202,.151),(.091,.208,.159),(.076,.218,.156)],4,23)
        self.stripe('corded',[P+.123*A+.122*B+.12*U,P+.115*A+.194*B-.091*U,P+.159*A+.28*B-.296*U+self.ripple*.032*A],.014,4)
    elif self.role==3:
        self.stripe('russet',[P-.126*A+.118*B+.11*U,P-.131*A+.168*B-.021*U,P-.146*A+.198*B-.165*U],.029,4)
 def arms(self):
    K=self.K;S=self.S;A=self.A;B=self.B;role=self.role
    crate=S+.323*B-.275*U
    cbox=(.238,.158,.144)
    fingers=[]
    for j,c in enumerate('LR'):
        side=2*j-1;sh=K[c+'shoulder']
        amount=[.55,.47,.41,.78,.68,1.06,.08][role]
        drive=side*self.swing*amount
        # loose contralateral swing
        v0=unit(-U+.15*side*A+B*(.34*drive-.06))
        e=sh+.303*v0
        d=unit(-U+.045*side*A+B*(.19+.53*drive))
        w=e+.247*d
        target=None
        if self.loaded:
            hand=crate+cbox[0]*side*A-.125*U+.013*B
            target=hand+.014*A*side-.066*B-.005*U
        elif role==1 and j==1:
            target=sh+.17*A-.491*U+(.075+.042*self.swing)*B
            hand=target-.057*U+.051*A+.031*B
        elif role==0 and j==1:
            target=sh+.052*A-.448*U+.209*B
            hand=target-.05*A-.045*U+.065*B
        elif role==6:
            target=S+B*(.193+side*.014)+side*.078*A-U*(.365+.016*side)
            hand=target-.085*side*A+.02*U
        elif role==2 and j==1:
            target=S+.155*A-.191*U+.186*B
            hand=target-.062*A+.053*U
        elif role==4 and j==0:
            target=S-.196*A-.39*U-.058*B
            hand=target-.045*U+.051*A-.025*B
        if target is not None:
            w=target;d=unit(hand-w)
        else:hand=w+.13*d
        g=self.gesture if j==0 and role!=6 and not self.loaded else 0
        if g>0:
            hi=sh+.26*B-.065*A-(.144 if self.action=='talk' else .019)*U
            hd=unit(.65*U+.68*B-.23*A)
            hand_length=np.linalg.norm(hand-w)
            w=w*(1-g)+hi*g
            d=unit((1-g)*d+hd*g)
            if target is None:
                q=min(g/.09,1.)
                gsize=q*q*(3-2*q)
            else:gsize=g
            hand=w+(hand_length*(1-gsize)+.134*gsize)*d
        if target is not None or g>0:
            jnt=joint(sh,w,.405*side*A-.92*U-.12*B,.303,.247)
            if target is None and g<.09:
                u=min(1.,g/.09)
                e=e+(jnt-e)*u*u*(3-2*u)
            else:
                e=jnt
        K[c+'elbow']=e;K[c+'wrist']=w;K[c+'hand']=hand
        top=['jade','linen','bride','linen','blue','linen','monk'][role]
        wr=.088 if role in (1,3,4,5) else .077
        self.tube(top,sh,e,[(-.123,.031,1),(-.052,.067,1.1),(.14,wr,1.14),(.31,wr*1.13,1.13),(.66,wr*1.15,1.12),(.91,.078,1.04),(1.035,.064,1)],28+j,18)
        if role in [1,3,5]:
            self.tube('fold',sh,e,[(.759,.082,1.12),(.8,.096,1.05),(.89,.088,1.02),(.97,.083,1.12),(1,.058,1.1)],30+j)
            self.tube('arm',e,w,[(-.1,.048,1),(.15,.056,1.1),(.64,.038,1.05),(.99,.031,1.03),(1.08,.027,1.11)],32+j)
        else:
            fw=.117 if role==6 else .078
            self.tube(top,e,w,[(-.18,.057,1),(-.01,.075,1.11),(.43,fw,1.09),(.72,fw*.95,1.01),(1,fw*.91,1.05),(1.03,.029,1)],28+j)
            if role!=6:self.tube('ivory',e,w,[(.78,.083,1),(.83,.089,1.1),(1.00,.09,1),(1.06,.034,1)],30+j)
        if target is not None or (role==5 and j==1):
            self.tube('grip',w,hand,[(-.12,.022,1),(.13,.032,1.1),(.6,.041,1.1),(.93,.035,1.11),(1.2,.018,1)],32+j)
        else:
            # Relax the free fingers and align the thumb with the wrist.
            self.tube('hand',w,hand,[(-.08,.018,1),(.08,.028,1.17),(.48,.029,1.29),(.69,.025,1.22),(.98,.016,1.12),(1.04,.006,1)],32+j,12)
            self.stripe('knuckle',[w+.014*d+.018*B,w+.052*d+.038*B,w+.094*d+.024*B],.012,32+j)
        fingers.append(hand)
    self.props(fingers[1],crate,cbox)
 def props(self,hand,crate,cbox):
    A=self.A;B=self.B;K=self.K
    if self.loaded:
        self.box(crate,A,B,cbox,'oak',38)
        for side in (-1,1):
            self.box(crate+.176*side*A,A,B,(.017,.163,.148),'walnut',39)
            self.box(crate+.075*side*U,A,B,(.24,.161,.006),'binding',39)
            self.box(crate+.231*side*A,A,B,(.014,.158,.153),'maple',39)
        self.box(crate+.146*U,A,B,(.234,.015,.004),'walnut',39)
        for sg in (-1,1):
            g=crate+.246*sg*A
            self.box(g,A,B,(.01,.123,.012),'binding',39)
            for dz in (-.09,.09):
                self.box(g+U*dz,A,B,(.007,.149,.005),'walnut',39)
            for dy in (-.137,.137):
                self.box(g+B*dy,A,B,(.009,.017,.147),'walnut',39)
            self.stripe('knuckle',[g-.17*U-.04*B,g-.129*U-.02*B+sg*.016*A,g-.095*U+.032*B+sg*.015*A],.035,32+(sg+1)//2)
        self.stripe('tan',[crate-.156*A+.167*B-.112*U,crate+.169*A+.167*B+.103*U],.025,39)
    elif self.role==1:
        mid=hand-.233*U+.013*math.cos(self.phase-.84)*B
        self.loft('straw',lambda z:mid+z*U,A,B,[(.081,.025,.046),(.078,.104,.149),(.05,.121,.152),(-.047,.109,.125),(-.088,.089,.112),(-.094,.02,.022)],36,24)
        self.stripe('maple',[mid-.143*B+.073*U,mid-.101*B+.185*U,hand,mid+.103*B+.181*U,mid+.142*B+.071*U],.012,36)
        self.stripe('umber',self.rim(mid+.064*U,.116,.153),.011,36)
        self.stripe('milk',[mid+.016*A+.023*B+.091*U,mid+.109*A+.03*B+.078*U,mid+.118*A+.05*B-.038*U],.046,36)
    elif self.role==0:
        mid=hand-.099*B+.062*U+.06*A
        self.box(mid,A,B,(.037,.124,.159),'string',38)
        for sg in [-1,1]:
            self.box(mid+sg*.039*A,A,B,(.006,.129,.164),'walnut',39)
        self.box(mid+.126*B,A,B,(.042,.013,.159),'maple',39)
        self.box(mid+.01*U,A,B,(.046,.137,.012),'binding',39)
        self.box(mid+.052*A+.08*B,A,B,(.007,.019,.021),'brass',39)
        self.stripe('knuckle',[hand-.02*B,hand+.033*B+.03*A,hand+.04*B+.069*A,hand+.018*B+.106*A],.018,33)
    elif self.role==5:
        d=unit(.69*U-.79*B)
        self.tube('paper',hand-.126*d,hand+.176*d,[(0,.007,1),(.01,.03,1),(.95,.029,1),(1,.018,1)],38)
        self.cord('wine',hand+.053*d,hand+.072*d,.033,39)
 def rim(self,p,w,h):
    return [p+self.A*w*math.cos(x)+self.B*h*math.sin(x) for x in np.linspace(0,math.tau,18)]
 def box(self,p,a,b,ext,material,group):
    a=unit(a*(1,1,0));b=unit(b*(1,1,0))
    basis=np.stack([a,b,U])
    coords=signs*ext@basis+p
    col=legacy.swatches[material][0]
    v=np.zeros((24,10))
    v[:,:2]=project(coords);v[:,2]=coords[:,1]+100
    normal=boxnormal@basis
    light=(normal@legacy.light)[:,None]
    v[:,3:6]=v[:,6:9]=(col*(.89+.18*light)+np.minimum(0,light)*np.array([22,15,6]))
    v[:,9]=group
    self.v.append(v);self.tr.append(boxtri+self.n);self.n+=24
 def assemble(self):
    self.legs();self.torso();self.cap(self.K['head'],self.K['look']);self.arms()
    return self

@functools.lru_cache(None)
def openmesh(M,N):
    a=np.arange((M-1)*N)
    a=a[a%N<N-1]
    return np.stack([a,a+1,a+N,a+1,a+N,a+N+1],1).reshape(-1,3)
signs=[];boxnormal=[];boxtri=[]
for k in range(3):
    for sg in [-1,1]:
        offs=len(signs)
        for x,y in [(-1,-1),(-1,1),(1,1),(1,-1)]:
            row=[0]*3;row[k]=sg;row[(k+1)%3]=x;row[(k+2)%3]=y
            signs.append(row);boxnormal.append(np.eye(3)[k]*sg)
        boxtri.extend(np.array([[0,1,2],[0,2,3]])+offs)
signs=np.array(signs);boxnormal=np.array(boxnormal);boxtri=np.array(boxtri)
