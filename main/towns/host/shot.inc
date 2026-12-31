    // 原样像素一帧接一帧写进管道，每帧 take.w×take.h×4 字节，行间不留空
    if(!strcmp(path,"@company")){
        if(!take.pipe)take.pipe=fopen("capture.pipe","wb");
        BOOL ok=!bgra&&take.pipe&&w==take.w&&h==take.h;
        for(size_t y=0;ok&&y<h;y++)ok=fwrite((const char*)buf.contents+y*row,1,w*4,take.pipe)==w*4;
        if(!ok){if(!take.bad++)MLOG("[take] capture pipe error %zux%zu bgra %d",w,h,bgra);return;}
        fflush(take.pipe);
        return;
    }
