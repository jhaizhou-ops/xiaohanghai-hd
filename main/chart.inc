// Project codes are decimal menu indices, never game save IDs.
-(void)selectStandard:(NSInteger)code {
 if(!sea || code<0 || code>=34)return;
 unsigned next=Chart::slot[code];
 editingRig=0;sea->sisterRig=false;
 sea->caravel=next;sea->secure15=false;
 sea->shot=3;
 sea->identity=Chart::mark(next);
 sea->helm=sea->spin=sea->runup=sea->inspect=sea->showLines=sea->cut=false;
 sea->displayWind=sea->showLoad=false;
 sea->turn46=sea->manualWheel46=false;sea->signalTime46=0;
 sea->count=0;
 sea->yaw=-.38f;sea->wind=-1.19f;sea->customWind=true;
 sea->rowMode=0;sea->throttle=1.f;
 sea->mixed=true;sea->fleetFrame=0;
 sea->rig=state=0;
 if((code==15 && getenv("ROYAL15")) || (code==14 && getenv("ESCORT14"))){
    sea->secure15=false;sea->shot=23;sea->yaw=-.34f;sea->wind=-1.24f;
 }
 if(Yard::enabled(next)&&getenv("DECK_GUN_VIEW")){
   sea->shot=28;sea->wind=-1.36f;sea->yaw=-.72f;
 }
 if(Yard::iberian(next)&&getenv("IBERIA")){
   sea->shot=23;sea->wind=-1.2f;sea->yaw=-.34f;sea->secure15=false;
 }
 time=0;frame=0;
 NSString *mode=code==11?(sea->alternate?@"  ·  双纵帆":@"  ·  前横后纵"):@"";
 self.window.title=[NSString stringWithFormat:@"远航   /   %s%@    ·    船册选船   ⇧ ← → 切换   W 海况   S 转舵   M 编队   T 配载",Chart::label[code],mode];
 self.window.subtitle=code==11?@"按 J 切换双纵帆与标准帆装":Chart::oared(next)?sea->galleyTitle():@"Q 半速   E 巡航   X 停泊   B 换风   Y 型线   Tab 剖舱";
 if((code==15 && getenv("ROYAL15")) || (code==14 && getenv("ESCORT14")))
    self.window.subtitle=@"U 细节　J 收炮 / 开门　G 整船　A 环视　K 甲板　W 海况";
 if(next==7){
   if(getenv("FUCHUAN")){sea->shot=24;sea->wind=-1.1f;sea->yaw=-.36f;}
   self.window.subtitle=@"28 中国帆船　⇧V 帆竹 / 船眼 / 船楼 / 低机位 / 全船　A 环视　W 海况";
 }
 if(next>=7&&next<=9 && (next!=7||getenv("JUNK_FLEET"))){
   if(getenv("JUNK_FLEET")){
     sea->shot=30;sea->wind=-.57f;sea->yaw=-.16f;
   }
   self.window.subtitle=@"⇧V 同距全船及细节　⇧← → 换船　⇧U 升降舵　V 换风向";
 }
 if(next>=7&&next<=9){
   sea->secure15=false;
   if(getenv("EAST_PORT_VIEW")){
      sea->shot=36;sea->yaw=-.19f;sea->wind=-.84f;
   }
   self.window.subtitle=@"⇧J 炮位近景　J 收放　⇧P 炮台　P 首尾装备　G 炮型　⇧V 船型对照";
 }
 if(Yard::enabled(next))[self showFit:@"帆装菜单"];
 if(getenv("ARMOR_VIEW") && Plating::forged(next)){
    if(next==0 && getenv("PLATE"))sea->armorOverride=clamp(atoi(getenv("PLATE")),0,2);
    sea->shot=getenv("FORGED_PLATE")?41:40;sea->wind=-.87f;sea->yaw=sea->shot==41?.36f:-.18f;sea->secure15=false;
    if(sea->ironTrial){sea->yaw=.04f;sea->wind=-.24f;}
    self.window.subtitle=code==11?@"J 备用帆装　⇧J 炮门　H 装甲　⇧H 机位　⇧B 灰模":Chart::oared(next)?@"J 桨帆模式　⇧J 炮门　H 装甲　⇧H 机位　⇧B 灰模":sea->ironTrial?@"转向实航　H 全舷装甲　⇧H 机位　J 炮门　⇧B 灰模　R 重播":code==15?@"H 装甲　⇧H 机位　⇧B 灰模与材质　J 收放炮":@"H 装甲　⇧H 机位　J 收放炮　⇧P 炮台数量　⇧B 灰模";
 }
}
#if !TARGET_OS_IPHONE                                     // Mac 的菜单栏
-(void)pickShip:(NSMenuItem*)item {[self selectStandard:item.tag];}
-(void)buildChart {
 NSMenu* bar=[NSMenu new];
 NSMenuItem* app=[bar addItemWithTitle:@"远航" action:NULL keyEquivalent:@""];
 app.submenu=[[NSMenu alloc]initWithTitle:@"远航"];
 [app.submenu addItemWithTitle:@"退出试航" action:@selector(terminate:) keyEquivalent:@"q"];
 NSMenuItem* registry=[bar addItemWithTitle:@"船册" action:NULL keyEquivalent:@""];
 NSMenu* chart=[[NSMenu alloc]initWithTitle:@"船册"];registry.submenu=chart;
 NSArray* names=@[@"伊比利亚与盖伦",@"中国海船",@"地中海桨帆",@"日本船",@"印度洋",@"北方货运",@"双桅与轻舰",@"主力舰",@"远洋帆装"];
 NSArray* groups=@[@[@1,@2,@3,@4,@5,@6],@[@27,@28,@29],@[@20,@21,@22,@23],@[@30,@31,@32,@33],@[@24,@25,@26],@[@0,@7,@8],@[@9,@10,@11,@12,@13],@[@14,@15],@[@16,@17,@18,@19]];
 for(int i=0;i<groups.count;i++){
   NSMenuItem* family=[chart addItemWithTitle:names[i] action:NULL keyEquivalent:@""];
   NSMenu* list=[[NSMenu alloc]initWithTitle:names[i]];family.submenu=list;
   for(NSNumber* n in groups[i]){
     int code=n.intValue;
     NSMenuItem* it=[list addItemWithTitle:[NSString stringWithUTF8String:Chart::label[code]] action:@selector(pickShip:) keyEquivalent:@""];
     it.target=self;it.tag=code;
   }
 }
 [chart addItem:[NSMenuItem separatorItem]];
 [chart addItemWithTitle:@"按住 Shift 配合左右方向键，按目录号切换" action:NULL keyEquivalent:@""];
 [self addRigMenu:bar];
 NSApp.mainMenu=bar;
}
#endif
