// Комета-7: запуск на macOS. Нужны файлы main_mac.mm и game.h.
#define GL_SILENCE_DEPRECATION
#import <Cocoa/Cocoa.h>
#import <CoreText/CoreText.h>
#import <OpenGL/gl.h>
#include "game.h"

static NSString* toNS(const wchar_t* s) {
    return [[NSString alloc] initWithBytes:s length:wcslen(s) * sizeof(wchar_t) encoding:NSUTF32LittleEndianStringEncoding];
}
static CTLineRef makeLine(const wchar_t* s, CGColorRef color) {
    NSDictionary* attrs = @{(id)kCTFontAttributeName : [NSFont boldSystemFontOfSize:20],
                            (id)kCTForegroundColorAttributeName : (__bridge id)color};
    NSAttributedString* text = [[NSAttributedString alloc] initWithString:toNS(s) attributes:attrs];
    return CTLineCreateWithAttributedString((__bridge CFAttributedStringRef)text);
}
float textWidth(const wchar_t* s) {
    CGColorRef c = CGColorCreateGenericRGB(1, 1, 1, 1);
    CTLineRef line = makeLine(s, c);
    float w = (float)CTLineGetTypographicBounds(line, nullptr, nullptr, nullptr);
    CFRelease(line); CGColorRelease(c);
    return w;
}
// Рисуем строку в картинку и выводим её поверх кадра; y - базовая линия
void drawText(float x, float y, const wchar_t* s) {
    GLfloat now[4]; glGetFloatv(GL_CURRENT_COLOR, now);
    CGColorRef c = CGColorCreateGenericRGB(now[0], now[1], now[2], 1);
    CTLineRef line = makeLine(s, c);
    CGFloat ascent = 0, descent = 0;
    double width = CTLineGetTypographicBounds(line, &ascent, &descent, nullptr);
    int w = (int)ceil(width) + 2, h = (int)ceil(ascent + descent) + 2;
    std::vector<unsigned char> pixels(w * h * 4, 0);
    CGColorSpaceRef space = CGColorSpaceCreateDeviceRGB();
    CGContextRef ctx = CGBitmapContextCreate(pixels.data(), w, h, 8, w * 4, space, kCGImageAlphaPremultipliedLast);
    CGContextSetTextPosition(ctx, 1, descent + 1);
    CTLineDraw(line, ctx);
    glBlendFunc(GL_ONE, GL_ONE_MINUS_SRC_ALPHA);
    glRasterPos2f(x, y - (float)ascent);
    glPixelZoom(1, -1);
    glDrawPixels(w, h, GL_RGBA, GL_UNSIGNED_BYTE, pixels.data());
    glPixelZoom(1, 1);
    glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
    CGContextRelease(ctx); CGColorSpaceRelease(space); CFRelease(line); CGColorRelease(c);
}

static bool running = true;
@interface Closer : NSObject <NSWindowDelegate>
@end
@implementation Closer
- (void)windowWillClose:(NSNotification*)note { running = false; }
@end

// Коды клавиш не зависят от раскладки: русская тоже работает
static int mapKey(unsigned short code) {
    switch (code) {
    case 13: return 'W'; case 0: return 'A'; case 1: return 'S'; case 2: return 'D';
    case 14: return 'E'; case 3: return 'F'; case 8: return 'C'; case 12: return 'Q';
    case 38: return 'J'; case 45: return 'N'; case 17: return 'T'; case 9: return 'V'; case 5: return 'G'; case 48: return K_TAB;
    case 18: return '1'; case 19: return '2'; case 20: return '3'; case 21: return '4'; case 23: return '5'; case 22: return '6'; case 15: return 'R'; case 6: return 'Z'; case 7: return 'X'; case 49: return K_SPACE; case 36: return K_ENTER; case 53: return 27;
    }
    return 0;
}

