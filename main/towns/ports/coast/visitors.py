"""Block customers against measured counter centres, in 1920x1080 coordinates."""
from itertools import cycle
from random import Random

def arrange(key,centres,shelf,city):
    town=int(key[1:])
    rnd=Random(173+town*65537)
    count=len(centres)
    # Roles 4..6 look toward the sellers. Roles 7..8 talk to one another.
    poses=[4,5,6]
    rnd.shuffle(poses)
    poses=cycle(poses)
    front=max(904,round((shelf+104)*1080/941)+11)
    guests=[]
    def customer(x,y,role,target,sign):
        guests.append([x,y,role*sign,target])
    def browse(x):
        target=min(range(count),key=lambda j:abs(x-centres[j]))
        role=next(poses)
        facing=1 if (x<centres[target])==(role==4) else -1
        customer(x,front+rnd.randint(1,15),role,target,facing)
    def conversation(l,r):
        # A quieter speaker stands half a step behind the listener.
        swap=rnd.choice([True,False])
        flip=-1 if swap else 1
        space=min(r-l,rnd.randint(104,128))
        x=rnd.randint(l,r-space)
        a,b=rnd.sample([front+18,front+32],2)
        customer(x,a,8 if swap else 7,-1,flip)
        customer(x+space,b,7 if swap else 8,-2,flip)
    if count==1:
        x=centres[0]
        side=rnd.randrange(4)
        if side==0 and x<=769:
            conversation(x+165,1129)
            browse(x-rnd.randint(138,197))
        elif side==1 and not city:
            browse(x-rnd.randint(146,202))
            browse(x+rnd.randint(149,205))
        else:
            conversation(112,x-292)
            browse(x+rnd.randint(147,209))
            if city or side==3:browse(x-rnd.randint(126,164))
    elif count==2:
        x,y=centres
        if city or rnd.randrange(3):
            conversation(x+133,y-139)
            if city or town%3!=1:browse(x-rnd.randint(125,183))
            if city or town%3!=2:browse(y+rnd.randint(125,174))
        else:
            for px in [x-149,x+152,y-161]:browse(px+rnd.randint(-18,18))
    elif count==3:
        left,mid,right=centres
        if town%3!=2 or city:
            if rnd.randrange(2):
                conversation(left+117,mid-117)
                browse((mid+right)//2+rnd.randint(-31,31))
            else:
                conversation(mid+117,right-117)
                browse((left+mid)//2+rnd.randint(-35,35))
        else:
            browse(mid-rnd.randint(143,198))
            browse(mid+rnd.randint(143,198))
        if city or town%2:browse(left-rnd.randint(115,136))
        if right<=1016 and (city or town%2==0):browse(min(1143,right+rnd.randint(115,139)))
    else:
        # A fourth sales counter leaves no space for a full pair.
        for left,right in zip(centres,centres[1:]):
            browse((left+right)//2+rnd.randint(-13,13))
    guests.sort(key=lambda p:p[1])
    assert 2<=len(guests)<=5
    for i,(x,y,role,target) in enumerate(guests):
        assert 64<=x<=1150 and front<=y<=946 and min(abs(x-axis) for axis in centres)>=100,(key,centres,guests)
        assert all(abs(x-g[0])>=100 for g in guests[:i]),(key,guests)
    return guests

def protect_stock(row):
    """Solve screen-space placement before shipping, with no runtime search.

    Keep groups together in their original left-to-right order. Require a
    clear silhouette at every shop, even while the player has moved away.
    """
    guests=sorted(row['guests'],key=lambda person:person[0])
    axes=row['centers']
    count=len(axes)
    row['offset']=min(row['offset'],[0,115,93,57,62][count])
    pictures=[axis+d*row['offset']*1920/1672 for axis in axes for d in (-1,1)]
    margin=[0,84,75,62,62][count]
    places=[x for x in range(57,1149,2)
            if min(abs(c-x) for c in axes)>=108 and min(abs(a-x) for a in pictures)>=margin]
    previous={-300:(0,[])}
    for j,(want,y,role,shop) in enumerate(guests):
        replies=shop<0 and j and guests[j-1][3]<0
        step={}
        for x in places:
            if abs(x-want)>340:continue
            cost=(x-want)**2
            if shop>=0:
                # Encourage browsing distance without hiding the commodity.
                cost+=.6*max(0,abs(axes[shop]-x)-201)**2
            choices=((score+cost,seq) for pos,(score,seq) in previous.items()
                     if x-pos>=100 and (not replies or x-pos<=142))
            best=min(choices,default=None)
            if best:step[x]=(best[0],best[1]+[x])
        if not step:raise ValueError((row['key'],j,axes,guests,places[::8]))
        previous=step
    positions=min(previous.values())[1]
    for person,x in zip(guests,positions):
        person[0]=x
        if person[3]>=0:
            shop=min(range(count),key=lambda k:abs(axes[k]-x))
            role=abs(person[2])
            person[2]=role if (x<axes[shop])==(role==4) else -role
            person[3]=shop
    assert all(abs(g[0]-p)>=margin for g in guests for p in pictures)
    return min(abs(g[0]-p) for g in guests for p in pictures)
