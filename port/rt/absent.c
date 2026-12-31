// 这一版 x86 没带进来的：32 位游戏的翻译、两个视频解码器（自带的是 ARM 汇编配置，要另配）、陆上单挑的画面。走到就响亮停住，不装作办成了
#include <stdbool.h>
#include <stdio.h>
#include <stdlib.h>
static void no(const char *n){fprintf(stderr,"[译文] 走到了没带进来的 %s\n",n);abort();}
#define NO(n) void n(void){no(#n);}
NO(arm32_cntpct_trampoline)NO(arm32_enter)NO(arm32_fallback_trampoline)NO(arm32_hle_trampoline)NO(arm32_svc_trampoline)NO(dav1d_close)NO(dav1d_data_create)NO(dav1d_data_unref)NO(dav1d_default_settings)NO(dav1d_flush)NO(dav1d_get_picture)NO(dav1d_open)NO(dav1d_picture_unref)NO(dav1d_send_data)NO(vpx_codec_control_)NO(vpx_codec_dec_init_ver)NO(vpx_codec_decode)NO(vpx_codec_destroy)NO(vpx_codec_err_to_string)NO(vpx_codec_error)NO(vpx_codec_error_detail)NO(vpx_codec_get_frame)NO(vpx_codec_vp8_dx)NO(vpx_codec_vp9_dx)NO(vpx_img_alloc)NO(vpx_img_free)
#ifndef PORT_GAME      // Intel Mac 整个游戏的那份，陆上单挑是真的（port/mac/build.py）
NO(street_close)NO(street_draw)NO(street_open)NO(street_round)NO(street_step)
bool street_idle(void){return true;}float street_shown(void){return 0;}   // 没有画面时原程序照走，见 交接/接口.md
#endif
const char *dav1d_version(void){return "没带";}const char *vpx_codec_version_str(void){return "没带";}
