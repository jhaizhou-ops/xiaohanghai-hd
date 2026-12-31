"""Bake local clothing on the town skeleton. Position, gaze and grip stay in rig space."""
import sys,math,subprocess as sp
from pathlib import Path
from concurrent.futures import ProcessPoolExecutor
here=Path(__file__).resolve().parent
sys.path[:0]=[str(here.parent),str(here.parents[1]/'square')]
from ensemble import q, U, right, render, SQUARE
import cast
class Cloth:
    def loft(self,mat,*args,**kwargs):
        super().loft(mat,*args,**kwargs)
        if mat in ('face','neck','hand','knuckle'):
            self.v[-1][:,6:9]-=([45,61,57] if self.region=='cape' else [31,43,42] if self.region in ('konkan','strait') else [17,26,26])
    def cap(self,h,f):
        a=right(f)
        if self.region=='indies' and (self.role==4 or self.alt and self.role==0):
            super().cap(h,f)
            return
        q.textile.Figure.head(self,h,f)
        if self.region in ('min','wa','han'):
            self.n-=len(self.v.pop());self.tr.pop()
            if self.woman or self.region=='wa':
                for z,x in [(.076,-.064),(.123,-.053),(.154,-.05)]:
                    self.loft('hair',lambda w:h+w*U+x*f,a,f,[(z+.049,.044,.045),(z,.087,.082),(z-.051,.077,.076)],21)
                self.stripe('brass' if self.woman else 'binding',[h-.071*f+x*a+(.145+x*.22)*U for x in [-.117,.114]],.009,22)
                if self.woman:
                    self.loft('wine',lambda z:h+z*U-.075*f+.081*a,a,f,[(.17,.011,.013),(.134,.048,.037),(.106,.028,.034)],22)
            elif self.region=='han' and self.role not in (3,5):
                # High crown above a broad horsehair brim, with two ties.
                def center(z):return h+z*U-.027*f
                self.loft('inksoft',center,a,f,[(.257,.057,.069),(.248,.089,.102),(.053,.115,.129),(.04,.133,.144)],22,32)
                self.loft('binding',center,a,f,[(.072,.117,.129),(.057,.253,.252),(.041,.266,.262),(.029,.122,.133)],22,32)
                for sign in (-1,1):
                    self.stripe('binding',[center(.048)+sign*.126*a,center(-.083)+.073*f+sign*.093*a,center(-.152)+.09*f],.006,23)
            elif self.role in (3,5):
                self.loft('straw',lambda z:h+z*U,a,f,[(.187,.014,.012),(.051,.243,.251),(.022,.276,.279),(.012,.07,.07)],22,35)
                self.loft('tan',lambda z:h+z*U,a,f,[(.033,.27,.267),(.019,.281,.284)],22,35)
            else:
                self.loft('inksoft',lambda z:h+z*U-.016*f,a,f,[(.165,.026,.029),(.151,.086,.092),(.119,.121,.129),(.035,.127,.139),(.027,.118,.126)],22,24)
                self.loft('binding',lambda z:h+z*U-.016*f,a,f,[(.062,.129,.143),(.036,.129,.143)],22)
                self.stripe('clasp',[h+.124*f+z*U for z in (.04,.062)],.011,23)
                if self.role==0:self.loft('hair',lambda z:h+U*z+.072*f,a,f,[(-.068,.062,.035),(-.098,.039,.04),(-.151,.018,.03)],21)
            return
        if self.region=='indies':
            self.n-=len(self.v.pop());self.tr.pop()
            if self.woman and self.alt:
                self.loft('russet',lambda z:h+z*U-.026*f,a,f,
                        [(.171,.032,.04),(.13,.115,.119),(.071,.133,.143),(.027,.131,.149)],22)
                self.loft('wine',lambda z:h+z*U-.144*f,a,f,[(.086,.033,.056),(.018,.089,.089),(-.079,.047,.043)],22)
                return
            self.loft('straw',lambda z:h+z*U-.021*f,a,f,
                    [(.151,.073,.091),(.143,.123,.13),(.045,.135,.145),(.026,.241,.232),(.01,.257,.251),(.009,.084,.087)],22,32)
            self.loft('binding',lambda z:h+z*U-.021*f,a,f,[(.076,.136,.143),(.051,.14,.147)],22)
            return
        self.n-=len(self.v.pop());self.tr.pop()
        # The floating crown, scarf and hair all use the moving head joint.
        if self.region=='strait':
            if self.woman:
                for z,x in [(.099,-.07),(.121,-.065),(.144,-.048)]:
                    self.loft('hair',lambda w:h+w*U+x*f,a,f,[(z+.06,.039,.035),(z,.094,.096),(z-.055,.083,.091)],21)
                self.stripe('brass',[h-.085*f+x*a+.127*U for x in [-.132,.13]],.012,22)
                for x in [-1,1]:
                    self.stripe('brass',[h+.096*a*x+u*U for u in (-.013,-.067)],.014,23)
            elif self.role in (3,5) or self.action=='walk' and self.role==0:
                # Interwoven sun hat with bound edge.
                self.loft('straw',lambda z:h+z*U,a,f,[(.197,.019,.023),(.112,.139,.143),(.024,.259,.256),(.011,.27,.261),(.009,.076,.076)],22,36)
                self.loft('tan',lambda z:h+z*U,a,f,[(.028,.264,.257),(.013,.273,.266)],22,36)
            else:
                self.loft('slate',lambda z:h+z*U-.018*f,a+.17*U,f,[(.161,.045,.06),(.132,.095,.11),(.09,.133,.151),(.026,.12,.134)],22)
                self.loft('clasp',lambda z:h+z*U-.016*f,a+.17*U,f,[(.056,.134,.151),(.043,.133,.15)],22)
                self.loft('slate',lambda z:h+z*U-.122*f-.058*a,a,f,[(.238,.005,.008),(.167,.044,.035),(.062,.06,.054)],22)
            return
        west=self.region=='cape'
        if self.woman:
            # Gathered folds of a tied kerchief, or a light shoulder veil.
            col='russet' if west and self.role==1 else 'slate' if west else 'milk'
            if self.region=='konkan':col='wine' if self.role==1 else 'spinach'
            self.loft(col,lambda z:h+z*U-.025*f,a,f,
                [(.17,.023,.023),(.138,.106,.103),(.077,.135,.143),(.04,.141,.153),(.028,.126,.128)],22)
            self.loft(col,lambda z:h+z*U-.113*f,a,f,
                [(.104,.078,.064),(.047,.129,.093),(-.06,.128,.064),(-.14,.152,.066),(-.216,.195,.056),(-.31,.18,.064)],22)
            if west:
                self.loft('corded',lambda z:h+z*U-.102*f+.082*a,a,f,[(.225,.025,.038),(.18,.091,.072),(.11,.085,.065),(.07,.038,.031)],22)
            for sign in [-1,1]:
                self.stripe('brass',[h+.108*a*sign+u*U for u in (-.03,-.081)],.013,23)
        else:
            col='straw' if self.role==3 else 'milk' if self.alt else 'corded'
            if self.region=='konkan':col=['russet','milk','milk','corded','straw','slate'][self.role]
            tilt=(.19 if self.role==4 else -.11)
            def crown(z):return h+z*U-.022*f
            self.loft(col,crown,a,f,[(.165,.016,.021),(.14,.099,.112),(.095,.131,.132),(.023,.111,.125)],22)
            for j in range(2 if west else 3):
                z=.043+.028*j
                self.loft('slate' if west and j==1 else col,crown,a+tilt*(-1)**j*U,f,[(z+.034,.124,.135),(z+.021,.142,.154),(z,.147,.154),(z-.019,.13,.139)],22)
            if self.role==0:
                self.loft('hair',lambda z:h+U*z+.069*f,a,f,[(-.045,.068,.029),(-.087,.072,.05),(-.16,.034,.032)],21)
    def torso(self):
        super().torso()
        if self.region=='indies':
            self.loft('russet' if self.alt else 'slate',lambda z:self.P+z*U,self.a,self.f,
                [(.12,.204,.167),(.105,.219,.184),(.061,.224,.181),(.04,.204,.167)],4)
            return
        a,b,p,s=self.A,self.B,self.P,self.S
        c='rustic' if self.role==3 else ('jade','green','rose','cap','blue','sand')[self.role]
        if self.role not in (1,2):
            bottom=.31 if self.role==3 else .54
            self.section(c,lambda v:p-v*U+.023*v*self.swing*b,a,b,
                         [(-.105,.181,.146),(.02,.211,.181),(.23,.228,.213),(.28,.237,.224),(bottom,.249,.25+.039*abs(self.swing))],1)
        self.loft('wine' if self.role!=1 else 'spinach',lambda z:p+z*U,self.a,self.f,
                  [(.15,.21,.17),(.123,.224,.18),(.055,.23,.185),(.034,.211,.179)],4)
        for z in (.048,.121):
            self.loft('brass',lambda h:p+h*U,self.a,self.f,[(z,.231,.186),(z+.008,.231,.186)],4)
        if self.region in ('min','wa','han'):
            if self.region=='han':
                if self.woman:
                    self.loft('milk',lambda z:p+U*z,a,b,[(.259,.176,.173),(.163,.199,.184),(.09,.23,.193)],4)
                    self.stripe('wine',[s+.15*b-.13*U,p+.194*b+.143*U,p+.213*b-.175*U+.044*a],.019,26)
                elif self.role not in (3,5):
                    self.loft('slate' if self.alt else 'milk',lambda v:p-v*U+.041*v*self.swing*b,a,b,
                                [(-.14,.193,.163),(.08,.23,.224),(.46,.266,.287),(.68,.288,.328)],1)
            # Crossed collar, woven edges, broad sash, hanging panels.
            for side in (1,-1):
                for w in (-.027,-.009,.009,.027):
                    ends=[s+(.082*side+w)*a+.05*U+.09*b,
                          s+(.08*side+w)*a-.022*U+.135*b,
                          s+(.04*side+w)*a-.077*U+.16*b,
                          s+w*a-.151*U+.172*b]
                    if side==-1:ends.extend([s+(.089+w)*a-.237*U+.17*b,p+(.155+w)*a+.153*U+.155*b])
                    self.stripe('milk' if w<-.019 else 'slate' if not self.woman else 'russet',ends,.014,26)
            self.loft('wine' if self.woman else 'inksoft',lambda z:p+U*z,self.a,self.f,[(.185,.207,.162),(.14,.223,.179),(.078,.227,.187),(.066,.212,.17)],4)
            return
        if self.region in ('konkan','strait'):
            # Shoulder drape wraps around the body; paired selvages turn with the spine.
            drape='wine' if self.region=='konkan' else 'slate'
            for sign in (1,-1):
                for w in [-.068,-.044,-.02,.004,.028,.052,.076]:
                    loop=[(s*(1.-u)+p*u+(.145-.274*u+w)*a+sign*depth*b+U*.067) for u,depth in [(0.,.01),(.11,.14),(.24,.155),(.5,.171),(.75,.181),(1.,.191)]]
                    self.stripe('brass' if w in (-.068,.076) else drape,loop,.01 if w in (-.068,.076) else .019,26)
            return
        self.loft('milk' if self.role!=3 else 'tan',lambda z:s+U*z,a,b,[(.075,.098,.113),(.022,.177,.138),(-.034,.211,.158),(-.082,.207,.162)],4)
