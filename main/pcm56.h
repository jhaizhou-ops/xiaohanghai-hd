// Only the offline movie path opts into this sink. It calls the identical
// stage and mixer as the native audio callback, at the simulation clock.
struct Reel56 {
 std::unique_ptr<Mixer56> mix;
 Stage56 stage;
 FILE *stream=nullptr;
 void open(bool duel){
   const char *file=getenv("DUEL_PCM56");
   if(!duel||!file)return;
   mix=std::make_unique<Mixer56>();
   if(!mix->load()||!(stream=fopen(file,"wbx")))abort();
 }
 void push(Sea &sea,double from,double to){
   if(!stream)return;
   stage.update(*mix,*sea.fight,sea.p,false);
   roll(unsigned(llround(to*44100)-llround(from*44100)));
 }
 void roll(unsigned n){
   if(!stream)return;
   while(n){
     float left[512],right[512],stereo[1024];unsigned frames=std::min(n,512u);
     mix->render(left,right,frames);
     for(unsigned j=0;j<frames;j++){stereo[j*2]=left[j];stereo[j*2+1]=right[j];}
     if(fwrite(stereo,sizeof(float)*2,frames,stream)!=frames)abort();
     n-=frames;
   }
 }
 ~Reel56(){
   if(!stream)return;
   if(fclose(stream))abort();
   fprintf(stderr,"AUDIO56 %u %u",mix->maxLive,mix->drops.load());
   for(unsigned n:stage.events)fprintf(stderr," %u",n);
   fprintf(stderr,"\n");
 }
};
