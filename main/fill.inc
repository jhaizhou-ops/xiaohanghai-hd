// 画面跟着窗口走：放在窗口视图的 @implementation 里，航海和海战共用。拖着改大小时先等比盖满，松手再照新比例重开贴图。
-(void)fill{
  if(STAGE_DRAGGING(self)||self.bounds.size.height<1)return;
  const simd_int2 c=Sea::canvas(self);const CGSize z=CGSizeMake(c.x,c.y);
  if(!CGSizeEqualToSize(self.drawableSize,z)){self.autoResizeDrawable=NO;self.drawableSize=z;}
  CAMetalLayer *on=(CAMetalLayer*)self.layer;if(!CGSizeEqualToSize(on.drawableSize,z))on.drawableSize=z;Sea::retouch=3;
}
#if TARGET_OS_IPHONE
-(void)layoutSubviews{[super layoutSubviews];[self fill];}
#else
-(void)setFrameSize:(NSSize)z{[super setFrameSize:z];[self fill];}
-(void)viewDidEndLiveResize{[super viewDidEndLiveResize];[self fill];}
-(void)viewDidChangeBackingProperties{[super viewDidChangeBackingProperties];[self fill];}          // 挪到另一块屏上
#endif
-(void)viewDidMoveToWindow{
  [super viewDidMoveToWindow];CAMetalLayer *on=(CAMetalLayer*)self.layer;
  on.contentsGravity=kCAGravityResizeAspectFill;on.masksToBounds=YES;[self fill];
  if(self.window)[NSNotificationCenter.defaultCenter addObserver:self selector:@selector(fill) name:DISPLAY_TURNED object:nil];else [NSNotificationCenter.defaultCenter removeObserver:self name:DISPLAY_TURNED object:nil];      // 换了画质：画布当场换大小
}
