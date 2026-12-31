// 苹果的压缩库。LZFSE → 开源的 lzfse（同一家出的同一种格式）；ZLIB（不带头尾的 deflate，RFC 1951）→ 下面自己写的，只有解。
// 哪种格式一定要分清：头一版不管要哪种都拿 LZFSE 解，奥义的编排和图全解成空的，一放奥义就崩。
#pragma once
#include <stdint.h>
#include <stddef.h>
#include <string.h>
enum{COMPRESSION_LZ4=0x100,COMPRESSION_ZLIB=0x205,COMPRESSION_LZFSE=0x801};typedef int compression_algorithm;
#ifdef __cplusplus
extern "C" {
#endif
size_t lzfse_decode_buffer(uint8_t*,size_t,const uint8_t*,size_t,void*),lzfse_encode_buffer(uint8_t*,size_t,const uint8_t*,size_t,void*);
#ifdef __cplusplus
}
#endif
typedef struct{uint16_t fast[1024],count[16],sym[288];}DeflateTree;      // fast：低十位直接查，符号<<4|几位；0 是码更长，一位一位走
static inline int deflate_tree(DeflateTree *t,const uint8_t *len,int n){
    uint16_t at[16],code[16];int left=1;memset(t,0,sizeof *t);for(int i=0;i<n;i++)t->count[len[i]]++;t->count[0]=0;at[1]=0;code[1]=0;
    for(int i=1;i<16;i++){left=left*2-t->count[i];if(left<0)return 0;if(i<15)at[i+1]=(uint16_t)(at[i]+t->count[i]),code[i+1]=(uint16_t)((code[i]+t->count[i])<<1);}
    for(int i=0;i<n;i++){const int l=len[i];if(!l)continue;t->sym[at[l]++]=(uint16_t)i;unsigned c=code[l]++,r=0;if(l>10)continue;for(int k=0;k<l;k++)r|=(c>>k&1)<<(l-1-k);for(;r<1024;r+=1u<<l)t->fast[r]=(uint16_t)(i<<4|l);}
    return 1;
}
// 解到 to 里，最多 room 字节，返回写了几个；数据坏了返回 0
static inline size_t deflate_open(uint8_t *to,size_t room,const uint8_t *p,size_t n){
    static const uint16_t LB[29]={3,4,5,6,7,8,9,10,11,13,15,17,19,23,27,31,35,43,51,59,67,83,99,115,131,163,195,227,258},DB[30]={1,2,3,4,5,7,9,13,17,25,33,49,65,97,129,193,257,385,513,769,1025,1537,2049,3073,4097,6145,8193,12289,16385,24577};
    static const uint8_t LX[29]={0,0,0,0,0,0,0,0,1,1,1,1,2,2,2,2,3,3,3,3,4,4,4,4,5,5,5,5,0},DX[30]={0,0,0,0,1,1,2,2,3,3,4,4,5,5,6,6,7,7,8,8,9,9,10,10,11,11,12,12,13,13},ORD[19]={16,17,18,0,8,7,9,6,10,5,11,4,12,3,13,2,14,1,15};
    const uint8_t *e=p+n;uint64_t b=0;int k=0,dry=0,last=0;size_t o=0;DeflateTree L,D;
#define FILL while(k<=56){if(p<e)b|=(uint64_t)*p++<<k;else if(++dry>8)return 0;k+=8;}
#define TAKE(v,c) const unsigned v=(unsigned)(b&((1ull<<(c))-1));b>>=(c);k-=(c);
#define READ(v,T) int v;{const unsigned f=(T).fast[b&1023];if(f){v=(int)(f>>4);b>>=f&15;k-=(int)(f&15);}else{int c=0,first=0,at=0,i=1;for(v=-1;i<16;i++){c|=(int)(b&1);b>>=1;k--;const int m=(T).count[i];if(c-m<first){v=(T).sym[at+c-first];break;}at+=m;first=(first+m)<<1;c<<=1;}if(v<0)return 0;}}
    while(!last){
        FILL TAKE(fin,1) TAKE(kind,2) last=(int)fin;
        if(kind==3)return 0;
        if(kind==0){const int odd=k&7;b>>=odd;k-=odd;TAKE(m,16) TAKE(w,16) if((m^w)!=0xffff)return 0;size_t left=m;while(left&&k>=8){if(o==room)return o;to[o++]=(uint8_t)b;b>>=8;k-=8;left--;}if(left){if(dry||(size_t)(e-p)<left)return 0;const size_t c=left<room-o?left:room-o;memcpy(to+o,p,c);o+=c;p+=left;b=0;k=0;if(c<left)return o;}continue;}
        uint8_t len[320];
        if(kind==1){memset(len,8,144);memset(len+144,9,112);memset(len+256,7,24);memset(len+280,8,8);deflate_tree(&L,len,288);memset(len,5,30);deflate_tree(&D,len,30);}
        else{TAKE(hl,5) TAKE(hd,5) TAKE(hc,4) const int nl=(int)hl+257,nd=(int)hd+1;if(nl>286||nd>30)return 0;memset(len,0,19);for(int i=0;i<(int)hc+4;i++){FILL TAKE(v,3) len[ORD[i]]=(uint8_t)v;}if(!deflate_tree(&L,len,19))return 0;
            for(int i=0;i<nl+nd;){FILL READ(s,L) if(s<16){len[i++]=(uint8_t)s;continue;}uint8_t v=0;int r;if(s==16){if(!i)return 0;v=len[i-1];TAKE(q,2) r=3+(int)q;}else if(s==17){TAKE(q,3) r=3+(int)q;}else{TAKE(q,7) r=11+(int)q;}if(i+r>nl+nd)return 0;while(r--)len[i++]=v;}
            uint8_t far_[30];memcpy(far_,len+nl,(size_t)nd);if(!len[256]||!deflate_tree(&L,len,nl)||!deflate_tree(&D,far_,nd))return 0;}
        for(;;){FILL READ(s,L) if(s<256){if(o==room)return o;to[o++]=(uint8_t)s;continue;}if(s==256)break;s-=257;if(s>28)return 0;TAKE(x,LX[s]) size_t m=LB[s]+x;READ(d,D) if(d>29)return 0;FILL TAKE(y,DX[d]) const size_t back=DB[d]+y;if(back>o)return 0;if(m>room-o)m=room-o;
            uint8_t *q=to+o;const uint8_t *r=q-back;o+=m;if(back>=m)memcpy(q,r,m);else while(m--)*q++=*r++;if(o==room)return o;}
    }
#undef FILL
#undef TAKE
#undef READ
    return o;
}
// LZ4 只有画纹章在内存里自压自解，用 LZFSE 顶；别的来路的 LZ4 解不了
#define compression_decode_buffer(d,dn,s,sn,w,a) ((a)==COMPRESSION_ZLIB?deflate_open(d,dn,s,sn):lzfse_decode_buffer(d,dn,s,sn,w))
#define compression_encode_buffer(d,dn,s,sn,w,a) ((a)==COMPRESSION_ZLIB?(size_t)0:lzfse_encode_buffer(d,dn,s,sn,w))
