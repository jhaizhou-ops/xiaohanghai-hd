// Preview only. The port host owns game money, unlocks and dates.
-(unsigned)rigSeat {
 return sea&&sea->sisterRig&&editingRig<=sea->count?editingRig:0;
}
-(void)showFit:(NSString*)note {
 if(!sea||!Yard::enabled(sea->caravel))return;
 unsigned h=sea->caravel,b=sea->locker.get(h,[self rigSeat]);
 auto title=[](int f)->NSString*{
   switch(f){case 1:return @"纵";case 3:return @"横";case 5:return @"纵上";case 7:return @"横上";case 11:return @"横支";default:return @"横上支";}
 };
 NSString *bow=b&0x100000?@"撞角":(b&Yard::bow)==0x41000?@"艏帆炮":b&0x1000?@"艏帆":b&0x40000?@"艏炮":@"艏空";
 NSString *stern=(b&Yard::stern)==Yard::stern?@"艉帆炮":b&0x2000?@"艉帆":b&0x80000?@"艉炮":@"艉空";
 if(sea->sisterRig&&sea->count)note=[NSString stringWithFormat:@"第 %u 艘 · %@",[self rigSeat]+1,note];
 self.window.subtitle=[NSString stringWithFormat:@"%@　%@  %@  %@　%@ · %@　%@　⌘7 艏炮　⌘8 艉炮",note,title(b&15),title(b>>4&15),title(b>>8&15),bow,stern,(@[@"无首像",h==0?@"王冠":h==5?@"卷首":h==29?@"海燕":@"金鹰",@"罗盘"])[b>>21]];
}
-(void)setRigValue:(unsigned)b label:(NSString*)note {
 if(!sea||sea->duel||!Yard::legal(sea->caravel,b))return;
 auto &now=sea->locker.item[[self rigSeat]][Yard::key(sea->caravel)];
 if(now!=b){previousRig[[self rigSeat]][Yard::key(sea->caravel)]=now;now=b;sea->haveShadows62=false;}
 [self showFit:note];
}
-(void)cycleEnds {
 auto h=sea->caravel,b=sea->locker.get(h,[self rigSeat]);
 int seq[]={0,1,2,3,4,6};
 int i=0;while(i<6&&seq[i]!=Yard::guns(b))i++;
 [self setRigValue:Yard::ends(b,seq[(i+1)%6]) label:@"首尾武备"];
}
#if !TARGET_OS_IPHONE                                     // Mac 的菜单栏
-(void)editRig:(NSMenuItem*)sender {
 if(!sea||sea->duel||!Yard::enabled(sea->caravel))return;
 int k=int(sender.tag);unsigned h=sea->caravel,b=sea->locker.get(h,[self rigSeat]);
 if(k==80){
   sea->sisterRig=!(sea->sisterRig&&sea->count);editingRig=0;
   sea->count=sea->sisterRig?2:0;sea->shot=sea->sisterRig?3:23;
   sea->practice=sea->turn46=sea->showLines=sea->cut=sea->closeRanks=false;
   sea->fleetFrame=0;time=0;frame=0;sea->haveShadows62=false;
   [self showFit:sea->sisterRig?@"同型编队":@"单船"];return;
 }
 if(k>=81&&k<=83){
   if(sea->sisterRig&&k-81<=sea->count)editingRig=k-81;
   [self showFit:@"正在改装"];return;
 }
 if(k<5)b=Yard::preset(h,k);
 else if(k==6||k==7){
   unsigned socket=k==6?Yard::bow:Yard::stern,bit=k==6?0x40000u:0x80000u;
   b=(b&~socket)|((b&bit)?0u:bit);
 }
 else if(k>=10&&k<40){
   int j=k/10-1;
   b=(b&~(15u<<(j*4)))|(Yard::choices[k%10]<<(j*4));
 }else if(k>=40&&k<=43)b=(b&~Yard::bow)|(unsigned[]){0,0x1000,0x40000,0x100000}[k-40];
 else if(k>=50&&k<=52)b=(b&~Yard::stern)|(unsigned[]){0,0x2000,0x80000}[k-50];
 else if(k==70)b=previousRig[[self rigSeat]][Yard::key(h)];
 else if(k==71||k==72){
   NSString *path=[NSString stringWithFormat:@"试航装配-%u.txt",Yard::code(h)];
   if([self rigSeat])path=[path stringByAppendingFormat:@".%u",[self rigSeat]+1];
   if(k==71){
     NSString *s=[NSString stringWithFormat:@"%06X",b];
     [self showFit:[s writeToFile:path atomically:YES encoding:NSUTF8StringEncoding error:nil]?@"已记住":@"写入失败"];return;
   }
   NSString *s=[NSString stringWithContentsOfFile:path encoding:NSUTF8StringEncoding error:nil];
   if(!s||!Yard::parse(h,s.UTF8String,b)){[self showFit:@"存单无效或未保存"];return;}
 }
 [self setRigValue:b label:sender.title];
}
-(BOOL)validateMenuItem:(NSMenuItem*)it {
 if(it.action!=@selector(editRig:))return YES;
 if(!sea||sea->duel||!Yard::enabled(sea->caravel))return NO;
 auto h=sea->caravel,b=sea->locker.get(h,[self rigSeat]);
 int k=int(it.tag);
 if(k>=81){
   it.state=(k-81==[self rigSeat])?NSControlStateValueOn:NSControlStateValueOff;
   return sea->sisterRig&&k-81<=sea->count;
 }
 if(k==80){it.state=sea->sisterRig&&sea->count?NSControlStateValueOn:NSControlStateValueOff;return YES;}
 if(k==51&&Yard::medium(h))return NO;
 if(k==70)return previousRig[[self rigSeat]][Yard::key(h)]!=0;
 bool on=false;
 if(k<5)on=b==Yard::preset(h,k);
 else if(k==6||k==7)on=b&(k==6?0x40000u:0x80000u);
 else if(k<40)on=Yard::mast(b,k/10-1)==Yard::choices[k%10];
 else if(k<50)on=(b&Yard::bow)==(unsigned[]){0,0x1000,0x40000,0x100000}[k-40];
 else if(k<60)on=(b&Yard::stern)==(unsigned[]){0,0x2000,0x80000}[k-50];
 it.state=on?NSControlStateValueOn:NSControlStateValueOff;
 return YES;
}
-(void)addRigMenu:(NSMenu*)bar {
 NSMenuItem *top=[bar addItemWithTitle:@"帆装" action:NULL keyEquivalent:@""];
 NSMenu *menu=[[NSMenu alloc]initWithTitle:@"帆装"];top.submenu=menu;
 auto list=[&](NSMenu *where,int base,NSArray* values){
   for(int i=0;i<values.count;i++){
     NSString* key=base?@"":[NSString stringWithFormat:@"%d",i+1];
     NSMenuItem* item=[where addItemWithTitle:values[i] action:@selector(editRig:) keyEquivalent:key];
     item.target=self;item.tag=base+i;
   }
 };
 list(menu,0,@[@"原厂装配",@"简帆",@"全纵帆",@"首尾炮",@"全横帆加装"]);
 [menu addItem:[NSMenuItem separatorItem]];
 NSArray *sails=@[@"纵帆",@"方帆",@"纵帆＋上桅帆",@"方帆＋上桅帆",@"方帆＋支索帆",@"方帆＋上桅帆＋支索帆"];
 NSArray *opts=@[sails,sails,sails,@[@"空置",@"艏帆",@"艏炮",@"撞角"],@[@"空置",@"艉帆（限大型）",@"艉炮"]];
 NSArray *names=@[@"前桅",@"主桅",@"后桅",@"船首",@"船尾"]; 
 for(int i=0;i<5;i++){
   NSMenuItem* sub=[menu addItemWithTitle:names[i] action:NULL keyEquivalent:@""];
   sub.submenu=[[NSMenu alloc]initWithTitle:names[i]];list(sub.submenu,(i+1)*10,opts[i]);
 }
 [menu addItem:[NSMenuItem separatorItem]];
 for(int i=0;i<2;i++){
   NSMenuItem *it=[menu addItemWithTitle:i?@"艉炮 · 甲板装卸":@"艏炮 · 甲板装卸" action:@selector(editRig:) keyEquivalent:i?@"8":@"7"];
   it.tag=6+i;it.target=self;
 }
 [menu addItem:[NSMenuItem separatorItem]];
 list(menu,70,@[@"撤回或重做上次换装",@"记住这艘船的装配",@"读取这艘船的装配"]);
 [menu addItem:[NSMenuItem separatorItem]];
 list(menu,80,@[@"同型三舰对照",@"改装第一艘 · 旗舰",@"改装第二艘",@"改装第三艘"]);
}
#endif
