"""Working and upper yards for the light galleon and the carrack.
The yard pin, both clews and each connecting sheet use a single transform."""
broad=variant=='carrack'
def square(x,head,foot,half,spread,cap):
 a=x+.97
 return (x,cap,(a,head,-half),(a,head,half),(a,foot,-spread))
# slots 0,2 are lower squares. 1 is the inclined mizzen. 3 and 4 are
# topsails; the carrack uses a single high top on its central mast.
if broad:
 rigs=[square(10,22.1,10.2,6.63,7.22,23.4),
       (-11.42,21.6,(-8.32,12.1,.73),(-18.42,26.1,.73),(-19.86,12.6,.73)),
       square(-1,24.4,8.26,9.03,9.43,33.6),
       square(-1,32.26,26.16,5.13,6.21,33.6)]
else:
 rigs=[square(10,20.40,7.80,6.26,6.89,27.4),
       (-11.42,18.5,(-8.34,8.76,.73),(-17.96,23.44,.73),(-19.57,9.86,.73)),
       square(-1,22.68,7.0,7.82,8.62,31.33),
       square(-1,30.21,24.41,4.62,5.68,31.33),
       square(10,26.62,22.12,3.84,4.57,27.4)]
def squareMast():
 for i in [0,2]:
  x,cap,a,b,c=rigs[i]
  main=i==2
  h=a[1]; base=level(x); r=.325 if main else .26
  rod((x,base,0),(x,h+.79,0),r,wood,0,12,.186,cap=True)
  rod((x,h+.79,0),(x,cap,0),.179,wood,0,10,.114,cap=True)
  for k in range(8):
   y=base+(h-base)*k/8
   rod((x,y,0),(x,y+.175,0),r+.025-k*(r-.186)/8,tar,0,8)
  for s in (-1,1):
   foot=[]
   for k in ([0,3] if far else range(4)):
    xx=x-(5.63 if main else 4.62)+k*.53
    startpos=side(xx,level(xx)-depth(xx),s,.13)
    point=(x-.12,h-.43,s*.14)
    foot.append(startpos)
    line(startpos,point,.047,tar,3)
    if not far:rod(startpos,lerp(startpos,point,.026),.123,oak,0,6,cap=True)
   if not far:
    for k in range(11 if broad else 17):
     q=.064+(.058 if broad else .042)*k
     line(lerp(foot[0],point,q),lerp(foot[-1],point,q),.024,hemp)
  # Painted crows' nests sit in the clear band under the upper foot.
  rad=(1.19 if broad else 1.02)*(1 if main else .83)
  y=h+.43
  rod((x,y,0),(x,y+.4,0),.38,oak,0,14,rad,cap=True)
  rod((x,y+.4,0),(x,y+.85,0),rad,0x8a3825 if broad else 0x184558,13,14,rad,cap=True)
  for dy in [.38,.83]:rod((x,y+dy,0),(x,y+dy+.083,0),rad+.035,brass,13,14,cap=True)
  if main:
   top=cap+3.66
   rod((x,cap,0),(x,top+.26,0),.111,oak,0,8,.076,cap=True)
   for yy in (top,top-1.68):rod((x,yy-.05,0),(x,yy+.05,0),.115,brass,13,7)
   flag((x,top,0),True)
  else:
   rod((x,cap-.14,0),(x,cap+.09,0),.168,brass,13,8,.067,cap=True)
 line((-1,rigs[2][1]-.13,0),(-11.42,rigs[1][1]-.32,0),.056,tar,7)
 line((10,rigs[0][1]-.21,0),(-1,25.91 if broad else rigs[2][1]-.17,0),.052,tar,7)
