"""Discrete counter jobs built on the existing Lisbon rig and cloth library."""
from inspect_cast import q, U, unit
import math
import numpy as np
from loadwalk import joint

def fade(a,b,t):
    k=max(0,min(1,(t-a)/(b-a)))
    return k*k*(3-2*k)
def bell(a,b,c,d,t):
    return fade(a,b,t)*(1-fade(c,d,t))
class Seller(q.Citizen):
    def __init__(self,key,pose,phase,active):
        self.key=key
        self.g=phase
        self.offer=active
        a=phase*2*math.pi
        wave=bell(.00,.24,.6,.97,phase)
        nod=bell(.048,.195,.216,.41,phase)+.38*bell(.68,.742,.76,.89,phase)
        attend=wave*active
        self.present=attend
        k=pose.copy()
        f=k['f'];l=k['a']
        searching=(1-active)*bell(.05,.28,.46,.92,phase)
        lean=.054*(nod*active)+.102*searching
        k['pelvis']=k['pelvis']+.084*math.sin(a)*l*(.84 if not active else .39)+.046*attend*f-.5*lean*U
        k['turn']=.037+.24*math.sin(a)*(1-active)-.27*attend+(.34*bell(.38,.54,.62,.82,phase) if active else .12*searching)
        k['gesture']=0;k['idle']=1
        roles=[(1,True),(0,False),(1,False),(4,True)]
        super().__init__(*roles[key],k,'talk',3.1*phase)
        shift=lean*f+(.012*math.sin(a)-.4*lean)*U+.041*attend*l
        self.S+=shift
        for key2 in ['head','neck','Lshoulder','Rshoulder']:self.K[key2]+=shift
        self.K['head']+=lean*(.61*f-.32*U)
        self.K['look']=unit(self.K['look']-2.85*lean*U)
    def arms(self):
        S,A,F=self.S,self.A,self.B
        t=self.g;k=self.key
        a=2.*math.pi*t
        response=bell(.09,.32,.51,.89,t)*self.offer
        palm=bell(.23,.39,.42,.57,t)*self.offer
        sweep=bell(.40,.62,.71,.92,t)*self.offer
        rest=(1.-self.offer)*bell(.03,.34,.47,.97,t)
        hands=[]
        for j,c in enumerate('LR'):
            side=2*j-1
            sh=self.K[c+'shoulder']
            x=.18*side;reach=.244;drop=.359
            # The four jobs face the wares rather than performing a shared loop.
            if k==0:
                x+=(-.142*response+.077*sweep-.117*rest) if not j else -.034*rest
                reach+=.10*response+.033*rest
                drop-=((.240*response+.094*palm) if not j else .139*sweep)+.072*rest
            elif k==1:
                x+=.099*(sweep+rest) if not j else -.216*response
                drop-=(.335*response+.136*palm-.056*sweep) if not j else .168*response
                reach+=.137*sweep-.056*response
            elif k==2:
                x-=side*.092*(response+rest)
                drop-=(.17+.125*j)*response+.117*sweep+.058*rest
                reach+=.095*response
            else:
                x+=.21*response if not j else -.134*response+.064*sweep
                drop-=(.253*response+.088*sweep) if j else (.148*response+.221*sweep)
                reach+=.058*(sweep+response)+.08*rest
            w=S+x*A+reach*F-(drop+.017*math.sin(a+j*.8))*U
            e=joint(sh,w,.64*side*A-.93*U-.41*F,.297,.245)
            direction=unit(.56*F+(.98*response+.86*palm-.11)*U-.46*side*A)
            hand=w+.111*direction
            self.tube(['linen','jade','linen','blue'][k],sh,e,[(-.15,.057,1),(.09,.078,1.05),(.47,.081,1.06),(.92,.065,1.07),(1.15,.061,1.)],28+j,14)
            self.tube(['linen','jade','linen','blue'][k],e,w,[(-.16,.056,1),(.31,.062,1.03),(.83,.044,1.05),(1.01,.047,1.01)],28+j,14)
            self.tube('ivory',e,w,[(.76,.052,1.09),(.948,.055,1.11),(1.045,.046,1.)],30+j)
            self.tube('hand',w,hand,[(-.12,.019,1),(.16,.028,1.21),(.48,.036,1.17),(.82,.029,1.12),(1.06,.013,1.)],32+j,12)
            self.stripe('knuckle',[w+.032*direction+.02*F,w+.061*direction+.04*F,hand+.012*F],.014,32+j)
            hands.append(hand)
        if k==2:
            a,b=hands
            for z in [0.,.019,.037]:
                self.stripe('milk',[a-z*U,(a+b)*.5+F*.045-U*(.075+z),b-z*U],.013,38)
        if k==3:
            a,b=hands
            for t0 in np.linspace(0,1,8):
                v=a*(1-t0)+b*t0+.02*F
                self.stripe('brass' if t0>.85 else 'wine',[v,v-.073*U+.035*F,v-.21*U+.015*F],.022,38)