int main() {
    @autoreleasepool {
        [NSApplication sharedApplication];
        [NSApp setActivationPolicy:NSApplicationActivationPolicyRegular];
        NSWindow* win = [[NSWindow alloc] initWithContentRect:NSMakeRect(0, 0, 1280, 720)
                                                    styleMask:NSWindowStyleMaskTitled | NSWindowStyleMaskClosable | NSWindowStyleMaskResizable | NSWindowStyleMaskMiniaturizable
                                                      backing:NSBackingStoreBuffered
                                                        defer:NO];
        win.title = @"Комета-7";
        win.releasedWhenClosed = NO;
        Closer* closer = [Closer new];
        win.delegate = closer;
        NSOpenGLPixelFormatAttribute attrs[] = {NSOpenGLPFADoubleBuffer, NSOpenGLPFADepthSize, 24, NSOpenGLPFAColorSize, 24, 0};
        NSOpenGLPixelFormat* format = [[NSOpenGLPixelFormat alloc] initWithAttributes:attrs];
        NSOpenGLView* view = [[NSOpenGLView alloc] initWithFrame:NSMakeRect(0, 0, 1280, 720) pixelFormat:format];
        if (!view) { NSLog(@"Не удалось запустить OpenGL"); return 1; }
        view.wantsBestResolutionOpenGLSurface = NO;
        win.contentView = view;
        [win center];
        [win makeKeyAndOrderFront:nil];
        [NSApp finishLaunching];
        [NSApp activateIgnoringOtherApps:YES];
        [view.openGLContext makeCurrentContext];
        GLint sync = 1;
        [view.openGLContext setValues:&sync forParameter:NSOpenGLContextParameterSwapInterval];

        Game game;
        Input input;
        bool captured = false, mouse = false, fireKey = false;
        NSTimeInterval last = [NSDate timeIntervalSinceReferenceDate];
        while (running && !game.quit) {
            @autoreleasepool {
                input.mx = input.my = input.wheel = 0;
                NSEvent* e;
                while ((e = [NSApp nextEventMatchingMask:NSEventMaskAny untilDate:[NSDate distantPast] inMode:NSDefaultRunLoopMode dequeue:YES])) {
                    if (e.type == NSEventTypeKeyDown || e.type == NSEventTypeKeyUp) {
                        bool down = e.type == NSEventTypeKeyDown;
                        if (down && (e.modifierFlags & NSEventModifierFlagCommand) && e.keyCode == 12) { running = false; continue; }
                        int k = mapKey(e.keyCode);
                        if (k == 'J') fireKey = down;
                        else if (k) { if (down && !input.down[k]) input.hit[k] = true; input.down[k] = down; }
                        continue;
                    }
                    if (e.type == NSEventTypeScrollWheel) input.wheel += (float)e.scrollingDeltaY * (e.hasPreciseScrollingDeltas ? .1f : 1.f);
                    if (e.type == NSEventTypeFlagsChanged) input.down[K_SHIFT] = (e.modifierFlags & NSEventModifierFlagShift) != 0;
                    if (e.type == NSEventTypeLeftMouseDown) { mouse = true; input.hit[K_MOUSE] = true; }
                    if (e.type == NSEventTypeLeftMouseUp) mouse = false;
                    if (captured && (e.type == NSEventTypeMouseMoved || e.type == NSEventTypeLeftMouseDragged)) { input.mx += e.deltaX; input.my += e.deltaY; }
                    [NSApp sendEvent:e];
                }
                if (!NSApp.active) { input = Input(); mouse = fireKey = false; }
                input.down[K_MOUSE] = mouse || fireKey;

                // Курсор прячем только во время игры
                NSPoint at = [view convertPoint:win.mouseLocationOutsideOfEventStream fromView:nil];
                input.cx = (float)at.x; input.cy = (float)(view.bounds.size.height - at.y);
                bool want = NSApp.active && game.wantsMouse();
                if (want != captured) {
                    captured = want;
                    if (want) {
                        NSRect f = win.frame;
                        CGFloat top = NSMaxY(NSScreen.screens[0].frame);
                        CGWarpMouseCursorPosition(CGPointMake(NSMidX(f), top - NSMidY(f)));
                        [NSCursor hide];
                    } else [NSCursor unhide];
                    CGAssociateMouseAndMouseCursorPosition(!want);
                    input.mx = input.my = 0;
                }

                NSTimeInterval now = [NSDate timeIntervalSinceReferenceDate];
                float dt = std::min(.033f, (float)(now - last));
                last = now;
                game.update(dt, input);
                for (bool& h : input.hit) h = false;
                [view.openGLContext update];
                NSSize size = view.bounds.size;
                game.render((int)size.width, (int)size.height);
                [view.openGLContext flushBuffer];
                [NSThread sleepForTimeInterval:.004];
            }
        }
        CGAssociateMouseAndMouseCursorPosition(true);
        [NSCursor unhide];
    }
    return 0;
}
