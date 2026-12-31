from streets import *
import subprocess as sp
D=R/'films'
bg=Image.open(L/'t012_empty.png').convert('RGBA')
people=scene()
stat=Image.new('RGBA',bg.size)
st=json.load(open(L/'statics012.json'))
for j in [8,16,9,0,1]:
    ss=st[j];im=Image.open(L/ss['sprite']).convert('RGBA')
    x,y=ss['x'],ss['y']
    sha=Image.new('RGBA',(82,30))
    ImageDraw.Draw(sha).ellipse((18,10,63,20),fill=(63,65,69,82))
    stat.alpha_composite(sha.filter(ImageFilter.GaussianBlur(4)),(round(x-36),round(y-16)))
    stat.alpha_composite(im,(round(x-im.width/2),round(y-im.height)))
def pos(i):
    r,s=which(i);return project(r.p(s))
def frame(i):
    p=pos(i);x,y=np.round(p).astype(int)-[56,125]
    box=(x,y,x+112,y+150);z=bg.crop(box)
    a=np.load(R/'anim'/('%04d.npy'%i))
    return (x,y),[Image.alpha_composite(Image.alpha_composite(z,Image.fromarray(w)),stat.crop(box)).convert('RGB') for w in a]
def full(i,k):
    xy,tiles=frame(i);root=people.convert('RGB');root.paste(tiles[k],xy);return root
def vid(name,size,fps=60,crf=14,thr=4):
    return sp.Popen(['ffmpeg','-v','error','-y','-f','rawvideo','-pix_fmt','rgb24','-s',f'{size[0]}x{size[1]}','-framerate',str(fps),'-i','-','-an','-vf','scale=out_color_matrix=bt709:out_range=tv,format=yuv420p','-color_primaries','bt709','-colorspace','bt709','-color_trc','bt709','-c:v','libx264','-threads',str(thr),'-preset','veryfast','-crf',str(crf),'-g','120','-movflags','+faststart',str(D/(name+'.mp4'))],stdin=sp.PIPE)
def end(proc):
    proc.stdin.close();assert proc.wait()==0
def single(k):
    base=people.convert('RGB')
    proc=vid('ABC'[k]+'_Lisbon',(1920,1080),60,13)
    for i in range(N):
        xy,t=frame(i)
        base.paste(t[k],xy);proc.stdin.write(base.tobytes())
        x,y=xy;base.paste(people.crop((x,y,x+112,y+150)).convert('RGB'),xy)
    end(proc)
def font(sz,gb=True,bold=True):
    return ImageFont.truetype('/System/Library/Fonts/'+('Hiragino Sans GB.ttc' if gb else 'Helvetica.ttc'),sz,index=1 if bold else 0)
def sample(ids):
    out=Image.new('RGB',(len(ids)*256,3*322))
    for j,i in enumerate(ids):
        point=pos(i);x,y=np.round(point).astype(int)
        roi=(x-64,y-120,x+64,y+41)
        for k in range(3):
            out.paste(full(i,k).crop(roi).resize((256,322),Image.Resampling.LANCZOS),(256*j,k*322))
    out.save('demo.png')
if __name__=='__main__':
    if len(sys.argv)>1:single(int(sys.argv[1]))
    else:sample([142,249,335,545,669,840,1352])
