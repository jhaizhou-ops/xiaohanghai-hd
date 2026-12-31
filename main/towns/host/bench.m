// 城里的台子：不开窗、不带海面，单跑内核，给 ports/coast/qa/session.py 那些走查用。按键走 DM_CTL，截图是内核合成好的整张画。用法 bench <baked 目录>
#import <Foundation/Foundation.h>
#include <pthread.h>
int dm_main(int argc,char **argv);
// 捏船的船模归海面那块程序（main/forge），这里没链：台子当没开着，图纸只记账不摆样子
int bench_on(void){return 0;}
void forge_put(int shell,const char *plan){}
int forge_lost(void){return 0;}int forge_shut(void){return 0;}int forge_tell(void){return 0;}void forge_again(void){}void forge_warm(void){}const char *forge_start(int type,int shell,int crest){return 0;}void bench_home(const char *plan){}int share_codes(const void *d,size_t n,void *to,int most){return 0;}int share_read(const char *path,id take){return 0;}
static void *go(void *a){dm_main(2,a);exit(0);}
int main(int argc,char **argv){
    pthread_attr_t a;pthread_attr_init(&a);pthread_attr_setstacksize(&a,64u<<20);pthread_t t;pthread_create(&t,&a,go,argv);      // 原程序的主线程栈要大
    dispatch_main();
}
