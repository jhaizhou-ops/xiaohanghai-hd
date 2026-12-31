// 海战里人物说话。包在 Duel::Fight 里，跟在 solorules105.inc 后面。什么时候说、谁来说照原版（d4c70 d3280 d5280 ddfa0 d9b80 de790 dea50 df630 5f1d0），原文在 talk119.inc。
// 这里只记“谁、说哪一套、说的是谁”，挑口吻、填名字、画出来归 frayhud.inc。
struct Said119 {int line,who,about;float at;};              // who 原版人物号；about 说的是哪条船，-1 没有
std::vector<Said119> said119;int downed119=-1;                // 最后一炮把船打沉的是谁
struct Name119 {char text[40];};Name119 names119[Ships]{};    // 船名，内核给的；没有就叫船型
void speak119(int line,int who,int about=-1){if(who<0)return;said119.push_back({line,who,about,clock});if(log)fprintf(stderr,"SAID119 %.3f %d who=%d about=%d\n",clock,line,who,about);}
// 旗舰上管某一摊的人：那种舱里头一个不是主角的；没有就看后面几摊，转一圈都没有就主角自己说（f33e0）。摊号照原版，换成舱号
int post119(int post)const{
 static const unsigned char cabin[16]={5,6,19,20,3,0,4,1,7,8,18,14,15,13,17,2};const auto &a=solo105.all;if(a.hands.empty())return -1;const int hero=a.hands[a.me].id;
 for(int turn=0;turn<2;turn++)for(int p=turn?1:post;p<16;p++)for(auto &d:a.hands)if(d.berth>=0&&d.post==cabin[p]&&d.id!=hero&&(p==post||d.id!=27))return d.id;
 return hero;
}
// 这条船上出面说话的：旗舰看哪一摊，僚舰是船长，没派船长算主角的，敌船、友军是他们提督（93a00）
int voice119(int k,int post)const{
 const auto &a=solo105.all;if(!k)return post119(post);if(line111[k]==1)return a.any?a.lord.id:-1;
 return captain[k].who>=0?captain[k].who:line111[k]||a.hands.empty()?-1:a.hands[a.me].id;
}
// 一条船不在了：沉了、被接舷拿下、降了。by 是谁打的，没有是 -1
void fell119(int k,int by,bool gaveUp){
 if(shipless(k))return;const bool taken=fate102[k]==4;
 if(side[k]){
   if(!taken){if(by>=0&&!side[by])speak119(Sank119,voice119(by,9),k);}
   else if(gaveUp){if(k!=1)speak119(Yields119,post119(1),k);}
   else if(by>=0)speak119(Took119,voice119(by,8),k);
 }else if(k){
   if(!taken)speak119(Gone119,post119(1),k);
   else if(gaveUp){if(line111[k])speak119(YieldAlly119,post119(1),k);else speak119(Yield119,voice119(k,1),k);}
   else speak119(Lost119,post119(1),k);
 }
}
void over119(){                                             // 分出胜负那一下
 const int me=post119(1);if(me<0)return;
 if(result==3){if(!beast)speak119(Leave119,me);return;}
 if(result==2){speak119(fate102[0]?NoHands119:Sinking119,me);speak119(Beaten119,me);return;}
 if(beast){speak119(Slain119,me,1);return;}if(walled(down120())){speak119(Won119,me);return;}
 if(fate102[1]==6){speak119(FoeFled119,me);return;}
 speak119(fate102[1]==4?FoeTaken119:FoeDown119,me);speak119(Won119,me);
}
