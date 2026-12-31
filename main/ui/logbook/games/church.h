// 教堂五处 18790：17 个点位是子按钮，编号只有 0（对）和 1（错），所以按它在平面图上的位置认；圈上没有在按钮 +8。0x14 说定，会说话；0x15 放弃
static uint8_t *spotAt(int i){                             // 第几处 → 它的子按钮：左上角 = 平面图左上角（+0xb0）+ 各处的（+0x140 起）
    const int64_t *p=(int64_t*)denView,x=p[0x16]+p[0x28+i*2],y=p[0x17]+p[0x29+i*2];uint8_t *c=*(uint8_t**)(denBase(denView)+0x20);while(c&&!(*(int64_t*)(c+0x80)==x&&*(int64_t*)(c+0x88)==y&&*(int64_t*)(c+0x38)<2))c=*(uint8_t**)(c+0x10);return c;
}
void church_read(int on[CHURCH_SPOTS]){for(int i=0;i<CHURCH_SPOTS;i++){uint8_t *c=spotAt(i);on[i]=c&&denOf(c)[8];}}
void church_mark(int i){uint8_t *c=spotAt(i);if(c)VT(void,denView,8,void*,void*,int64_t)(denView,c,*(int64_t*)(c+0x38));}
static void churchFrame(double now,float dt){
    static float ring[CHURCH_SPOTS],gone[CHURCH_SPOTS];static int was[CHURCH_SPOTS],fresh,rung;static double over;static const int RIGHT_[5]={0,2,5,8,15};
    if(denView){int on[CHURCH_SPOTS];church_read(on);over=0;rung=0;for(int i=0;i<CHURCH_SPOTS;i++){if(!fresh){was[i]=0;ring[i]=gone[i]=0;}if(on[i]&&!was[i]){ring[i]=0;gone[i]=1;den_sound(SND_PEN,.5f,(CHURCH_SPOT[i][0]-1280)/1300);}was[i]=on[i];}fresh=1;}
    else{fresh=0;if(!over)over=now;}
    for(int i=0;i<CHURCH_SPOTS;i++){if(was[i])ring[i]=fminf(1,ring[i]+dt/.34f);else gone[i]=fmaxf(0,gone[i]-dt/.18f);if(gone[i]<=0)continue;
        const float *s=CHURCH_SPOT[i],w=fmaxf(150,s[2]*2.7f),h=fmaxf(118,s[3]*2.6f);const DenCell *c=CHURCH_RING;
        den.card[den.cards++]=(DenCard){.x=s[0]-w/2,.y=s[1]-h/2,.w=w,.h=h,.u=c->u,.v=c->v,.uw=i&1?-c->w:c->w,.vh=c->h,.how=CARD_RING,.alpha=gone[i],.a=den_ease(ring[i])*1.05f};}
    if(den.focus>=0&&denView){const float *s=CHURCH_SPOT[den.focus],w=s[2]*1.15f,h=s[3]*1.15f;den.card[den.cards++]=(DenCard){.x=s[0]-w,.y=s[1]-h,.w=2*w,.h=2*h,.how=CARD_LIGHT,.alpha=.75f+.15f*sinf(now*3),.a=s[0]-w,.b=s[0]+w,.c=s[0]-w,.d=s[0]+w};}
    if(denView)return;const float t=now-over;
    if(den.end==1)for(int k=0;k<5;k++){                    // 说对了：五件圣物一件件落在圈里
        const float a=t-.55f-k*.42f;if(a<0)continue;const float *s=CHURCH_SPOT[RIGHT_[k]];const DenCell *c=CHURCH_GIFT+k;const float f=fminf(1,a/.34f),drop=(1-f*f)*230,hop=a>.34f&&a<.56f?sinf((a-.34f)/.22f*M_PI)*9:0,z=1.f,w=c->w*z,h=c->h*z,x=s[0],y=s[1]+h*.36f;
        den.card[den.cards++]=(DenCard){.x=x-w*.62f+drop*.25f,.y=y-w*.28f,.w=w*1.35f,.h=w*.52f,.how=CARD_SHADE,.alpha=.62f*f};
        den.card[den.cards++]=(DenCard){.x=x-w/2,.y=y-h-drop-hop,.w=w,.h=h,.u=c->u,.v=c->v,.uw=c->w,.vh=c->h,.alpha=fminf(1,a/.12f),.turn=(1-f)*.12f*(k&1?1:-1)};
        if(f>=1&&rung<=k){rung=k+1;den_sound(k==3||k==0?SND_CUP:SND_CLINK,.7f,(x-1280)/1300);}}
    if(den.end==2){if(!rung){rung=1;den_sound(SND_RUMBLE,.8f,0);}den.shake=fmaxf(0,.8f-t*.42f);den.gloom=.55f*den_ease(t/.9f);}
}
