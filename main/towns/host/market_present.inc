static float marketAt[5];static int marketShops;             // 眼前几家店、各在广场画里的横坐标，从左到右。点店铺要用
// 主角走位、店招明暗按帧推进，画好的广场在 marketPreview、店招在 marketBoards 的第 slot 张。cardLeft：情报牌左边沿在广场画里的横坐标；cardLow：牌子低到会挡住人的头（手机），搭话和打都在它左边；lo、hi：看得见的左右边
static BOOL market_present(Town *town,const TownShot *shot,unsigned slot,float cardLeft,BOOL cardLow,float lo,float hi){
    const uint64_t frame=shot->frame;
    static uint64_t last=0,start=0,dialogAt=0;
    static int oldSelection=2,oldTalk=0;
    static unsigned lastCity=UINT_MAX;
    static uint64_t approached;
    static float yaw=2.958f,turnRate=0,foot=507,velocity=0,steps=0,dir=1,rotate=0,pulse[6];
    if(!shot->plaza)return NO;
    const LBPlaza z=shot->stalls;const unsigned city=town->city;
    const PortSpec *spec=portSpec+city;
    int shop=z.focus==5||z.focus==6||z.focus>=8?0:z.focus==7?5:z.focus,talk=z.talk&&!ringTalk(),variant=-1;   // shop：第几家店，0 不在店上
    enum{LEAVE=9,ELSEWHERE=8};
    unsigned count=z.count;
    const float *centers=spec->centers;
    BOOL continuing=last && frame>last && frame<=last+4 && lastCity==city;
    const BOOL own=paintedSquare(city,&z);
    if(last+1!=frame)MLOG("[square] P%02d goods %d %d %d %d %d",z.port,z.goods[0],z.goods[1],z.goods[2],z.goods[3],z.goods[4]);
    if(!own){
        variant=findCounterSet(&z);
        static int told=-1;int state=z.port*8+z.count;
        if(variant<0&&told!=state){told=state;MLOG("[square] no facade for P%02d with %d shops",z.port,z.count);}
        if(variant<0)return NO;
        centers=counterAt(variant)->centers;
        if(last+1!=frame)MLOG("[square] layout %s %u shops",counterAt(variant)->key,count);
    }
    if(own&&last+1!=frame)MLOG("[square] painted P%02d %u shops",z.port,count);
    marketVariant=variant;
    int selected=shop?shop:z.focus==5?LEAVE:ELSEWHERE;
    BOOL lisbon=variant>=0&&counterTone(variant)==1;       // 里斯本加盖后的画，仍是自己的画法
    BOOL north=!lisbon&&(city!=PORT_LEGACY||variant>=0);
    BOOL enter=!continuing;
    const int initial=north&&count==1?1:2;
    const float step=enter?1:frame-last;
    if(enter){ringReset();approached=frame;yaw=3.14159265f;turnRate=0;dir=1;start=frame;foot=north||lisbon?centers[initial-1]:507;velocity=0;steps=0;rotate=0;oldSelection=initial;oldTalk=0;memset(pulse,0,sizeof pulse);}
    if(selected==ELSEWHERE)selected=oldSelection;
    if(enter||selected!=oldSelection||oldTalk!=talk)
        MLOG("[square] frame %llu stall %d conversation %d",(unsigned long long)frame,selected,talk);
    if(selected!=LEAVE && (unsigned)selected>count)return NO;
    if(talk&&!oldTalk)dialogAt=frame;
    static const float counters[4]={184,507,779,1048};
    float goal=selected==LEAVE?foot:(north||lisbon?centers:counters)[selected-1];
    if(oldSelection!=selected)approached=0;
    if(ringTalk()){goal=ring.hero;approached=0;}               // 正跟路人说话：站到他跟前，面朝他
    float delta=goal-foot;
    marketShops=count;memcpy(marketAt,north||lisbon?centers:counters,count*sizeof(float));
    const int gait=dir<0&&strideOf(town->captain,4,1)>0?4:1;   // 交领的两位朝左另有一套走
    float stride=strideOf(town->captain,gait,north?1.09f:1);   // 走一个周期（两步）在画面上迈多远，每分钟不超过 104 步
    float speed=fminf(fminf(2.72f,.0145f*stride),sqrtf(2.f*.213f*fabsf(delta)));
    // Lead with the turn before stepping. Ease back to the counter on arrival.
    float face=ringTalk()?ring.side?1.571f:4.7124f:3.14159265f;
    float side=delta>=0?1.571f:4.7124f;
    float k=fminf(1.f,fabsf(delta)/38.f);k=k*k*(3.f-2.f*k);
    float wants=face+(side-face)*k;
    turnRate=(turnRate+(wants-yaw)*.067f)*.663f;
    yaw+=fminf(.152f,fmaxf(-.152f,turnRate));
    float facing=fmaxf(0.,cosf(yaw-side));
    if(north){
        // Take the first step after the torso leads. Finish the stride
        // before the turn back to the shopkeeper.
        speed*=fabsf(delta)<38.f?1.f:fminf(1.f,facing*facing*1.4f);
    }else speed*=.24f+.76f*facing;
    float desired=delta>0?speed:-speed;
    velocity+=fminf(.218f,fmaxf(-.218f,desired-velocity));
    if(velocity*delta>0&&fabsf(velocity)>=fabsf(delta)){foot=goal;velocity=0;}
    else if(fabsf(delta)<.05f){velocity=0;foot=goal;}
    else{foot+=velocity;steps=fmodf(steps+fabsf(velocity)/stride,1.f);}
    const BOOL stand=ringTalk()&&velocity==0&&fabsf(delta)<1;   // 在路人跟前站定：把脚收拢，侧身站着
    if(stand)steps=nearer(steps,steps<.52f?.25f:.79f,.02f*step);
    if(fabsf(velocity)>.1f)dir=velocity>0?1:-1;
    float blend=fminf(1.f,fabsf(velocity)*.57f);
    rotate+=(blend-rotate)*.245f;
    if(!approached && fabsf(delta)<36 && selected!=LEAVE&&!ringTalk())approached=frame;
    if(talk&&!oldTalk)approached=frame;
    for(int j=0;j<6;j++)pulse[j]+=((float)(selected==(j==5?LEAVE:j+1))-pulse[j])*.27f;
    float intro=fminf((frame-start+1)/13.f,1.f);
    float p[31]={(float)(frame%43200)/60.f,(float)selected,(float)talk,intro,foot,steps,dir,rotate,pulse[0],pulse[1],pulse[2],pulse[3],0,pulse[5],talk?(float)(frame-dialogAt)/60.f:0,0};
    float age=approached?(frame-approached)/60.f:-1.f;
    p[20]=city;p[24]=pulse[4];p[25]=step;p[26]=lo;p[27]=hi;p[28]=z.focus==8&&!z.talk;p[29]=stand;p[30]=cardLow?fminf(hi,cardLeft):hi;p[2]=z.talk;
    p[22]=spec->centers[0];p[23]=spec->centers[1];
    p[21]=(float)((frame-start)%43200)/60.f;
    p[16]=yaw;
    p[17]=age<0.?0.:fminf(1.f,fmaxf(0.,(age-.29f)/1.65f));
    p[18]=age;
    p[19]=fminf(1.f,fmaxf(0.,1.f-fabsf(delta)/146.f));
    town->plazaUsed=frame;last=frame;lastCity=city;oldSelection=selected;oldTalk=talk;
    return market_draw(town,slot,p,cardLeft);
}