class Guest(Cloth,q.Citizen):pass
class Vendor(Cloth,cast.Seller):pass
def bake(job):
    region,bank,index=job
    Cloth.region=region
    q.Citizen=Guest
    cast.Seller=Vendor
    return cast.build(index) if bank else render(SQUARE[index],near=True)
def make(region,pool):
    for bank,size,slots in [(False,'192:240',range(4,12)),(True,'156:196',range(10))]:
        path=here/(region+('Bank' if bank else 'Walk')+'.rgba')
        cmd=['ffmpeg','-y','-loglevel','error','-f','rawvideo','-s','256x320','-pix_fmt','rgba','-i','-','-vf',f'scale={size}:flags=lanczos,tile=24x{len(slots)*2}','-frames:v','1','-pix_fmt','rgba','-f','rawvideo',path.with_suffix('.tmp')]
        with sp.Popen(cmd,stdin=sp.PIPE) as ff:
            for payload in pool.map(bake,[(region,bank,i) for i in slots]):ff.stdin.write(payload)
        assert ff.returncode==0
        path.with_suffix('.tmp').replace(path)
        print(path,flush=True)
if __name__=='__main__':
    with ProcessPoolExecutor(5) as pool:
        for region in sys.argv[1:] or ['cape','souk','konkan','strait','indies','min','wa']:make(region,pool)
