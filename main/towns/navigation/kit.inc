unsigned lb_top(void);                                    // main/ui/logbook/bridge.c
// 底栏：选中哪一格、按没按下由原程序定，这里只管样子。图集三排：平时、选中、按下
extern _Atomic unsigned dm_ls_accept;
static BOOL navOpen(void){
    town->navAtlas=air_texture(town,1064,336,MTLPixelFormatRGBA8Unorm,"../../towns/navigation/B.rgba");
    town->navButton=air_texture(town,37,37,MTLPixelFormatRGBA8Unorm,"../../towns/navigation/B-plus.rgba");
    if(!town->navAtlas||!town->navButton){MLOG("[nav] missing art");return NO;}
    return YES;
}
typedef struct{uint32_t active,entered,action,pressed,last;}NavFocus;   // 选中第几格，0 没有；选中多久了；按下的样子留到哪一帧
static NavFocus navFocus(uint64_t frame){
    static NavFocus f;
    uint32_t now=(uint32_t)frame,action=atomic_load(&dm_ls_accept),active=streetFocus>=12&&streetFocus<17&&lb_top()==0x519840?(unsigned)streetFocus-11:0;   // 有对话盖着街景（CTownSceneView）就不点亮
    BOOL fresh=f.last+1!=now;
    if(fresh||active!=f.active){f.entered=now;f.pressed=0;}
    if(!fresh&&active&&action!=f.action)f.pressed=now+6;
    f.action=action;f.last=now;f.active=active;
    return f;
}
