// 空显卡：收下原程序的画图指令，只做会改内存的那一种（拷贝），别的不画；交上来就算画完、上完屏。顶掉 towns/host/easel.m，接口说明在 nvn_obj.h
#include <stdatomic.h>
#include "dm.h"
#include "nvn_obj.h"
static _Atomic uint64_t sent,queued;static int inked;
uint64_t mtl_last_fence(void){return atomic_load(&sent);}int mtl_wait(uint64_t f,uint64_t ns){return atomic_load(&sent)>=f;}void mtl_set_frame(uint64_t f){}
void mtl_tex_init(const tex_t *t){}int mtl_tex_release(tex_t *t){return 1;}void mtl_tex_pin(uint64_t n){}void mtl_tex_unpin(uint64_t n){}
void mtl_reg_tex(int n,const tex_t *t,const view_t *v){}void mtl_reg_samp(int n,const samp_par *p){}
void mtl_exec(const uint8_t *p){
    for(;;){const op_hdr *h=(const op_hdr*)p;switch(h->op){
        case OP_END:return;
        case OP_COPY_B2B:{const p_copy_b2b *c=(const void*)(h+1);memmove((void*)c->to,(const void*)c->from,c->n);break;}
        case OP_DRAW:case OP_CLEAR_COLOR:case OP_COPY_B2T:inked=1;break;default:break;}p+=h->size;}
}
void mtl_sub_begin(void){inked=0;}uint64_t mtl_sub_commit(void){return inked?atomic_fetch_add(&sent,1)+1:atomic_load(&sent);}
void dm_gfx_shot_at(long long k,const char *path){dm_log("[dm] [nvn-mtl] [RED] 没有画面，截不了图 %s",path);}
uint64_t mtl_present(const tex_t *t,double period,const int crop[4],unsigned flags,uint64_t *copy){return atomic_fetch_add(&queued,1)+1;}
void mtl_present_wait(uint64_t k){}void mtl_present_flush(void){}void mtl_set_present_suspended(int on){}void mtl_suspend_drain(void){}
void dm_gfx_bufsnap(const char *key,uint64_t a,size_t n,const char *path){}void dm_gfx_passdump_next(long long n){}void dm_gfx_texdump_next(const char *path){}      // 按键文件（hle_hid.c）里还有几条指令叫这三个
