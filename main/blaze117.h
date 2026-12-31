// 武装炮台起火（原版 d4c70 起火，5f1d0 烧和扑灭）。包在 Duel::Fight 里。
// 炮弹打中、没打沉，掷 0–99，不大于炮台的间数就起火：没有炮台也有百分之一。起了火船不会当场沉。
// 烧的只有玩家自己那一队：世界的钟在海战里照走，每 12 拍（两小时）一次，掉 0–2 点耐久，再看能不能扑灭——
// 五分之一直接灭，不然掷 0–499，小于管船人的统率力就灭；旗舰看副官舱里那位，没有就是主角。敌船、友军着了火只看得见，不掉耐久。
// 原版火能把耐久烧到 0 而船不沉（之后还打不着它），这里最少留 1。打完仗火就没了（939f0）。
bool blaze117[Ships]{};int outs117[Ships]{};                 // 正烧着；这一仗扑灭过几回，回去算经验
int seat117[Ships]{};float doused117[Ships]{};               // 烧在六间里的哪一间；几时灭的，火苗跟着小下去
unsigned die117=0x5a17c3u;                                  // 骰子自己一串，不动别的
int cast117(int n){die117=die117*1664525u+1013904223u;return int((die117>>16)%unsigned(n));}
void spark117(int k){                                       // 挨了一轮炮之后
 if(result||lost[k]||shipless(k)||hp[k].hull<=0||men[k]<=0)return;
 static const int odds=getenv("FIRE117")?atoi(getenv("FIRE117")):-1;      // 出片、自检：百分之几起火
 const int rooms=odds>=0?odds:batteries103(k),roll=cast117(100);if(log)fprintf(stderr,"ROLL117 %.3f %d %d<=%d\n",clock,k,roll,rooms);if(roll>rooms)return;
 auto &w=wreck[k];auto &a=hp[k];const int side=a.lastHit.z>0?1:0,slot=a.lastHit.x>5?2:a.lastHit.x<-5?0:1;
 const bool again=blaze117[k];blaze117[k]=true;seat117[k]=side*3+slot;doused117[k]=0;
 auto &c=w.cell[side][slot];c.point=clamp(a.lastHit.x,-14.f,14.f);c.heat=max(c.heat,.9f);c.breach=max(c.breach,.5f);
 for(int j:{slot-1,slot+1})if(j>=0&&j<3)w.cell[side][j].heat=max(w.cell[side][j].heat,.55f);      // 旁边的也燎着
 kindle54(k,a.lastHit);if(!this->side[k])speak119(Fire119,voice119(k,9),k);
 if(log)fprintf(stderr,"FIRE117 %.3f %d rooms=%d roll=%d%s\n",clock,k,rooms,roll,again?" again":"");
}
void burn117(){                                             // 每 12 拍
 for(int k=0;k<n;k++)if(blaze117[k]&&!line111[k]&&!lost[k]&&!result){
   const int had=points102(k),gone=min(cast117(3),had-1);if(gone>0){hp[k].hull=max(0.f,hp[k].hull-100.f*gone/stout101(k));waver102(k,true);}      // 原版烧掉的不跳数字，跳了会盖住刚挨炮的那个数
   const int lucky=cast117(100);const bool out=lucky<20||cast117(500)<captain[k].lead;
   if(log)fprintf(stderr,"BURN117 %.3f %d -%d = %d lead=%d%s\n",clock,k,max(0,gone),points102(k),captain[k].lead,out?" out":"");
   if(out){blaze117[k]=false;outs117[k]++;doused117[k]=clock;speak119(k?OutFar119:Out119,voice119(k,15),k);}
 }
}
// 画面上的火：烧着的那一间不让它自己熄；扑灭了两三秒里小下去
void glow117(float dt){
 for(int k=0;k<n;k++){
   auto &c=wreck[k].cell[seat117[k]/3][seat117[k]%3];
   if(blaze117[k]&&!sinking(k))c.heat=max(c.heat,.82f);
   else if(doused117[k]>0&&clock-doused117[k]<4)for(auto &side:wreck[k].cell)for(auto &q:side)q.heat*=expf(-1.6f*dt);      // 整条船一起灭，留一间没灭会把旁边的又点着
 }
}
