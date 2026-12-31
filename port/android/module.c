// 原版的模块：每个是一个普通的 .so（core.py 的 image），名字 libuw_<模块>.so，里头 uw_<模块> 记着起点和大小。由系统装，不自己映射可执行的内存
#include <dlfcn.h>
#include <pthread.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
long a_slot(pthread_key_t k);void a_slot_check(pthread_key_t k,long at);extern pthread_key_t g_key18;
uint8_t *a_module(const char *name,unsigned long *size){
    char p[200];const char *at=getenv("UW_LIB");snprintf(p,sizeof p,"%s%slibuw_%s.so",at?at:"",at?"/":"",name);void *h=dlopen(p,RTLD_NOW|RTLD_LOCAL);if(!h){fprintf(stderr,"[安卓] 装不上 %s\n",dlerror());abort();}
    snprintf(p,sizeof p,"uw_%s",name);const uint64_t *t=dlsym(h,p);if(!t){fprintf(stderr,"[安卓] 没有 %s\n",p);abort();}*size=t[1];return (uint8_t*)t[0];}
void a_slots_here(void){static long at;static pthread_once_t once=PTHREAD_ONCE_INIT;extern void a_slots_measure(void);pthread_once(&once,a_slots_measure);at=a_slot(g_key18);extern long a_slot_18;if(at!=a_slot_18){fprintf(stderr,"[安卓] 这条线程的线程槽不在开机时量的位置（%ld，开机时 %ld）\n",at,a_slot_18);abort();}}
long a_slot_18;void a_slots_measure(void){a_slot_18=a_slot(g_key18);}
