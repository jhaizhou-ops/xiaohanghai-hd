// 平常航行的海声该多响，照这片海眼下的样子算：浪随海况和船速，风随风力，近岸有拍岸和海鸥，船身偶尔吱呀一声。怎么混在 ../sounds/murmur.h。
// 船速用左上角写的节数，不跟倍速走：开得再快，声音不急不尖。镜头升高（赶路时）水声退远、发闷，风声变大
-(void)murmur {
    static const bool tell=getenv("MURMUR_LOG");static bool open=false,busy=false;static double left=0;const double now=CACurrentMediaTime();
    const bool ashore=!sea||townTask||!townAsleep||titled;if(!ashore)left=now;
    if(ashore){if(open&&!busy&&now>left+3){open=false;core_murmur(NULL);if(tell)fprintf(stderr,"MURMUR 上岸，放掉\n");}return;}
    if(!open){if(!busy){busy=true;dispatch_async(dispatch_get_global_queue(QOS_CLASS_UTILITY,0),^{const bool ok=core_murmur("assets/afloat.pack");dispatch_async(dispatch_get_main_queue(),^{busy=false;open=true;if(tell)fprintf(stderr,"MURMUR 出海，装上\n");if(!ok)NSLog(@"[RED] 缺海声 assets/afloat.pack");});});}return;}
    if(engaged.load()||frozen||hud->told||hud->chart||hud->menu||(coreAir.up&&coreAir.hide))return;      // 打仗有自己的一套声音；整页盖着、海停着：不写了，自己淡掉
    using passage::smooth;static double shore=1e9;static unsigned beat=0;Params p;double knots,hour;int event;bool berth;
    {std::lock_guard<std::recursive_mutex> lock(sceneGate);p=sea->p;auto &n=sea->nav;knots=n.berthed||n.moored?0:n.shownKnots();hour=sea->hour;event=sea->omen104.state;berth=n.berthed;if(beat++%15==0)shore=n.sea.shore(n.pos);}
    const float loud=coreAir.loud/1000.f,tune=coreAir.tune/1000.f,all=.7f*loud*(2-min(1.f,tune/.45f));      // 平常天比音乐低九分贝上下，垫在底下；关了音乐放开一倍
    const float rough=clamp(p.rough,0.f,1.2f),air=simd_length(p.windSea.xy),blow=min(1.2f,air/30),run=float(smooth(0,13,knots)),high=p.eye*.699f/p.scale,up=clamp(log(high/45.f)/log(800/45.f),0.f,1.f);
    const bool storm=event>=2&&event<=4&&tune>.05f;         // 暴风雨有原程序的风雨声，跟音乐一个音量：它响着，这边的风让开
    const float near_=float(1-smooth(60,900,shore)),day=float(smooth(5,6.5,hour)*(1-smooth(18.5,20,hour))),water=(1-.80f*up)*(storm?.6f:1);
    auto &m=coreMurmur;
    m.bow=all*water*(.16f+.34f*run+.42f*rough);m.surf=all*water*near_*near_*(.30f+.45f*rough);m.wind=storm?0:all*(.04f+.26f*blow+.28f*blow*blow*blow)*(.7f+.6f*rough)*(1+1.1f*up);
    m.far=up;m.creak=(1-up)*(berth?.3f:.4f+.9f*rough+.3f*run);m.groan=all*(1-up)*(.16f+.20f*rough);m.gull=event>=2&&event<=4?0:all*day*(1-up)*.42f*float(1-smooth(150,1000,shore));m.beat=m.beat+1;
    if(tell&&beat%60==0)fprintf(stderr,"MURMUR 浪 %.2f 风 %.2f 节 %.1f 岸 %.0f 高 %.0f 事 %d 时 %.1f｜水 %.2f 拍岸 %.2f 风 %.2f 吱 %.2f 鸥 %.2f 远 %.2f 音效 %.2f 音乐 %.2f\n",rough,air,knots,shore,high,event,hour,m.bow,m.surf,m.wind,m.groan,m.gull,m.far,loud,tune);
}
