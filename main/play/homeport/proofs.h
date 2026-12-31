#pragma once
// 七件霸者之证各是哪天得的（内测 某位玩家：架子上看不出集齐几件）。到没到手、叫什么、在哪片海，都读原版那本账；
// 日子原版没记，记在这儿，跟着存档走，做法同补给站（village.h）。从前就到手的没有日子，写 0，页上不写日期
typedef struct{int version,day[7];}ProofBook;static ProofBook proofBk;static unsigned proofHad;      // day 从 1 起；proofHad：上回看时到手哪几件，一片海一位
static unsigned proofOwned(void){int s[7],a[7];const int n=proofs(s,a,-1);unsigned m=0;for(int i=0;i<n;i++)m|=1u<<a[i];return m;}
static void proofSweep(void){                              // 归属一动、存档之前都来看一眼：新到手的记今天；丢了的抹掉，找回来重记
    const unsigned now=proofOwned();for(int k=0;k<7;k++)if((now^proofHad)>>k&1)proofBk.day[k]=now>>k&1?1+(int)(*(uint32_t*)W(0x10)/48):0;proofHad=now;
}
static void proof_slot_none(void){memset(&proofBk,0,sizeof proofBk);proofHad=0;}
static void proof_slot_saved(int slot){proofSweep();proofBk.version=1;int any=0;for(int k=0;k<7;k++)any|=proofBk.day[k];side_save("proof",slot,&proofBk,any?sizeof proofBk:0);}
static void proof_slot_loaded(int slot){                   // 原版那格读完以后叫
    proof_slot_none();ProofBook b;if(side_load("proof",slot,&b,sizeof b)==(long)sizeof b&&b.version==1)proofBk=b;proofHad=proofOwned();for(int k=0;k<7;k++)if(!(proofHad>>k&1)||proofBk.day[k]<0)proofBk.day[k]=0;
    for(int i=0;i<HEARD_ITEMS;i++)inHand(i);              // 旧存档里剧情白给的宝物，见 gains.h
}
static void proofTell(CoreBooks *b){
    int s[7],a[7];const int n=proofs(s,a,-1);for(int k=0;k<7;k++)utf8(b->proof[k].sea,sizeof b->proof[k].sea,areaName(k));
    for(int i=0;i<n;i++){b->proof[a[i]].item=s[i]+1;utf8(b->proof[a[i]].name,sizeof b->proof[a[i]].name,itemName(s[i]));b->proof[a[i]].day=proofBk.day[a[i]];}
}
