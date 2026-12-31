// 画布页的声音。布、纸、木头是真录音（art.py 裁的）；笔擦过布是滤过的噪声，跟着手快慢。实现在 sound.m
#pragma once
#include <stdint.h>
enum{CS_FOLD,CS_LAY,CS_THUD,CS_CLOTH,CS_CLOTH2,CS_PAT,CS_FLAP,CS_SEA,CS_KINDS};
void crest_sound(int kind,double loud,double rate);
void crest_rub(double loud,int brush);                     // 0–2 三支笔，3 湿布；loud 0 停
void crest_sea(double loud);                               // 海浪，一直响着，0 停；慢慢跟过去
void crest_mix(int live,int16_t *to,unsigned n,unsigned ch,float gain);   // 混进 48 kHz 的一段。live：真喇叭；0 是录像那一路；gain 游戏里设的音量
void crest_sounds(const char *pack);void crest_hush(void); // 开页时装，收场放掉
