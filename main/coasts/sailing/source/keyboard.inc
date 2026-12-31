  if([str isEqualToString:@"m"]||[str isEqualToString:@"M"]){[self foldMap];return;}
  if(hud && hud->chart){
      if([str.lowercaseString isEqualToString:@"t"]&&[self logReady]){[self toggleMap];[self openPage:14];return;}      // 各家的地盘和舰队
      if([str.lowercaseString isEqualToString:@"f"]){if(!ev.isARepeat)[hud fold:!hud->slim];return;}      // 右边那张纸收起、放出
      if(hud->slim&&(ev.keyCode==36||ev.keyCode==76||[@[@"b",@"y"] containsObject:str.lowercaseString])){[hud unfold];hud.needsDisplay=YES;return;}      // 纸收着时按确定：先放出来看，不直接办
      if([str isEqualToString:@"g"]){[hud turn:hud->area!=7?7:hud->lastArea!=7?hud->lastArea:0];return;}if([@[@"q",@"e"] containsObject:str.lowercaseString]){[hud turn:sv_seaNext(hud->area,[str.lowercaseString isEqualToString:@"q"]?-1:1)];return;}      // 换海域，次序同城里那张势力图
      if(ev.keyCode==24||ev.keyCode==27){[hud grow:ev.keyCode==24?1.25:.8];return;}      // = 放大，- 缩小
      if([str.lowercaseString isEqualToString:@"c"]){[hud nextSail];return;}      // 一支支看图上的舰队
      if(hud->sail&&(ev.keyCode==36||ev.keyCode==76||[str.lowercaseString isEqualToString:@"y"]))return;      // 正看着一支舰队，纸上没有起航那颗钮
      if([str.lowercaseString isEqualToString:@"y"]&&[self leaps]){if(!ev.isARepeat&&!hud->leapDry)[self leapPick];return;}
      const BOOL enter=ev.keyCode==36||ev.keyCode==76;if((hud->asea||hud->leapDry)&&(enter||[str.lowercaseString isEqualToString:@"b"])){if(ev.isARepeat)return;if(enter&&hud->asea&&[self leaps]){if(!sea->nav.crewGate)[self rove:hud->seaAt mark:-1];}else [self pinHere];return;}      // 点的是图上一处：确定键就是立方位标；瞬间移动开着，海上那处照旧是自己开过去
      if(ev.keyCode==36||ev.keyCode==76){[self book:hud->links[hud->selected]];return;}
      if([str.lowercaseString isEqualToString:@"b"]){const int to=hud->links[hud->selected];if(!hud->sail&&!hud->asea&&to<97&&(to!=sea->nav.last||!sea->nav.berthed)&&!ev.isARepeat)[self book:to hand:YES];return;}      // 只立方位标，自己掌舵。只有正停在那座港里才不理，离了港，刚离开的那座也立得（条件同纸上那颗钮）
      const Screen on=[hud screen];const int page=sv_rows(&on),by=ev.keyCode==123?-page:ev.keyCode==124?page:ev.keyCode==126?-1:ev.keyCode==125?1:0;if(by)[hud step:by];return;
  }
  if([str.lowercaseString isEqualToString:@"j"]){if(!ev.isARepeat&&![self raidIt])[self encounter];return;}
  if([str.lowercaseString isEqualToString:@"l"]){if(!ev.isARepeat)[self openPage:8];return;}
  if([str.lowercaseString isEqualToString:@"o"]&&hud->slow){if(!ev.isARepeat){display_fine_set(LOOK_OLD);fprintf(stderr,"[画质] 玩家点了换上老电脑\n");}return;}
  if([str.lowercaseString isEqualToString:@"k"]){if(!ev.isARepeat&&hud->probe)[self search];return;}      // 探索：够得着岸就一直认，旁边有没有船队、有没有港都一样
  if([str.lowercaseString isEqualToString:@"r"]){if(!ev.isARepeat&&sea->nav.foes>0&&sea->foe104.id>=0)[self openPage:15];return;}      // 望远镜：细看眼前那支船队
  if([str.lowercaseString isEqualToString:@"y"]&&[self leaps]){if(!ev.isARepeat)[self leapPick];return;}      // 纸条上的「瞬间移动」
  if([str.lowercaseString isEqualToString:@"u"]){if(!ev.isARepeat)[self openPage:10];return;}      // 甲板
  if([str.lowercaseString isEqualToString:@"i"]){if(!ev.isARepeat)[self openPage:13];return;}      // 眼下的事
  if([str.lowercaseString isEqualToString:@"b"]&&!sea->surge.preset){if(!ev.isARepeat&&hud->dues)[self openPage:24];return;}      // 还没办完的事
  if([str.lowercaseString isEqualToString:@"h"]){hud->plate=!hud->plate;hud.needsDisplay=YES;return;}
  if([@[@"q",@"e",@"t"] containsObject:str.lowercaseString]){      // 同海战：T 换自动、手动，Q、E 拨帆，一下 4/256 圈（原版的 L、R）
      if(sea->nav.berthed)return;if([str.lowercaseString isEqualToString:@"t"]){if(!ev.isARepeat)[self trimFlip];return;}
      if(sea->trim120.live)[self trimBy:[str.lowercaseString isEqualToString:@"q"]?4:-4];else if(!sea->trim120.hand)[hud say:[NSString stringWithFormat:@"帆归水手管　按 %s 自己调",hand_word(ACT_TRIM)] at:CGPointMake(self.sheet.width/2,self.sheet.height*.36) mark:0 of:0];
      return;
  }
  if(hud&&hud->held&&[str.lowercaseString isEqualToString:@"v"]){if(!ev.isARepeat)[self shiftGear];return;}      // 停着也能换档：只换，不接着走（内测 某位玩家）
  if(frozen){halted=frozen=NO;last=0;}
  if((ev.keyCode==123||ev.keyCode==124)&&[self roveDoor:ev.keyCode==123?-1:1])return;
  if((ev.keyCode==36||ev.keyCode==76||[str.lowercaseString isEqualToString:@"p"])&&!ev.isARepeat&&[self enterDoor])return;
  if(ev.keyCode==36||ev.keyCode==76){if(!sea->nav.berthed&&sea->nav.door>=0){if(!ev.isARepeat)[self comeIn];}else [self enter];return;}
  auto &pilot=sea->nav;
  if(sea->surge.preset && [str.lowercaseString isEqualToString:@"b"]){
      if(!ev.isARepeat){sea->surge.cycle();[self refreshRoute];}
      return;
  }
  if([str.lowercaseString isEqualToString:@"c"]){
      passage::FollowCamera::roam=!passage::FollowCamera::roam;if(!worldTest)option_set(OPTION_VIEW_FREE,passage::FollowCamera::roam);pilot.cameraRig.touch(pilot.view);pilot.cameraRig.peek=0;[hud say:pilot.cameraRig.roam?@"自由视角　拖动转头":@"跟随视角　镜头跟在船后" at:CGPointMake(self.sheet.width/2,self.sheet.height*.36) mark:0 of:0];
      [self refreshRoute];return;
  }
  if(pilot.berthed){if([str.lowercaseString isEqualToString:@"p"]&&!ev.isARepeat){if(pilot.last<RULES_PORTS)[self visitTown];else [self openDeed];}return;}
  if(ev.keyCode==123||ev.keyCode==124){const int way=ev.keyCode==123?-1:1;if(turnKey.way!=way){if(!ev.isARepeat)pilot.steer(way*.0873);turnKey={way,CACurrentMediaTime()};}return;}      // 点一下 5 度；按着不放由 turnHeld 每帧匀着加，不看系统的连发
  if(ev.keyCode==126&&pilot.moored){[self moorFlip];return;}
  if(ev.keyCode==125||ev.keyCode==126){pilot.manual();pilot.sail=clamp(pilot.sail+(ev.keyCode==125?-.25:.25),0.,1.);return;}
  if([str.lowercaseString isEqualToString:@"n"]){if(pilot.landmark>=0&&!pilot.riding()&&!pilot.swing){[self bookSpot:pilot.landmark];return;}if(!pilot.resume())pilot.notice="还没有航线 · 先在海图上选一个港";return;}
  if([str isEqualToString:@"x"]||[str isEqualToString:@"z"]){if(!ev.isARepeat)[self moorFlip];return;}      // 海战里打着时也是这两个键；停着时 X 是换先打谁，Z 照旧
  if([str isEqualToString:@"v"]){if(ev.isARepeat)return;if(sea->surge.start>=0)sea->surge.takeOver();[self shiftGear];return;}
  if(ev.keyCode==33||ev.keyCode==30){[self look:ev.keyCode==33?-.09:.09];return;}if(ev.keyCode==27||ev.keyCode==24){[self lensBy:ev.keyCode==27?.06:-.06];return;}      // [ ] 转头，- = 推远拉近，和海战一样
  if(![@[@"W",@"o",@".",@","] containsObject:str])return;      // Shift+W 换天气
