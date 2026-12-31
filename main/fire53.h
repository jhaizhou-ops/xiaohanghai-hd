// Six fuel beds per ship. The feedback is in unfolded deck coordinates,
// with signed depth above the planks in pilot water units.
Q wet53[6*Ships]{},burn53[6*Ships]{}; // station, flame, accumulated char, retained water
float wetTime53=-1,scorch53[6*Ships]{},nextSteam53[6*Ships]{};
int quenches53=0;
void burnDeck53(int k,float dt,V wind){
 auto &a=b[k];auto &w=wreck[k];
 for(int j=0;j<6;j++){
    int i=k*6+j;
    auto &c=w.cell[j/3][j%3];auto &f=burn53[i];auto r=wet53[i];
    float target=clamp(c.breach>0?c.point:(j%3-1)*9.6f+(j<3?.83f:-.7f),-14.1f,14.1f);
    f.x=f.y>.005f?f.x+(target-f.x)*(1-expf(-dt*1.9f)):target;
    bool validRoot=wetTime53>=0&&clock-wetTime53<max(.13f,dt*3.25f)&&r.w> -100&&fabsf(r.x-f.x)<1;
    float depth=validRoot?r.w:-10;
    float wash=ease51(-.07f,.48f,depth);
    f.w=max(wash,f.w*expf(-dt*.63f));
    float prev=f.y;
    c.heat*=expf(-dt*(wash*3.8f+f.w*.34f));
    float fuel=.48f+.52f*sat(c.breach*.87f);
    float gust=.89f+.16f*sinf(clock*1.81f+i*7.81f)+.12f*sinf(3.45f*clock+i*2.71f);
    float strength=ease51(.16f,.76f,c.heat)*fuel*gust;
    f.y+=(strength*(1-f.w)-f.y)*(1-expf(-dt*(wash>0?24.f:4.2f)));
    if(wash>.87f)f.y=0;
    f.z=sat(f.z+dt*f.y*.13f);
    if(!validRoot)continue;
    P at=place51(k,r.xyz);
    if(depth>.008f && prev>.032f && clock>=nextSteam53[i]){
       nextSteam53[i]=clock+1.3f;quenches53++;
       at.y+=depth+.1f;
       // Water on a live ember bed flashes to steam in one hiss.
       for(int n=0;n<2;n++)vapour84(at+lift(a.f()*(signedRandom()*3.1f*a.scale)+a.side()*(signedRandom()*1.2f*a.scale),0),wind*.13f+a.vel*.34f,a.scale*(.55f+.6f*prev),3.2f+1.6f*prev);
       if(log)fprintf(stderr,"QUENCH53 %.4f %d %d %.3f %.3f\n",clock,k,j,depth,prev);
    }
    if(depth>0||f.y<.035f)continue;
    // A burning frame can give way once. The breach feeds the flood
    // solver on the following tick, without manufacturing another hit.
    if(f.z>.55f&&c.breach>.15f&&!scorch53[i]){
       scorch53[i]=1;c.breach+=.15f;w.strain[2-j%3]+=.039f;
       w.shock((j<3?1:-1)*.064f);
       for(int n=0;n<15;n++)
          fx(n%4?Ember:Chip,at,lift(a.vel+wind*.1f+nose(n*2.4f)*(1+3*random()),3+8*random()),.67f+random(),n%4?.088f:.19f);
       if(log)fprintf(stderr,"CHAR53 %.4f %d %d %.3f\n",clock,k,j,c.breach);
    }
    if(int(clock*16)==int((clock-dt)*16))continue;
    V plume=a.vel+(wind-a.vel)*.17f;
    // A separate soot stream preserves the projectile and cosmetic RNG.
    // Small curls at the base join a slower, wind-sheared column.
    // Lumps overlap by half their width, so the column stays unbroken.
    float every=16.f/(5.2f+4.4f*f.y);
    if(f.y>.07f&&fmodf(floorf(clock*16)+5*i,every)<1.f)plume84(k,at+lift(plume*.42f,a.scale*(2.7f+4.2f*f.y)),wind,f.y);
    float h=.55f+f.y*2.05f;
    at+=lift((plume-a.vel)*(.29f*h)+a.f()*signedRandom()*.93f,h);
    // Burning flakes ride the hot column and stream away down wind.
    for(int n=0;n<3;n++)if(random()<.72f*f.y)
       fx(Ember,at+lift(nose(random()*6.28f)*(.9f*random()*a.scale),.8f*random()),lift(plume+nose(random()*6.28f)*(.6f+2.1f*random()),5.f+random()*8.f),.9f+random()*random()*2.3f,a.scale*(.058f+random()*.075f));
 }
}
