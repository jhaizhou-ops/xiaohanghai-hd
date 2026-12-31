static id<MTLTexture> scene_render(void);
extern _Atomic int lbStay;
extern int town_hidden(void);                              // town.m：整页盖着，底下不用画
static _Atomic uint64_t plazaUp;                           // 广场的画最近一次摆上屏是第几帧（compose.inc）
static __weak id<MTLTexture> sceneShown;                 // 这一帧画好的那张，归它那座城
static int scenePlate, scenePack;
// The game opens a new location by growing the new plate over the old one, so
// one frame binds two different backgrounds. The first is the scene proper;
// a later one is identified here and drawn on layer 1.
// It never touches menus, the market or the passage: those stay with the scene.
static id<MTLTexture> wipe_background(uint64_t serial, uint64_t now) {
    static struct { uint64_t serial, last; __weak id<MTLTexture> shown; } seen[16];
    int n = -1, old = 0;
    for (int i = 0; i < 16; i++) {
        if (seen[i].serial == serial) { n = i; break; }
        if (seen[i].last < seen[old].last) old = i;
    }
    if (n < 0 || now - seen[n].last > 30) {
        if (n < 0) n = old;
        seen[n].serial = serial;
        seen[n].last = 0;
        seen[n].shown = nil;
    }
    if (seen[n].last == now) return seen[n].shown;
    BOOL live = seen[n].shown != nil;
    seen[n].last = now;
    seen[n].shown = nil;
    int pack, plate = sceneIdentify(serial, &pack);
    if (!plate) return nil;
    if (sceneShown && pack == scenePack && (plate == scenePlate || (plate == 11 && scenePlate == 13)))
        return seen[n].shown = sceneShown;
    if (!live) MLOG("[wipe] pack %d plate %d enters at %llu", pack, plate, (unsigned long long)now);
    int keepPlate = harborPlate, keepPack = townPack;
    unsigned keep[] = {windNum, signSlots, windSlot, windTime};
    uint64_t keepFrame = windFrame;
    BOOL keepOffice = signOffice;
    harborPlate = plate;
    townPack = pack;
    sceneLayer = 1;
    Town *under = town;                              // 盖下来的可能是另一座城：先给它单开一份，盖完由 town_enter 接过去
    if (!under || under->city != pack) {
        if (!townWiping || townWiping->city != pack) townWiping = town_new(pack);
        townWiped = now;
        town = townWiping;
    }
    id<MTLTexture> out = scene_render();
    town = under;
    sceneLayer = 0;
    harborPlate = keepPlate;
    townPack = keepPack;
    windNum = keep[0], signSlots = keep[1];
    windSlot = keep[2], windTime = keep[3];
    windFrame = keepFrame;
    signOffice = keepOffice;
    // 原程序自己有一段盖上来的动画。我们换场用自己的，所以盖入的第一帧就算到了新地方
    if (out && town && town->shot[now % WEATHER_SLOTS].frame == now) {
        TownShot *s = &town->shot[now % WEATHER_SLOTS];
        s->picture = out; s->place = plate;
    }
    return seen[n].shown = out;
}
int town_half(void);
static id<MTLTexture> lisbon_background(id<MTLTexture> src, const tex_t *tt) {
    if (src.width != LISBON_W || src.height != LISBON_H ||
        src.pixelFormat != MTLPixelFormatRGBA8Unorm)
        return nil;
    static uint64_t sceneFrame = UINT64_MAX;
    uint64_t now = atomic_load(&g_cur_frame);
    if (sceneFrame == now) {
        id<MTLTexture> over = wipe_background(tt->serial, now);
        return over && town_shot() ? town_clear() : over;
    }
    sceneFrame = now;
    sceneShown = nil;
    town_tick(now);
    if (atomic_load(&lbStay) == 1 || atomic_load(&lbGlass) || !lisbon_matches(tt->serial, now)) return nil;
    town_enter(townPack, now);
    LBPlaza square;                                          // 整页盖着、或者满屏是广场的时候谁也看不见街景，沿用上一张，街上的人原地等着
    const BOOL unseen = town_hidden() || (atomic_load(&plazaUp) + 8 >= now && lb_plaza(&square));
    static int seenAt, seenIn;
    const int at = townPack * 16 + harborPlate;
    // “老电脑”：隔一格一算，歇的那格沿用上一张，人和风照样往前走一格（sceneLag）
    static uint64_t drawnAt; const BOOL half = !unseen && now == drawnAt + 1 && seenAt == at && seenIn == town->born && sceneSeen && town_half();
    if (half) { sceneShown = sceneSeen; startWind(windSlot, (windTime + 1) % ROUTE_FRAMES, now); sceneLag++; }
    else { sceneShown = unseen && seenAt == at && seenIn == town->born && sceneSeen ? sceneSeen : scene_render(); drawnAt = now; sceneLag = 0; }
    sceneSeen = sceneShown, seenAt = at, seenIn = town->born;
    static int gone; gone = sceneShown ? 0 : gone + 1;       // 该我们画的街景没画出来，玩家看到的是原版底图。刚进城装图那一两格不算
    if (gone == 6) MLOG("[RED] 街景退回原版底图：%d 号城 %d", townPack, harborPlate);
    scenePlate = harborPlate;
    scenePack = townPack;
    if (sceneShown && town->air > 0) town->shot[now % WEATHER_SLOTS] = (TownShot){.frame = now, .picture = sceneShown, .place = harborPlate};
    if (town_shot()) return town_clear();
    return sceneShown;
}
// 里斯本三景的人：铺底图，按排班表把在场的人一个个画上去（lisbon.metal）。底图和人都交给显卡，这里只排名单
static id<MTLRenderPipelineState> stagePlate, stageFolk;
static BOOL stagePipes(void) {
    static BOOL tried;
    if (tried) return stageFolk != nil;
    tried = YES;
    NSError *e = nil;
    id<MTLLibrary> lib = town_lib("lisbon", &e);
    MTLRenderPipelineDescriptor *d = [MTLRenderPipelineDescriptor new];
    MTLRenderPipelineColorAttachmentDescriptor *c = d.colorAttachments[0];
    c.pixelFormat = MTLPixelFormatRGBA8Unorm;
    d.vertexFunction = [lib newFunctionWithName:@"plateV"]; d.fragmentFunction = [lib newFunctionWithName:@"plateF"];
    stagePlate = lib ? [g_dev newRenderPipelineStateWithDescriptor:d error:&e] : nil;
    c.blendingEnabled = YES;
    c.sourceRGBBlendFactor = c.sourceAlphaBlendFactor = MTLBlendFactorOne;
    c.destinationRGBBlendFactor = c.destinationAlphaBlendFactor = MTLBlendFactorOneMinusSourceAlpha;
    d.vertexFunction = [lib newFunctionWithName:@"lisbonV"]; d.fragmentFunction = [lib newFunctionWithName:@"lisbonF"];
    stageFolk = stagePlate ? [g_dev newRenderPipelineStateWithDescriptor:d error:&e] : nil;
    if (!stageFolk) MLOG("[lisbon] %s", e.description.UTF8String);
    return stageFolk != nil;
}
static BOOL stageOpen(Town *town, int port) {
    static const char *const name[TOWN_STAGE] = {"street", "quay", "fort"};
    if (town->stageOpen[port]) return town->stageOpen[port] > 0;
    town->stageOpen[port] = -1;
    char path[64];
    snprintf(path, sizeof path, "../../towns/host/%s.pack", name[port]);
    LisbonScene *s = &town->stage[port];
    if (!town->walkers) town_keep(town, town->walkers = pack_texture(g_dev, "../../towns/ports/crowd/lisbon.pack"));
    if (!town->walkers || !stagePipes() || !lisbon_open(s, g_dev, path)) { MLOG("[lisbon] missing %s", path); return NO; }
    if (!s->plate) s->plate = port == 2 ? town->fortPlate : town->quayBase;       // 码头、城堡的底图和天气用的是同一张
    MTLTextureDescriptor *d = [MTLTextureDescriptor texture2DDescriptorWithPixelFormat:MTLPixelFormatRGBA8Unorm width:LISBON_W height:LISBON_H mipmapped:NO];
    d.storageMode = MTLStorageModePrivate;
    d.usage = MTLTextureUsageRenderTarget | MTLTextureUsageShaderRead;
    town_keep(town, town->stageArt[port] = [g_dev newTextureWithDescriptor:d]);
    town_keep(town, s->steps); town_keep(town, s->cover); if (port == 0) town_keep(town, s->plate);
    town->stageOpen[port] = 1;
    return YES;
}
static id<MTLTexture> scene_render(void) {
    if(townPack)return north_scene();
    static uint64_t call_count;
    static unsigned clocks[TOWN_STAGE];
    int port = harborPlate == 13 ? 2 : harborPlate == 11;
    if (!open_weather() || !stageOpen(town, port)) return nil;
    market_open(town);
    passOpen(town);
    LisbonScene *s = &town->stage[port];
    unsigned slot = call_count % AIR_SLOTS, cursor = (clocks[port] + sceneLag) % s->head.frames;
    @autoreleasepool {
        uint32_t who[LISBON_CROWD];
        unsigned count = lisbon_cast(s, cursor, who);
        MTLRenderPassDescriptor *d = [MTLRenderPassDescriptor renderPassDescriptor];
        d.colorAttachments[0].texture = town->stageArt[port];
        d.colorAttachments[0].loadAction = MTLLoadActionDontCare;
        d.colorAttachments[0].storeAction = MTLStoreActionStore;
        id<MTLCommandBuffer> cmd = [weatherQueue commandBuffer];
        id<MTLRenderCommandEncoder> e = [cmd renderCommandEncoderWithDescriptor:d];
        [e setRenderPipelineState:stagePlate];
        [e setFragmentTexture:s->plate atIndex:0];
        [e drawPrimitives:MTLPrimitiveTypeTriangle vertexStart:0 vertexCount:3];
        if (count) {
            [e setRenderPipelineState:stageFolk];
            [e setVertexBuffer:s->steps offset:0 atIndex:0];
            [e setVertexBytes:who length:sizeof who atIndex:1];
            [e setVertexTexture:town->walkers atIndex:0];
            [e setFragmentBytes:&s->head.haze length:2 * sizeof(float) atIndex:0];
            [e setFragmentTexture:town->walkers atIndex:0];
            [e setFragmentTexture:s->cover atIndex:1];
            [e drawPrimitives:MTLPrimitiveTypeTriangleStrip vertexStart:0 vertexCount:4 instanceCount:count];
        }
        [e endEncoding];
        air_commit(cmd, "lisbon");
    }
    id<MTLTexture> active = weather(town->stageArt[port], slot, cursor);       // 同一条队列，排在上面那一笔后面
    call_count++;
    clocks[port] = cursor + 1 == s->head.frames ? 0 : cursor + 1;
    return active ?: town->stageArt[port];
}
