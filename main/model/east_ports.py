"""Deck and side sockets on the Chinese hulls. Executed in the active loft.
Keep the gameplay cell order. Both sides share each bore station and leaf.
"""
import numpy as np
from loft import slice_mesh
_eastPlan=json.loads((root/(variant+'.plan.json')).read_text())
_code=_eastPlan['catalogue']
eastCells={27:(3,1),28:(7,10,8,9),29:(14,18,7,11)}[_code]
eastWood={27:0x835332,28:0x805033,29:0x683e29}[_code]
def eastRows():
 cells=[(x1-(j+.5)*(x1-x0)/len(labels),floor+1.07)
        for floor,_,x0,x1,labels in _eastPlan['tiers'] for j in range(len(labels))]
 return [[(cells[k][0]+dx,cells[k][1]) for dx in (-1.23,0,1.23)] for k in eastCells]
def curve(pts,r,col,mat=13,n=12):
 def point(t):
  v=pts
  while len(v)>1:v=[lerp(a,b,t)for a,b in zip(v,v[1:])]
  return v[0]
 path([point(i/n)for i in range(n+1)],r,col,mat,4)
def fitEasternEnds():
 # Each end has one exposed piece. The total weapon rating is owned by
 # the game, independent from the number of barrels in the display model.
 seats={
  27:((16.93,.65,5.365,.097),(-16.163,-1.503,5.571,.243)),
  28:((17.10,.74,7.585,.23),(-16.54,-1.506,10.012,.52)),
  29:((17.11,-.48,9.382,.185),(-17.23,-1.592,11.492,.284))}[_code]
 ends=[]
 for i,(x,z,y,slope) in enumerate(seats):
  start('Ports '+str(i))
  d=1 if i==0 else -1
  pivot=(x,y,z)
  spec={'height':y-level(min(18,max(-17,x))),'extension':1.017 if d>0 else .826,
        'slope':slope,'runIn':.21}
  fit_gun(deck_start+i,pivot,(d,0,0),spec)
  ends.append(pivot)
 if not far:write_table('Chase',ends)
