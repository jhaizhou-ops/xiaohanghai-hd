"""An extension of the chart to the east. Bake the cliff lip and the
undercut independently of the walkable top, sharing one wave-cut line."""
import numpy as np
from scipy.ndimage import gaussian_filter1d
from scipy.interpolate import PchipInterpolator

def build(X,Z,H,beachMix,rough,joints,mesh,smooth):
    rng=np.random.default_rng(35456)
    right=np.s_[:,1184:]
    x=X[right];z=Z[right]
    axis=x[0];n=len(axis)
    def wave(s,n=n):
        w=gaussian_filter1d(rng.normal(size=n),s*2)
        return w/w.std()
    def section(seq):
        return PchipInterpolator(*np.asarray(seq).T)(axis)
    contour=section([(80,294),(112,237),(139,199),(164,182),(201,211),
        (225,208),(252,172),(266,163),(273,142),(284,146),(303,135),
        (320,151),(354,189),(393,201),(413,208),(446,166),(482,192),(512,252)])
    height=section([(80,0),(110,6),(129,18),(155,22),(177,5),(188,0),
        (210,0),(231,4),(251,27),(266,33),(288,29),(302,24),(325,19),
        (347,5),(374,0),(398,0),(412,6),(441,27),(474,13),(512,0)])
    mass=smooth(0,11,height)
    contour+=wave(7)*1.87+wave(2)*.47+wave(.5)*.12
    # Detached wedges and slipped blocks interrupt the chalk scarp. Use
    # these SAME locations on the downs, the wall and the rockfall fan.
    scars=[(151.,6.2,4.1),(243.,4.2,3.8),(259.,5.,6.9),(278.,9.5,6.4),
           (298.,4.3,3.3),(316.,6.9,5.1),(341.,4.7,2.6),(440.,7.3,5.6),(459.,4.2,3.)]
    def scarsAt(x):
        return sum(d*smooth(-w,-.44*w,x-p)*(1.-smooth(.4*w,.84*w,x-p)) for p,w,d in scars)
    retreat=scarsAt(axis)
    contour+=retreat*.57
    crest=np.maximum(0,height+mass*(1.42*wave(9)+.31*wave(2.2)+.115*wave(.5)))
    crest=np.maximum(0,crest-.67*retreat)
    # Back slopes fold into a lower valley. Complete the bank gradually
    # across the opening so distant peaks from the west still show through.
    run=z-contour
    inland=gaussian_filter1d(crest,24)
    meadow=13.+5.5*wave(44)+3.8*np.cos(x*.035+z*.044)+2.2*np.sin(x*.041-z*.057)
    cap=crest+1.27*np.sin(.057*run+.02*x)+.089*rough[right]
    cap+=(inland-crest)*smooth(8.,53.,run)
    cap+=(meadow-inland)*smooth(4.,114.,run)
    cap+=3.6*np.exp(-((run-36.)/21)**2)
    cap-=smooth(139,220,run)*33
    hinge=smooth(3.,13.,height)*smooth(131,143,axis)*(1.-smooth(475,485,axis))
    wall=np.minimum(cap,run*7.-14.-retreat*2.7)
    wall=wall*hinge+(1.-hinge)*np.minimum(cap,run*.224-1.42)
    shelf=.14*run+smooth(9,67,run)*(6.4+rough[right]*.43)
    ground=np.maximum(shelf*(1.-smooth(42,132,run)),wall)+joints[right]*.067
    ground=np.minimum(ground,(471-z)*.56)
    ground=np.minimum(ground,(493-x)*.52)
    cut=smooth(100,143,x)
    H[right]=H[right]*(1-cut)+ground*cut
    beachMix[right]=cut*(1-mass)*smooth(-30,1,run)*(1.-smooth(17,39,run))
    # Remnant stacks lean with the strata; isolated shelves in the lee.
    for px,pz,rx,rz,hh in [(243,149,7.2,6.1,15.8),(237,154,6.8,4.7,7.6),
            (229,151,4,3,4.1),(326,130,4.4,6.1,14.1),(332,129,3.9,3.6,6.1),
            (347,145,7.4,4.8,4.1),(362,153,3.2,3,3.7),(169,158,9,7.3,4.1),
            (145,145,7.3,6.8,9.2),(153,150,4.7,5,5.1),(420,141,8,5.5,8.1)]:
        m=np.s_[215:375, int(2*(px-100)):int(2*(px-60))]
        a=x[m]-px; b=z[m]-pz
        q=a+.42*b+joints[right][m]*.57
        w=b-.19*a+rough[right][m]*.34
        inside=1-(abs(q/rx)**2.91+abs(w/rz)**2.53)**.36
        # Lean against the dip and cut two sloping planes across the
        # summit. A detached lower slab and the apron outlive the tip.
        top=hh+.27*a-.39*b+rough[right][m]*.47
        top-=np.minimum(hh*.41,np.clip((a+1.07*b+1.)*2.6,0,None))
        top+=.37*np.tanh(3.7*np.sin(.94*a+.41*b))
        block=np.minimum(top,np.maximum(0,inside-.09)*hh*3.49+inside*3.1)
        block+=rough[right][m]*.29
        block+=.33*np.tanh(np.sin(block*2+.2*a)*3.12)*smooth(.6,4,block)
        if hh>6: block=np.minimum(block,2.6+rough[right][m]*.42)
        H[right][m]=np.maximum(H[right][m],block)
        beachMix[right][m]*=1.-smooth(-4,0,block)
    # Fold a surface back across the top. A notched ledge below high
    # water and joints rising obliquely prevent a straight curtain wall.
    # Dense sampling in steep areas. Generate longitudinal fractures
    # with independent inclinations and variable fall lengths.
    n0=n
    samples=np.linspace(0,n0-1,(n0-1)*2+1)
    def up(a):return np.interp(samples,np.arange(n0),a)
    axis0,crest0=axis,crest
    axis,crest,contour,mass,height=map(up,[axis,crest,contour,mass,height])
    n=len(axis)
    rows=48
    t=np.linspace(0,1,rows)[:,None]
    yy=t*(crest+2.76)-2.2
    xx=axis+.035*yy+.12*mass*np.sin(.21*axis+.24*yy)
    R=scarsAt(xx+.091*yy)
    fracture=np.zeros_like(xx)
    breaks=np.zeros_like(xx)
    course=.097*xx+.18*up(wave(4.1))+yy
    for centre in [143,150,161,242,249,255,263,269,272.5,282,285,287,300,305,319,323,334,427,436,448,450,462,471]:
        dip=rng.uniform(-.16,.18)
        line=np.abs(xx-centre+dip*yy+.12*np.sin(course*.69))
        erode=rng.uniform(.4,1.6)
        fracture+=np.maximum(0.,1.-line/rng.uniform(.5,1.61))*erode
        breaks+=np.exp(-line*4.)*min(1.,erode)
    irregular=gaussian_filter1d(rng.standard_normal(xx.shape),1.2,axis=1)
    irregular=gaussian_filter1d(irregular,1.,axis=0)
    layer=np.zeros_like(xx)
    for level,ledge,thick in [(26.3,.28,.65),(29.6,.12,.28),(31.2,.39,1.44),(34.,.33,.5),(39.,.42,1.2),(41.2,.16,.33),(44.9,.29,.54),(49.7,.52,1.9),(56.,.24,.71),(61.,.26,.5),(66.,.39,.61)]:
        layer-=ledge*np.exp(-((course-level+irregular*.46)/thick)**2)
    topCut=smooth(.14,.81,t)*R*.71
    chip=.39*up(wave(1.34))+.39*irregular+.13*up(wave(.43))
    edge=contour-3.62+mass*(chip+layer+fracture+topCut)
    edge+=mass*(2.28*np.exp(-((yy-1.33)/1.28)**2)-.64*np.exp(-((yy-3.07)/.74)**2))
    # Surf caves occur only along selected faults.
    caves=np.zeros_like(xx)
    for xc,r,w in [(149.,3.4,2.),(266.,5.8,4.),(280.,4.1,3.),(307.,4.5,3.6),(455.,5.4,3.5)]:
        inside=((xx-xc-.19*yy)/w)**2+((yy-.71)/r)**2
        caves+=smooth(.0,.6,1.-inside)
    edge+=caves*4.06
    edge+=smooth(.918,1.,t)*mass*1.38
    edge[-2]=contour+3.1+up(retreat)*.69
    yy[-2]=crest+.23+.084*up(wave(5.))
    edge[-1]=contour+np.clip(crest/7+5,5,13)+.7*up(retreat)
    yy[-1]=crest-.86;xx[-1]=axis
    yy+=.041*mass*irregular
    # Both ends dive below the local beach instead of exposing the
    # cut through the strip at a cove boundary.
    taper=smooth(132.,141.,axis)*(1-smooth(477.,485.,axis))*smooth(2.27,7.5,height)
    yy=yy*taper-2.72*(1.-taper)
    edge+=5.4*(1.-taper)
    # Close the profile against the continuous ground at slide margins.
    edge[-1]+=5.4
    yy[-1]-=2.2
    pos=np.stack([xx,yy,edge],-1)
    normal=np.cross(np.gradient(pos,axis=0),np.gradient(pos,axis=1))
    normal/=np.maximum(1e-6,np.linalg.norm(normal,axis=2,keepdims=True))
    mineral=.92-.166*breaks-.062*fracture-.048*up(wave(2))+.146*irregular
    mineral*=1.-.56*caves
    mineral*=1.-.24*smooth(.0,.75,topCut)*np.exp(-((yy-3.)/3.4)**2)
    col=mineral[:,:,None]*np.array([.947,.892,.805])
    turf=smooth(.947,.991,t)
    col=col*(1.-turf[:,:,None])+turf[:,:,None]*[.31,.381,.136]
    grid=np.arange(rows*n).reshape(rows,n)
    used=(axis>132)&(axis<486)&(height>2.2)
    a=grid[:-1,:-1][:,used[:-1]].ravel()
    tri=np.vstack([np.c_[a,a+n,a+1],np.c_[a+n,a+1+n,a+1]])
    # Compact the position, tint and normal arrays to the exposed spans.
    ids,tri=np.unique(tri,return_inverse=True)
    cliff=mesh(pos.reshape(-1,3)[ids],normal.reshape(-1,3)[ids],col.reshape(-1,3)[ids],11)
    tri=tri.reshape(-1,3)
    row=np.abs(yy).argmin(0)
    cutline=edge[row,np.arange(n)][::2]
    foot=np.full_like(X,-50);roof=np.full_like(X,-50)
    use=used[::2]
    use&=taper[::2]>.31
    foot[right]=np.where(use,np.minimum(z-cutline,crest0),-50.)
    roof[right]=np.where(use & (z>=contour[::2]-3.6) & (run<15),crest0,-50.)
    return cliff,tri,foot,roof
