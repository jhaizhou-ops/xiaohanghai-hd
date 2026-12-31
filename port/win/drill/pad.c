// 走查用的假手柄，不进包。编成 xinput1_4.dll 放在程序旁边，游戏找手柄库时先装上它，走的是真手柄那条路（odds.mm 的 watchPads），不用装驱动。
// PAD_FILE=文件，一行一只手柄：钮（XINPUT 的位，十进制） 左横 左竖 右横 右竖（-1 到 1） [1＝摇杆自己抖]。没有这一行就是没插。用法见 port/gpu/padwin.py
#include <windows.h>
#include <stdio.h>
#include <stdlib.h>
typedef struct{WORD b;BYTE lt,rt;SHORT lx,ly,rx,ry;}G;typedef struct{DWORD n;G g;}S;
__declspec(dllexport) DWORD WINAPI XInputGetState(DWORD i,S *s){
    static S was[4];char l[128];FILE *f=getenv("PAD_FILE")?fopen(getenv("PAD_FILE"),"r"):0;if(!f)return was[i&3].n?*s=was[i&3],0:ERROR_DEVICE_NOT_CONNECTED;      // 正在换文件的那一瞬：照上一回的
    int at=0,ok=0,b=0,shake=0;float a[4]={0};while(fgets(l,sizeof l,f))if(at++==(int)i){ok=sscanf(l,"%d %f %f %f %f %d",&b,a,a+1,a+2,a+3,&shake)>=5;break;}fclose(f);
    if(!ok)return ERROR_DEVICE_NOT_CONNECTED;G g={(WORD)b,0,0,(SHORT)(a[0]*32767),(SHORT)(a[1]*32767),(SHORT)(a[2]*32767),(SHORT)(a[3]*32767)};if(shake)g.lx+=(SHORT)(rand()%400-200);
    if(memcmp(&g,&was[i].g,sizeof g)||!was[i].n)was[i].g=g,was[i].n++;*s=was[i];return 0;}
BOOL WINAPI DllMain(HINSTANCE h,DWORD why,void *x){return TRUE;}
