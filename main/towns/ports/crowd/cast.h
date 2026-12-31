// 哪座港用哪套重绘人物，哪张底图配哪张遮挡图。宿主和离线渲染共用这一份。
#pragma once
#include <stdio.h>
#include <string.h>
static const char *crowdOf(unsigned port){
    switch(port){
    #include "crowd/ports.h"
    }
    return "";
}
// 街景底图的遮挡图叫什么：crowd/cover/<目录_图名>。斯德哥尔摩和加勒比海岸都有一张 roadstead，必须带目录。
static const char *coverName(char out[80],const char *dir,const char *art){
    if(!strncmp(art,"../",3))snprintf(out,80,"%s",art+3);else snprintf(out,80,"%s_%s",dir,art);
    for(char *c=out;*c;c++)if(*c=='/')*c='_';
    return out;
}
