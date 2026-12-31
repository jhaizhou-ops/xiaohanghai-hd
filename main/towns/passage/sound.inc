// I/O runs only at initialization. The real-time path uses immutable
// PCM and one atomic event counter. Never overwrite a guest audio buffer.
enum { PASSAGE_SAMPLES = 72000 };
static int16_t passage_pcm[2][PASSAGE_SAMPLES*2];
static _Atomic unsigned passage_event;
static int passage_has_sound;
void passage_audio_open(void){
    FILE *fp=fopen("../../towns/passage/sounds.pcm","rb");
    if(!fp)return;
    passage_has_sound=fread(passage_pcm,1,sizeof passage_pcm,fp)==sizeof passage_pcm;
    fclose(fp);
}
void passage_sound(unsigned kind){
    if(!passage_has_sound)return;
    unsigned gen=(atomic_load(&passage_event)>>1)+1;
    atomic_store(&passage_event,(gen<<1)|(kind==2));
}
struct passage_voice {unsigned event,next;};
static struct passage_voice passage_live_voice,passage_dump_voice;
static void passage_mix(struct passage_voice *voice,int16_t *to,unsigned n,unsigned channels,float gain){
    unsigned value=atomic_load(&passage_event);
    if(!value||channels<2)return;
    if(voice->event!=value){voice->event=value;voice->next=0;}
    const int16_t *samples=passage_pcm[value&1];
    for(unsigned i=0;i<n && voice->next<PASSAGE_SAMPLES;i++,voice->next++){
        for(unsigned j=0;j<2;j++){
            int s=to[i*channels+j]+(int)(samples[2*voice->next+j]*gain);
            to[i*channels+j]=s>32767?32767:s< -32768?-32768:s;
        }
    }
}
