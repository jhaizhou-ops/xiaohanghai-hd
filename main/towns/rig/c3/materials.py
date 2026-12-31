"""UV swatches registered to physical rings and blended at seams, sampled by the rasterizer."""
from loadwalk import *
from scipy.ndimage import map_coordinates,gaussian_filter
names=['face','hair','hat','shirt','sleeve','fold','arm','hand','thighL','thighR','knee','cuff','calf','bag','grip','collar','belt','neck','hip']
@functools.lru_cache(None)
def palette():
    return np.load(D/'art'/'maps.npy',mmap_mode='r')
if __name__=='__main__':
    paint=np.asarray(Image.open(D/'art/sailor.png').convert('RGB'),np.float32)
    assert paint.shape==(1024,1536,3)
    v,w=np.mgrid[:256,:256]
    t=v/255.;ang=w/256*math.tau
    x=np.cos(ang);z=np.sin(ang)
    def cl(a):return np.clip(a,0,1)
    def mix(a,b,k):return a+(b-a)*cl(k)[...,None]
    def sample(xx,yy):
        xx,yy=np.broadcast_arrays(xx,yy)
        return np.stack([map_coordinates(paint[:,:,i],[yy,xx],order=1) for i in range(3)],-1)
    def zones(vertices,across=-x):
        # Rows are horizontal landmark pairs (left and right extremity, height).
        xs,xe,ys=np.asarray(vertices).T
        xa,xb=[np.interp(t,np.linspace(0,1,len(q)),q) for q in (xs,xe)]
        y=np.interp(t,np.linspace(0,1,len(ys)),ys)
        return sample(xa+(xb-xa)*(.5+across*.5),y)
    def wrap(front,back=None,side=None,cut=.22):
        if back is None:back=front
        m=mix(back,front,.5+z*1.75)
        if side is not None:m=mix(m,side,(.65-abs(z))/(.65-cut))
        return m
    maps={}
    def put(name,color,base,boost=1,amount=.94):
        dull=np.array(base,float)
        keep=cl((248-color.min(-1))/18)
        if name in ['hat','hair']:keep*=cl((184-color[...,1])/52)
        if name in ('thighL','thighR','knee','cuff','hip'):
            keep*=cl((27-color[...,0]+color[...,2])/23)
        if name=='face':keep*=cl((193-color[...,2])/41)
        color=mix(dull,color,keep*amount)
        color=dull+(color-dull)*boost
        color=gaussian_filter(color,(.78,.86,0),mode=('nearest','wrap','nearest'))
        maps[name]=np.round(color.clip(0,255)).astype('uint8')
    # Registered brow, iris, nasal tip, mouth and jaw; face-local coordinates.
    face=zones([(188,242,65),(182,249,79),(182,250,93),(181,249,107),(187,244,121),(195,236,134),(209,223,143)])
    edge=zones([(890,976,65),(888,980,80),(891,979,93),(881,974,108),(891,969,122),(898,946,136),(901,928,143)],-.89*z)
    side=mix(edge,face,(z-.06)/.38)
    put('face',mix(side,zones([(1268,1343,90),(1261,1346,110),(1283,1327,135)]),(-z-.06)/.28),[201,151,114],1.18,1)
    put('hair',zones([(1262,1344,103),(1267,1340,115),(1279,1332,129)],x),[92,68,51],.83)
    put('hat',wrap(zones([(207,218,22),(194,227,28),(185,240,36),(179,245,46),(176,250,52),(172,253,60),(171,257,65)]),zones([(1303,1318,20),(1288,1336,29),(1272,1342,46),(1269,1344,71),(1265,1347,85),(1269,1342,96),(1282,1331,101)],x)),[152,69,49],1.05)
    # Map the painted linen from the unobstructed side of the front and back.
    front=zones([(180,256,164),(175,266,189),(176,268,213),(165,273,240),(159,279,268),(159,280,293),(156,281,316),(152,282,339),(148,288,356),(152,289,374)])
    linen=zones([(269,282,196),(263,280,229),(258,280,265),(241,280,289),(243,280,320)])
    front=mix(front,linen,cl((abs(x)-.295)/.08)*cl((.54-t)*10)*cl((front[...,0]-front[...,2]-61)/22))
    back=zones([(1271,1333,160),(1238,1336,177),(1237,1327,207),(1235,1323,253),(1238,1326,296),(1233,1334,347),(1240,1338,370)],x)
    side=zones([(922,968,179),(907,949,203),(889,929,262),(866,915,330),(870,920,372)],-z)
    put('shirt',wrap(front,back,side),[225,213,191],1.36)
    put('sleeve',wrap(zones([(289,307,189),(290,325,207),(292,334,240),(292,336,266),(292,344,289),(298,347,311),(311,344,323)]),zones([(1211,1234,197),(1199,1239,223),(1185,1237,262),(1175,1229,315)],x),zones([(955,979,190),(938,987,214),(938,991,248),(931,991,277),(930,982,317)],-z)),[221,209,186],1.32)
    put('fold',zones([(307,347,328),(305,353,336),(309,352,344),(316,353,354)]),[217,202,175],1.32)
    put('arm',zones([(322,342,362),(313,346,387),(318,346,419),(324,342,454),(323,341,474)]),[213,158,114],1.12)
    put('hand',wrap(zones([(322,340,475),(318,341,492),(312,342,511),(322,343,523)]),zones([(1175,1191,479),(1173,1202,509),(1173,1199,523)],x),zones([(899,918,484),(891,919,505),(889,918,527)],-z)),[209,153,110])
    for key,front1,back1 in [('thighL',[(249,292,400),(221,300,464),(219,305,534),(225,305,619),(235,296,703)],[(1237,1304,398),(1230,1306,470),(1228,1306,552),(1224,1290,643),(1221,1285,700)]),('thighR',[(155,208,403),(133,210,463),(123,208,532),(119,199,618),(129,188,700)],[(1315,1390,403),(1317,1398,481),(1320,1397,536),(1322,1398,615),(1325,1398,700)])]:
        put(key,wrap(zones(front1),zones(back1,x),zones([(156,200,407),(133,203,459),(124,199,521),(123,192,617),(130,183,683)],-z)),[139,151,152],1.18)
    put('hip',wrap(zones([(155,288,406),(145,294,439),(140,301,467),(131,300,497)]),zones([(1241,1378,393),(1233,1383,451),(1235,1397,497)],x)),[130,142,144])
    put('knee',zones([(231,304,633),(234,301,665),(243,299,691),(242,297,711),(241,298,722)]),[127,140,145],1.25)
    put('cuff',zones([(239,298,729),(235,306,745),(240,301,757)]),[157,160,148],1.2)
    put('calf',wrap(zones([(245,294,765),(249,291,791),(252,288,832),(254,281,876),(256,281,906)]),zones([(1352,1394,760),(1351,1397,802),(1356,1386,859),(1357,1382,906)],x)),[210,155,114],1.05)
    put('bag',wrap(zones([(1353,1376,168),(1336,1420,202),(1337,1462,250),(1336,1488,299),(1341,1500,338),(1348,1485,383),(1366,1458,421),(1396,1447,440)],x),None,zones([(988,1018,175),(1010,1042,203),(1019,1071,257),(1009,1096,295),(1008,1085,362),(1012,1065,411),(1016,1042,426)],-z)),[157,135,113],1.21)
    put('grip',zones([(162,181,175),(151,185,186),(150,186,193),(150,184,205),(150,179,214),(150,172,227)]),[210,151,107],1.19)
    put('collar',zones([(251,261,158),(254,269,181),(246,258,202),(228,247,231)]),[224,211,185])
    put('belt',zones([(166,272,385),(169,267,394),(171,267,401)]),[97,73,53])
    put('neck',zones([(199,237,169),(201,234,162),(200,234,152)]),[185,136,104])
    np.save(D/'art'/'maps.npy',np.stack([maps[k] for k in names]))
