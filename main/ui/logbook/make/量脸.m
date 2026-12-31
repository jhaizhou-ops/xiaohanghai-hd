// 量每张胸像的脸，结果进 bustface.h：clang -fobjc-arc -framework Foundation -framework Vision -framework ImageIO -framework CoreGraphics 量脸.m -o /tmp/量脸 && /tmp/量脸 main/ui/logbook/art/bust/*.webp。每行：文件 宽 高 脸心横 脸心竖 脸宽 脸高 头顶 把握
#import <Foundation/Foundation.h>
#import <Vision/Vision.h>
#import <ImageIO/ImageIO.h>
#import <CoreGraphics/CoreGraphics.h>
int main(int c,char**v){@autoreleasepool{for(int i=1;i<c;i++){@autoreleasepool{
 CGImageSourceRef s=CGImageSourceCreateWithURL((__bridge CFURLRef)[NSURL fileURLWithPath:@(v[i])],NULL);CGImageRef m=CGImageSourceCreateImageAtIndex(s,0,NULL);size_t W=CGImageGetWidth(m),H=CGImageGetHeight(m);
 CGColorSpaceRef rgb=CGColorSpaceCreateDeviceRGB();CGContextRef x=CGBitmapContextCreate(NULL,W,H,8,W*4,rgb,kCGImageAlphaPremultipliedLast);CGContextSetRGBFillColor(x,.75,.7,.62,1);CGContextFillRect(x,CGRectMake(0,0,W,H));CGContextDrawImage(x,CGRectMake(0,0,W,H),m);CGImageRef f=CGBitmapContextCreateImage(x);
 NSError *er=nil;VNDetectFaceRectanglesRequest *r=[VNDetectFaceRectanglesRequest new];[[[VNImageRequestHandler alloc]initWithCGImage:f options:@{}] performRequests:@[r] error:&er];if(er&&i<3)fprintf(stderr,"%s\n",er.description.UTF8String);VNFaceObservation *b=nil;for(VNFaceObservation *o in r.results)if(!b||o.boundingBox.size.width>b.boundingBox.size.width)b=o;
 // 头顶：头那一竖条里最高的不透明点
 unsigned char *p=CGBitmapContextGetData(x);CGContextClearRect(x,CGRectMake(0,0,W,H));CGContextDrawImage(x,CGRectMake(0,0,W,H),m);double cx=b?CGRectGetMidX(b.boundingBox):.5;int top=(int)H;for(size_t y=0;y<H&&top==(int)H;y++)for(int q=(int)((cx-.06)*W);q<(int)((cx+.06)*W);q++)if(q>=0&&q<(int)W&&p[(y*W+q)*4+3]>200){top=(int)y;break;}
 if(b)printf("%s %zu %zu %.4f %.4f %.4f %.4f %.4f %.2f\n",strrchr(v[i],'/')+1,W,H,CGRectGetMidX(b.boundingBox),1-CGRectGetMidY(b.boundingBox),b.boundingBox.size.width,b.boundingBox.size.height,(double)top/H,b.confidence);else printf("%s %zu %zu 没认出 %.4f\n",strrchr(v[i],'/')+1,W,H,(double)top/H);
}}}}
