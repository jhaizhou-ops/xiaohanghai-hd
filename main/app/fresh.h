// “有新版”：官网放一份 version.json，标题页出来以后后台取一次，自己平台那一项的版号比我大才提示。这里只管读懂和比大小，纯 C，各平台一份；取文件、开网页在 fresh_do.h。
// 文件长这样：{"v":1,"app":{"ios":{"n":3785,"say":["修好了……"]},"mac":{…}}}。读不懂就当没这回事
// 网址写死在这里，不从文件里取：文件就算被人动过，也带不走玩家
#pragma once
#include <stddef.h>
#include <string.h>
#include <stdio.h>
#include <stdlib.h>
#define FRESH_FROM "https://example.com/version.json"
#define FRESH_BAIDU "https://example.com/go/baidu"         // 官网转去当时的网盘，网盘换了地址，老版本照样点得开
#define FRESH_QUARK "https://example.com/go/quark"
#define FRESH_SITE "https://example.com/download?on="   // 后头接平台名：ios mac mac-intel windows android
enum{FRESH_SAY=3,FRESH_WORDS=40,FRESH_LINE=FRESH_WORDS*4+4,FRESH_BYTES=65536,FRESH_WAIT=5};      // 最多几条、每条几个字、一条占几字节、文件最大多少、等几秒
typedef struct{int n,says;char say[FRESH_SAY][FRESH_LINE];}Fresh;
typedef struct{const char *at,*end;}FreshIn;
static void fresh_gap(FreshIn *f){while(f->at<f->end&&(*f->at==' '||*f->at=='\t'||*f->at=='\n'||*f->at=='\r'))f->at++;}
static int fresh_is(FreshIn *f,char c){fresh_gap(f);if(f->at<f->end&&*f->at==c){f->at++;return 1;}return 0;}
static int fresh_hex(FreshIn *f){int v=0;for(int i=0;i<4;i++){if(f->at>=f->end)return -1;const char c=*f->at++;const int d=c>='0'&&c<='9'?c-'0':c>='a'&&c<='f'?c-'a'+10:c>='A'&&c<='F'?c-'A'+10:-1;if(d<0)return -1;v=v*16+d;}return v;}
// 一串字。to 收下头 FRESH_WORDS 个字，控制字、换行、改变书写方向的都丢掉；不是正经的 UTF-8 就算读不懂
static int fresh_text(FreshIn *f,char *to,size_t room){
    if(!fresh_is(f,'"'))return 0;size_t k=0;int words=0;
    while(f->at<f->end){
        unsigned c=(unsigned char)*f->at++;if(c=='"'){if(room)to[k]=0;return 1;}if(c<32)return 0;
        if(c=='\\'){
            if(f->at>=f->end)return 0;const char e=*f->at++;
            if(e=='u'){int h=fresh_hex(f);if(h<0||(h>=0xdc00&&h<0xe000))return 0;c=(unsigned)h;if(h>=0xd800&&h<0xdc00){if(f->end-f->at<2||f->at[0]!='\\'||f->at[1]!='u')return 0;f->at+=2;const int l=fresh_hex(f);if(l<0xdc00||l>0xdfff)return 0;c=0x10000+((unsigned)(h-0xd800)<<10)+(unsigned)(l-0xdc00);}}
            else if(e=='"'||e=='\\'||e=='/')c=(unsigned char)e;else if(e=='n'||e=='t'||e=='r'||e=='b'||e=='f')c=' ';else return 0;
        }else if(c>=0x80){const int more=c>=0xf0&&c<0xf5?3:c>=0xe0&&c<0xf0?2:c>=0xc2&&c<0xe0?1:-1;if(more<0||f->end-f->at<more)return 0;unsigned v=c&(0x3f>>more);for(int i=0;i<more;i++){const unsigned b=(unsigned char)*f->at++;if((b&0xc0)!=0x80)return 0;v=v<<6|(b&0x3f);}
            if(v<(more==1?0x80u:more==2?0x800u:0x10000u)||(v>=0xd800&&v<0xe000)||v>0x10ffff)return 0;c=v;}
        if(!room||words>=FRESH_WORDS||c<32||(c>=0x7f&&c<0xa0)||(c>=0x200b&&c<=0x200f)||(c>=0x2028&&c<=0x202e)||(c>=0x2060&&c<=0x206f)||c==0xfeff)continue;
        char b[4];const int n=c<0x80?1:c<0x800?2:c<0x10000?3:4;if(k+(size_t)n>=room)continue;
        if(n==1)b[0]=(char)c;else{b[0]=(char)((n==2?0xc0:n==3?0xe0:0xf0)|c>>6*(n-1));for(int i=1;i<n;i++)b[i]=(char)(0x80|(c>>6*(n-1-i)&0x3f));}memcpy(to+k,b,(size_t)n);k+=(size_t)n;words++;
    }
    return 0;
}
static int fresh_int(FreshIn *f,int *to){fresh_gap(f);long v=0;int n=0;while(f->at<f->end&&*f->at>='0'&&*f->at<='9'&&n<9)v=v*10+(*f->at++-'0'),n++;if(!n||(f->at<f->end&&strchr("0123456789.eE",*f->at)))return 0;*to=(int)v;return 1;}
static int fresh_skip(FreshIn *f,int deep){                  // 用不着的一项，跳过去
    fresh_gap(f);if(f->at>=f->end||deep>8)return 0;const char c=*f->at;
    if(c=='"')return fresh_text(f,NULL,0);
    if(c=='{'||c=='['){const char shut=c=='{'?'}':']';f->at++;if(fresh_is(f,shut))return 1;do{if(c=='{'&&(!fresh_text(f,NULL,0)||!fresh_is(f,':')))return 0;if(!fresh_skip(f,deep+1))return 0;}while(fresh_is(f,','));return fresh_is(f,shut);}
    const char *was=f->at;while(f->at<f->end&&strchr("+-.0123456789abcdefghijklmnopqrstuvwxyzE",*f->at)&&*f->at)f->at++;return f->at>was;
}
static int fresh_one(FreshIn *f,Fresh *to){                  // 一个平台那一项
    int got=0;memset(to,0,sizeof *to);if(!fresh_is(f,'{'))return 0;if(fresh_is(f,'}'))return 0;
    do{char key[8];if(!fresh_text(f,key,sizeof key)||!fresh_is(f,':'))return 0;
        if(!strcmp(key,"n")){if(!fresh_int(f,&to->n))return 0;got=1;}
        else if(!strcmp(key,"say")){if(!fresh_is(f,'['))return 0;if(!fresh_is(f,']')){do{char s[FRESH_LINE];if(!fresh_text(f,s,sizeof s))return 0;if(*s&&to->says<FRESH_SAY)memcpy(to->say[to->says++],s,sizeof s);}while(fresh_is(f,','));if(!fresh_is(f,']'))return 0;}}
        else if(!fresh_skip(f,0))return 0;
    }while(fresh_is(f,','));return fresh_is(f,'}')&&got;
}
// 还回：1 读懂了，自己平台那一项在 to 里；0 读懂了，但没有自己平台的（下载关着、没在放）；-1 读不懂
static int fresh_read(const void *body,size_t n,const char *who,Fresh *to){
    FreshIn f={(const char*)body,(const char*)body+n};int v=0,app=0,mine=0;memset(to,0,sizeof *to);if(!body||!n||n>FRESH_BYTES)return -1;if(n>=3&&!memcmp(body,"\xef\xbb\xbf",3))f.at+=3;
    if(!fresh_is(&f,'{'))return -1;
    do{char key[8];if(!fresh_text(&f,key,sizeof key)||!fresh_is(&f,':'))return -1;
        if(!strcmp(key,"v")){if(!fresh_int(&f,&v))return -1;}
        else if(!strcmp(key,"app")){app=1;if(!fresh_is(&f,'{'))return -1;if(!fresh_is(&f,'}')){do{char it[16];if(!fresh_text(&f,it,sizeof it)||!fresh_is(&f,':'))return -1;if(strcmp(it,who)){if(!fresh_skip(&f,0))return -1;}else if(fresh_one(&f,to))mine=1;else return -1;}while(fresh_is(&f,','));if(!fresh_is(&f,'}'))return -1;}}
        else if(!fresh_skip(&f,0))return -1;
    }while(fresh_is(&f,','));
    if(!fresh_is(&f,'}'))return -1;fresh_gap(&f);return f.at!=f.end||v!=1||!app?-1:mine;
}
// 我是第几版：“0.1.3785（62102bdf）”里的 3785。自己编的包（末尾带“改”，或者没有版本）是 0，不查
static int fresh_mine(const char *version){int a,b,n;return version&&sscanf(version,"%d.%d.%d",&a,&b,&n)==3&&!strstr(version,"，改")?n:0;}
