"""Original engraving of a winged lion, packed as an antialiased single-channel sail mask."""
from pathlib import Path
from PIL import Image, ImageDraw
import re,math
base=Path(__file__).resolve().parent
S=4
img=Image.new('L',(256*S,256*S),0)
d=ImageDraw.Draw(img)
def curve(s,paint=255,width=None):
 it=iter(re.findall(r'[MLC]|-?\d+(?:\.\d+)?',s))
 out=[]
 def pair():return float(next(it)),float(next(it))
 for token in it:
  if token in ('M','L'):out.append(pair())
  elif token=='C':
   a,b,c,e=out[-1],pair(),pair(),pair()
   for j in range(1,25):
    t=j/24;u=1-t
    out.append(tuple(u**3*a[i]+3*u*u*t*b[i]+3*u*t*t*c[i]+t**3*e[i] for i in (0,1)))
  else:out.append((float(token),float(next(it))))
 pts=[(round(x*S),round(y*S)) for x,y in out]
 if width:d.line(pts,paint,width=round(width*S),joint='curve')
 else:d.polygon(pts,paint)
def disc(x,y,r,ink=255):
 d.ellipse(((x-r)*S,(y-r)*S,(x+r)*S,(y+r)*S),ink)
# Halo, a streaming tail and the far paws.
disc(60,101,39);disc(60,101,34,0)
curve('M193 137 C215 135 211 100 231 99 C253 97 247 134 234 143 C216 158 225 171 241 166',255,7)
curve('M226 165 C234 165 246 163 243 151 C257 166 243 186 226 165')
curve('M166 144 160 173 142 188 132 190 128 196 148 196 173 180 189 145')
curve('M75 147 90 169 85 184 71 186 68 194 98 194 106 174 100 141')
# Arched back, waist, hind limb and breast.
curve('M61 101 C103 91 126 139 169 120 C206 104 218 125 211 151 L206 166 223 190 217 201 192 201 C190 191 199 190 203 190 L182 168 171 143 C151 147 139 162 106 153 L116 184 112 205 80 205 C78 197 86 194 95 194 L88 174 59 158 41 144 48 110')
curve('M171 137 C186 121 202 126 201 141 C199 133 185 131 179 143 L171 137',0)
curve('M108 142 C131 151 153 137 158 136 C147 148 127 151 108 142',0)
# Layered wing feathers
curve('M83 119 C91 73 111 67 154 60 C184 56 194 39 220 26 C210 48 195 66 168 76 C186 71 199 65 213 53 C195 84 163 91 138 94 L188 86 C169 104 145 108 118 106 L160 111 C130 128 110 125 94 132')
for x,y,tx,ty in [(107,94,190,51),(113,103,164,80),(119,112,152,100)]:
 curve(f'M{x} {y} C{x+10} {y-18} {tx-21} {ty+12} {tx} {ty}',0,3.5)
curve('M91 122 C100 103 113 103 122 114 C120 103 97 93 91 122',0)
# Mane, profile, jaw and nose
curve('M43 82 C67 63 80 75 92 90 L87 89 98 104 90 100 99 117 90 113 94 134 83 125 79 146 71 137 61 153 58 143 42 153 46 130 32 126 26 115 19 108 22 100 34 97')
curve('M35 100 L43 85 65 84 71 94 58 108 60 119 47 132 43 119 32 119 29 113 45 111 44 108 25 110 25 104',0)
curve('M28 104 43 99 47 90 62 89 53 100 43 105 26 107')
disc(48,96,3,0)
curve('M67 103 78 88 72 105 76 120 66 110 64 125 58 137',0,3)
curve('M81 99 87 117 82 112 79 125',0,3)
# Forepaw and open book
curve('M69 139 C55 148 50 159 39 159 L21 155 C18 145 23 141 31 141 L49 127')
curve('M9 158 33 164 58 159 58 184 33 190 9 184')
curve('M33 164 33 187',0,3)
for i in range(2):
 y=167+i*7
 curve(f'M14 {y} L28 {y+3} M38 {y+3} L52 {y}',0,2)
curve('M9 199 36 192 64 199 73 207 8 207')
for i in range(3):
 curve(f'M{126+i*36} 205 C{139+i*36} 196 {147+i*36} 215 {164+i*36} 205',255,4)
img=img.resize((256,256),Image.Resampling.LANCZOS)
(base/'marco.r8').write_bytes(img.tobytes())
img.save(base.parent/'qa'/'marco.png')
