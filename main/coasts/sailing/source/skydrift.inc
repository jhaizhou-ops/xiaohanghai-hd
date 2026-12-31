// ---------- 天自己变（作者 2026-12-27）----------
// 规矩在 skydrift.h。只换天色和浪，风、船速、遇敌都不看它。风暴由 watch.inc 照原程序的回条换，在的时候这里不动，过去了它自己换回来
static SkyDrift skies;
-(BOOL)skyMay {                                            // 这会儿变不变得。要打仗、有人说话、开着页、手正划着、停着船、天正亮起来暗下去，都等一等
    if(titled||townTask||leaping||frozen||engaged.load()||duty.sky>=0||duty.up||hand.kind||!hud||hud->told||hud->chart||hud->menu||hud->vista||hud->room||hud->deed||hud->building||hud->ranked)return NO;
    auto &s=*sea;if(s.nav.berthed||s.home.busy()||s.handVeil||s.handSpin||s.stormHeld||s.opening97>=0||s.hunt97||s.engaged97||s.foe104.sworn||s.siege104of.on)return NO;
    const float day=s.dayLength,h=s.displayHour;auto dim=[](float h){return fabsf(remainderf(h-6.6f,24))<1.5f||fabsf(remainderf(h-17.4f,24))<1.5f;};
    if(day>0)for(int i=0;i<5;i++)if(dim(h+i*.25f*Sea::DriftSecs*24/day))return NO;      // 从头变到尾都不碰早晚；时辰停着的不管
    return YES;
}
-(void)skyTurn {                                           // 值班的表顺手问一次
    static const bool off=(getenv("TOWN_TEST")||getenv("WORLD_TEST"))&&!getenv("SKY_SEED");if(off||!sea)return;std::lock_guard<std::recursive_mutex> lock(sceneGate);if(!sea)return;
    static bool moored;if(sea->nav.berthed&&!moored)skies.trip();moored=sea->nav.berthed;      // 靠上港，上一趟就完了；靠着的时候划的，算下一趟的。上岸探索、寻宝不算进港。直接进城的在 goAshore 里放
    const double now=CACurrentMediaTime(),was=skies.at;const int k=weather,to=skies.ask(sea->nav.time/90,now,k,[self skyMay]);
    if(to>=0){sea->driftSky(k,to);weather=to;fprintf(stderr,"SKY day %.2f: %d to %d after %.1f s\n",sea->nav.time/90,k,to,now-was);}
}
-(void)skyAnew {skies.anew();if(weather>1)weather=int(skies.dice()%2);}      // 换了一份档：从晴或多云接着
