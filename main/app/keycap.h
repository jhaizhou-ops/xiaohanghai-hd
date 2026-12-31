// 句子里提到键：键名写在 ⟦ ⟧ 里，画成键帽，⟦Z C⟧ 是挨着的两枚。直接写字母不行，行书的 Z、C 看着像 2、0。
// 这里只管把地方空出来、说清每枚在哪；键帽长什么样，各画各的：kit.h 的 cap、赌场的小签、单挑的牌。触屏的句子里不许有键名（交接/交互.md）
#pragma once
#import <Foundation/Foundation.h>
#import <CoreText/CoreText.h>
static inline BOOL key_in(NSString *s){return [s containsString:@"⟦"];}
static void keyRoomFree(void *p){CFRelease(p);}
static CGFloat keyRoomNone(void *p){(void)p;return 0;}
static CGFloat keyRoomWide(void *p){double w=0;CFNumberGetValue((CFNumberRef)p,kCFNumberDoubleType,&w);return w;}
static inline NSAttributedString *key_line(NSString *s,NSDictionary *plain,CGFloat (^wide)(NSString *k)){      // wide：这枚键帽连两边的空一共多宽
    NSMutableAttributedString *a=[[NSMutableAttributedString alloc]init];BOOL key=NO;
    for(NSString *bit in [s componentsSeparatedByCharactersInSet:[NSCharacterSet characterSetWithCharactersInString:@"⟦⟧"]]){
        if(!key)[a appendAttributedString:[[NSAttributedString alloc]initWithString:bit attributes:plain]];
        else for(NSString *k in [bit componentsSeparatedByString:@" "]){if(!k.length)continue;
            double w=wide(k);CTRunDelegateCallbacks c={kCTRunDelegateVersion1,keyRoomFree,keyRoomNone,keyRoomNone,keyRoomWide};CTRunDelegateRef d=CTRunDelegateCreate(&c,(void*)CFNumberCreate(NULL,kCFNumberDoubleType,&w));
            NSMutableDictionary *q=[plain mutableCopy];q[(__bridge id)kCTRunDelegateAttributeName]=(__bridge id)d;q[@"键"]=k;CFRelease(d);[a appendAttributedString:[[NSAttributedString alloc]initWithString:@"\uFFFC" attributes:q]];}
        key=!key;}
    return a;
}
static inline void key_each(CTLineRef l,void (^at)(NSString *k,CGFloat x)){      // x：这枚的正中，从行首量起
    for(id r in (__bridge NSArray*)CTLineGetGlyphRuns(l)){CTRunRef u=(__bridge CTRunRef)r;NSString *k=((__bridge NSDictionary*)CTRunGetAttributes(u))[@"键"];
        if(k)at(k,CTLineGetOffsetForStringIndex(l,CTRunGetStringRange(u).location,NULL)+CTRunGetTypographicBounds(u,CFRangeMake(0,0),NULL,NULL,NULL)/2);}
}
