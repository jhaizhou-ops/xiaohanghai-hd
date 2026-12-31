// 自带的国标表和系统的 54936 逐字对：双字节区 126×190 格，去一趟、回一趟。clang 编成 exe 在 Windows 上跑
#include <windows.h>
#include <uchar.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "../win/gb.inc"
int main(void){
    _putenv("GB_OWN=1");int cells=0,none=0,to=0,back_=0,shown=0;
    for(int h=0x81;h<=0xfe;h++)for(int l=0x40;l<=0xfe;l++){if(l==0x7f)continue;cells++;const char s[3]={(char)h,(char)l,0};wchar_t a[4]={0},b[4]={0};const int m=MultiByteToWideChar(54936,MB_ERR_INVALID_CHARS,s,2,a,4),n=gb_wide(54936,MB_ERR_INVALID_CHARS,s,2,b,4);
        if(!m&&!n){none++;continue;}if(m!=n||a[0]!=b[0]){to++;if(shown++<8)printf("去 %02x%02x 系统 %d %04x 自己 %d %04x\n",h,l,m,a[0],n,b[0]);continue;}
        char p[8]={0},q[8]={0};const int i=WideCharToMultiByte(54936,0,a,1,p,8,0,0),j=gb_bytes(54936,0,b,1,q,8,0,0);if(i!=j||memcmp(p,q,i)){back_++;if(shown++<16)printf("回 %04x 系统 %d 自己 %d\n",a[0],i,j);}}
    const char *t="\xbf\xa8\xcb\xb9\xcc\xd8\xc2\xde\xc9\xcc\xbb\xe1 A1";wchar_t a[40],b[40];const int m=MultiByteToWideChar(54936,0,t,-1,a,40),n=gb_wide(54936,0,t,-1,b,40);
    printf("格子 %d，两边都没有 %d，去不一样 %d，回不一样 %d，整句 %s（%d %d）\n",cells,none,to,back_,m==n&&!wcscmp(a,b)?"一样":"不一样",m,n);return to||back_;
}
