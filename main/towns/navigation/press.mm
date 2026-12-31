// Build the premultiplied strip. Every slot has the same
// optical centre as the native 182 x 74 focus rectangle.
#include "frame.hpp"
static Color rgb(unsigned hex, float a = 1) { return dye(hex >> 16, (hex >> 8) & 255, hex & 255, a); }
static float noise(int i, int j) {
    uint32_t u = uint32_t(i) * 73856093u + uint32_t(j) * 19349663u;
    u = (u ^ (u >> 16)) * 0x7feb352dU;
    u = (u ^ (u >> 15)) * 0x846ca68bU;
    return float(u ^ (u >> 16)) / 4294967296.f - .5f;
}
static void blend(Frame &f, int x, int y, Color c) { f.put(x, y, over(c, f.get(x, y))); }
static void line(Frame &f, float x, float y, float X, float Y, float width, Color col) {
    for (int j = floor(min(y, Y) - width); j <= ceil(max(y, Y) + width); j++)
        for (int i = floor(min(x, X) - width); i <= ceil(max(x, X) + width); i++) {
            float dx = X - x, dy = Y - y;
            float t = sat(((i + .5f - x) * dx + (j + .5f - y) * dy) / max(.0001f, dx * dx + dy * dy));
            float a = sat(width * .5f + .5f - hypot(i + .5f - x - dx * t, j + .5f - y - dy * t));
            if (a > 0)
                blend(f, i, j, col * a);
        }
}
static void roundel(Frame &f, int x, int y, float r, bool glass = false) {
    for (int j = -ceil(r + 1); j <= r + 1; j++)
        for (int i = -ceil(r + 1); i <= r + 1; i++) {
            float d = hypot(i + .5f, j + .5f);
            float t = d / r;
            if (t > 1.3)
                continue;
            float gloss = exp(-(pow(i / r + .33, 2) + pow(j / r + .37, 2)) * 6.);
            Color c = rgb(0x341c10);
            if (t < .88)
                c = (j < 0 ? rgb(0xe7bd72) : rgb(0xa87835));
            if (t < .63)
                c = glass ? rgb(0x106b76) : rgb(0x805720);
            if (t < .6)
                c.xyz += gloss * Color{.71, .62, .47, 0}.xyz;
            blend(f, x + i, y + j, c * sat(r + .45 - d));
        }
}
static void letter(Frame &f, NSString *word, float cx, float cy, float size, float spacing, int style,
                   bool hot) {
    auto cs = CGColorSpaceCreateWithName(kCGColorSpaceSRGB);
    CGContextRef ctx = CGBitmapContextCreate(f.pixels.data(), f.w, f.h, 8, f.w * 4, cs,
                                             kCGImageAlphaPremultipliedLast | kCGBitmapByteOrder32Big);
    CGColorSpaceRelease(cs);
    bool script = style == 1;
    NSFont *font = [NSFont fontWithName:script ? @"MaShanZheng-Regular" : @"LXGWWenKaiScreen" size:size];
    if (!font)
        abort();
    bool pale = style == 2 || (style == 0 && hot);
    unsigned main = pale ? (hot ? 0xffefd0 : 0xf4dfac)
                         : (hot          ? 0x832318
                            : style == 0 ? 0x352314
                                         : 0x41291c);
    for (int k = 0; k < 2; k++) {
        Color c = rgb(k ? main : pale ? 0x130d09 : 0xffefa8);
        NSColor *ink = [NSColor colorWithSRGBRed:c.x green:c.y blue:c.z alpha:k ? 1 : .88];
        NSAttributedString *s =
            [[NSAttributedString alloc] initWithString:word
                                            attributes:@{
                                                NSFontAttributeName : font,
                                                NSForegroundColorAttributeName : ink,
                                                NSKernAttributeName : @(spacing),
                                                NSStrokeWidthAttributeName : @(script ? -.6 : -1.86)
                                            }];
        CTLineRef l = CTLineCreateWithAttributedString((__bridge CFAttributedStringRef)s);
        CGRect inkBox = CTLineGetBoundsWithOptions(l, kCTLineBoundsUseGlyphPathBounds);
        if (k)
            printf("%d %s %.1f x %.1f centre %.1f %.1f\n", style, word.UTF8String, inkBox.size.width,
                   inkBox.size.height, cx, cy);
        CGContextSetTextPosition(ctx, cx - CGRectGetMidX(inkBox),
                                 f.h - cy - CGRectGetMidY(inkBox) - (k ? 0 : 1.15));
        CTLineDraw(l, ctx);
        CFRelease(l);
    }
    CGContextRelease(ctx);
}
static void save(Frame &f, const string &path) {
    FILE *out = fopen(path.c_str(), "wb");
    if (!out || fwrite(f.pixels.data(), 4, f.w * f.h, out) != size_t(f.w * f.h))
        abort();
    fclose(out);
}
#include "folio.hpp"
int main() {
    @autoreleasepool {
        for (NSString *path in
             @[ @"fonts/LXGWWenKaiScreen.ttf", @"fonts/MaShanZheng-Regular.ttf" ])
            if (!CTFontManagerRegisterFontsForURL((__bridge CFURLRef)[NSURL fileURLWithPath:path],
                                                  kCTFontManagerScopeProcess, NULL))
                abort();
        Frame side = folioSource();
        Frame kit(1254, 1254, "qa/sheet.rgba");
        Frame empty(182, 74);
        save(empty, "empty.rgba");
        NSArray *labels = @[ @"航线图", @"甲板", @"情报", @"分配水手", @"功能" ];
        Frame plus(37, 37), rack(1064, 336);
        journalKey(plus, side);
        for (int row = 0; row < 3; row++) {
            int y = 112 * row + 66;
            journalBed(rack, side, y);
            for (int slot = 0; slot < 5; slot++)
                journalButton(rack, kit, side, 127 + 201 * slot, y, slot, row, labels[slot]);
        }
        save(rack, "B.rgba");
        save(plus, "B-plus.rgba");
    }
}
