#pragma once
// Overlay uses transit-inspired lettering drawn in the same frames as the geometry.
#import <AppKit/AppKit.h>
#import <CoreText/CoreText.h>
#include <sstream>
using namespace std;
constexpr int W = 1080, H = 1350;
constexpr int tar = 0x080f15, cream = 0xfffdf4, gold = 0xffcd03, stopRed = 0xff6d59,
              goGreen = 0x6af4ba, skyBlue = 0x8ad7ff;
const string face = "HelveticaNeue-Bold", medium = "HelveticaNeue-Medium", bar = "Barlow-SemiBold",
             heavy = "Barlow-Bold";
string num(float x, int precision = 0) {
    char fmt[34];
    snprintf(fmt, 34, "%.*f", precision, x);
    return string(fmt);
}
CGColorSpaceRef space = CGColorSpaceCreateDeviceRGB();
CGContextRef ctx;
void setup(uint8_t* p) {
    ctx = CGBitmapContextCreate(p, W, H, 8, W * 4, space,
                                uint32_t(kCGImageAlphaPremultipliedLast) |
                                    uint32_t(kCGBitmapByteOrder32Big));
    CGContextTranslateCTM(ctx, 0, H);
    CGContextScaleCTM(ctx, 1, -1);
    CGContextSetShouldAntialias(ctx, true);
}
void done() {
    CGContextRelease(ctx);
    ctx = NULL;
}
void color(int c, float a = 1) {
    float r = ((c >> 16) & 255) / 255.f, g = ((c >> 8) & 255) / 255.f, b = (c & 255) / 255.f;
    CGContextSetRGBFillColor(ctx, r, g, b, a);
    CGContextSetRGBStrokeColor(ctx, r, g, b, a);
}
void rect(float x, float y, float w, float h, int col, float alpha = 1, float r = 0) {
    color(col, alpha);
    CGRect q = CGRectMake(x, y, w, h);
    if (r > 0) {
        CGPathRef path = CGPathCreateWithRoundedRect(q, r, r, NULL);
        CGContextAddPath(ctx, path);
        CGContextFillPath(ctx);
        CGPathRelease(path);
    } else
        CGContextFillRect(ctx, q);
}
void dot(float x, float y, float r, int col, float a = 1) {
    color(col, a);
    CGContextFillEllipseInRect(ctx, CGRectMake(x - r, y - r, 2 * r, 2 * r));
}
void ring(float x, float y, float r, int col, float width, float a = 1) {
    color(col, a);
    CGContextSetLineWidth(ctx, width);
    CGContextStrokeEllipseInRect(ctx, CGRectMake(x - r, y - r, 2 * r, 2 * r));
}
void line(float x, float y, float u, float v, float w, int c, float a = 1) {
    color(c, a);
    CGContextSetLineWidth(ctx, w);
    CGContextSetLineCap(ctx, kCGLineCapRound);
    CGContextBeginPath(ctx);
    CGContextMoveToPoint(ctx, x, y);
    CGContextAddLineToPoint(ctx, u, v);
    CGContextStrokePath(ctx);
}
void fade(float y0, float y1, float a0 = 1, float a1 = 0, int c = tar) {
    CGFloat r = ((c >> 16) & 255) / 255.f, g = ((c >> 8) & 255) / 255.f, b = (c & 255) / 255.f;
    CGFloat stops[] = {0, .46, .77, 1};
    CGFloat col[] = {r, g, b, a0, r, g, b, mix(a0, a1, .301f), r, g, b, mix(a0, a1, .745f),
                     r, g, b, a1};
    auto d = CGGradientCreateWithColorComponents(space, col, stops, 4);
    CGContextDrawLinearGradient(ctx, d, CGPointMake(0, y0), CGPointMake(0, y1), 0);
    CGGradientRelease(d);
}
void clip(float x, float y, float w, float h) {
    CGContextSaveGState(ctx);
    CGContextClipToRect(ctx, CGRectMake(x, y, w, h));
}
void unclip() {
    CGContextRestoreGState(ctx);
}
void text(string s, float x, float y, float size, Col col = cream, int align = 0, float maxw = 1000,
          string font = face, float spacing = -.041f, float alpha = 1) {
    static map<pair<string, int>, CTFontRef> fonts;
    auto key = make_pair(font, int(roundf(size * 5)));
    if (!fonts.count(key))
        fonts[key] = CTFontCreateWithName((__bridge CFStringRef)ns(font), key.second / 5.f, NULL);
    NSDictionary* opts = @{
        (__bridge NSString*)kCTFontAttributeName : (__bridge id)fonts[key],
        (__bridge NSString*)kCTKernAttributeName : @(size * spacing),
        (__bridge NSString*)kCTForegroundColorFromContextAttributeName : @YES
    };
    NSAttributedString* a = [[NSAttributedString alloc] initWithString:ns(s) attributes:opts];
    CTLineRef label = CTLineCreateWithAttributedString((__bridge CFAttributedStringRef)a);
    float w = CTLineGetTypographicBounds(label, NULL, NULL, NULL),
          sc = min(1.f, maxw / max(.01f, w));
    CGContextSaveGState(ctx);
    color(col, alpha);
    CGContextSetTextMatrix(ctx, CGAffineTransformIdentity);
    CGContextTranslateCTM(ctx, x - sc * w * align * .5f, y);
    CGContextScaleCTM(ctx, sc, -1);
    CGContextSetTextPosition(ctx, 0, 0);
    CTLineDraw(label, ctx);
    CGContextRestoreGState(ctx);
    CFRelease(label);
}
void tag(string name, float x, float y, float size, int c = gold, int align = 0, float w = 940) {
    text(name, x, y, size, c, align, w, heavy, .049f);
}
void taxiIcon(float x, float y, float r) {
    dot(x, y, r, gold);
    float a = r * .61f;
    rect(x - a, y - .216f * r, a * 2, r * .636f, tar, 1, .117f * r);
    rect(x - .403f * r, y - .434f * r, .806f * r, .462f * r, tar, 1, .123f * r);
    rect(x - .176f * r, y - .604f * r, .353f * r, .149f * r, tar, 1, .045f * r);
    rect(x - .30f * r, y - .336f * r, .60f * r, .20f * r, gold, 1, .044f * r);
    for (int s : {-1, 1}) {
        dot(x + .406f * r * s, y + .067f * r, .096f * r, gold);
        rect(x + .41f * r * s - .086f * r, y + .328f * r, .174f * r, .235f * r, tar, 1, r * .038f);
    }
}
void badge(string loc = "SIXTH AVENUE   /   NYC") {
    taxiIcon(78, 78, 30);
    tag(loc, 126, 91, 35, cream, 0, 617);
    tag("SIMULATION", W - 49, 90, 33, cream, 2, 263);
}
void credit(string right, float t, float duration = 30) {
    text("@DoktorMoose", 54, 1295, 34, cream, 0, 345, bar, -.007f);
    text(right, 1025, 1295, 32, cream, 2, 638, bar, .001f);
    rect(54, 1318, 972, 4, cream, .25f);
    rect(54, 1318, 972 * sat(t / duration), 4, gold, 1);
}
void mark(V p, float r, float clock, int col = gold, bool pulse = false) {
    ring(p.x, p.y, r, tar, 8.9f, .856f);
    ring(p.x, p.y, r, col, 4.671f);
    if (pulse) {
        float t = fmod(clock, 1.f);
        ring(p.x, p.y, r * (1 + .6f * t), col, 3.61f, (1 - t) * .78f);
    }
    float a = .225f * r;
    float y = p.y - r - 11;
    for (int i = 0; i < 2; i++) {
        color(i ? col : tar);
        float w = i ? 16 : 20;
        CGContextBeginPath(ctx);
        CGContextMoveToPoint(ctx, p.x, y + (i ? 0 : 4));
        CGContextAddLineToPoint(ctx, p.x - w, y - w - 5);
        CGContextAddLineToPoint(ctx, p.x + w, y - w - 5);
        CGContextClosePath(ctx);
        CGContextFillPath(ctx);
    }
}
int sig(char c) {
    return c == 'G' ? goGreen : c == 'Y' ? gold : stopRed;
}
void statusDot(float x, float y, int c, float r = 15) {
    dot(x, y, r + 6, tar, .799f);
    dot(x, y, r + 2, c, .358f);
    dot(x, y, r, c);
}
