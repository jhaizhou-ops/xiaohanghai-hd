// 各港自己的底图、招牌、行人，都归这座城的 Town，离城一起放。
#include "crowd/cast.h"
static id<MTLTexture> crowdSheet(Town *town,const char *name){
    char file[128];snprintf(file,sizeof file,"../../towns/ports/crowd/%s.pack",name);
    return town_pack(town,file);
}
static id<MTLComputePipelineState> northStage;
static BOOL north_open(void){
    if(town->scene)return town->scene>0;
    town->scene=-1;
    unsigned city=town->city;
    if(!northStage){
        NSError *err=nil;
        id<MTLLibrary> lib=town_lib("north",&err);
        northStage=lib?town_pipe(lib, @"north", &err):nil;
        if(!northStage){MLOG("[town] north shader %s",err.description.UTF8String);return NO;}
    }
    const PortSpec *spec=portSpec+city;
    char file[160];
    for(unsigned k=0;k<4;k++){
        if(mappedPort(city) && k==3)continue;
        for(unsigned j=0;j<k;j++)if(!strcmp(spec->art[k],spec->art[j])){town->plate[k]=town->plate[j];town->cover[k]=town->cover[j];}
        if(town->plate[k])continue;
        snprintf(file,sizeof file,"../../towns/ports/%s/%s.pack",spec->dir,spec->art[k]);
        if(!(town->plate[k]=town_pack(town,file)))return NO;
        if(k==3)continue;                              // 第 4 张是广场，人不走到东西后面去
        char key[80];snprintf(file,sizeof file,"../../towns/ports/crowd/cover/%s.pack",coverName(key,spec->dir,spec->art[k]));
        if(!(town->cover[k]=town_pack(town,file)))return NO;
    }
    if(!mappedPort(city)){
        snprintf(file,sizeof file,"../../towns/ports/%s/shops.pack",spec->dir);
        if(!(town->signs=town_pack(town,file)))return NO;
    }
    town->crowd=crowdSheet(town,crowdOf(city));
    if(!town->crowd)return NO;
    town->scene=1;MLOG("[town] %s ready",spec->name);return YES;
}
