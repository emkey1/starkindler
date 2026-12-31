// macOS entry point: Cocoa window, input, audio output and the main loop.
#import <Cocoa/Cocoa.h>
#import <QuartzCore/CAMetalLayer.h>
#import <AudioToolbox/AudioToolbox.h>
#include <mach/mach_time.h>
#include <objc/message.h>
#include <objc/runtime.h>
#include <sys/stat.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include "../src/platform.h"
#include "gfx_metal.h"
#include "../src/devlog.h"
#include "update.h"
#include "pad.h"

Platform gPlat;
static Input gIn;
static NSWindow* gWindow;
static CAMetalLayer* gLayer;
static bool gWantCapture = false;

static int mapKey(unsigned short kc) {
    static const unsigned char ascii[] = { // ANSI layout virtual key codes 0..50
        'A','S','D','F','H','G','Z','X','C','V',0,'B','Q','W','E','R','Y','T','1','2','3','4','6','5','=','9','7','-','8','0',']','O','U','[','I','P',13,'L','J','\'','K',';','\\',',','/','N','M','.',9,' ','`' };
    if (kc <= 50) return ascii[kc];
    switch (kc) {
        case 51: return K_BACKSPACE; case 53: return K_ESC; case 76: return K_ENTER;
        case 123: return K_LEFT; case 124: return K_RIGHT; case 125: return K_DOWN; case 126: return K_UP;
        case 122: return K_F1; case 120: return K_F2; case 99: return K_F3; case 118: return K_F4; case 96: return K_F5; case 97: return K_F6;
        case 98: return K_F7; case 100: return K_F8; case 101: return K_F9; case 109: return K_F10; case 103: return K_F11; case 111: return K_F12;
    }
    return 0;
}

static void applyCapture() {
    bool want = gWantCapture && gPlat.focused;
    if (want == gPlat.captured) return;
    gPlat.captured = want;
    CGAssociateMouseAndMouseCursorPosition(want ? 0 : 1);
    if (want) [NSCursor hide]; else [NSCursor unhide];
}
void platCapture(bool on) { gWantCapture = on; applyCapture(); }
void platToggleFullscreen() { [gWindow toggleFullScreen:nil]; }
void platQuit() { gPlat.quit = true; }
// Two things the menu does by asking the system directly, so that a journey can move to the browser version and back.
static id ask(id to, const char* what) { return to ? ((id(*)(id, SEL))objc_msgSend)(to, sel_registerName(what)) : nil; }
void platSaves(const std::string& file, const std::string&) {
    NSString* f = [NSString stringWithUTF8String:file.c_str()];
    if (id ws = ask((id)objc_getClass("NSWorkspace"), "sharedWorkspace")) { auto show = [&](id file, id root) { return ((signed char(*)(id, SEL, id, id))objc_msgSend)(ws, sel_registerName("selectFile:inFileViewerRootedAtPath:"), file, root); }; if (!show(f, @"")) show(nil, [NSString stringWithUTF8String:gPlat.saveDir.c_str()]); } // the folder, if nothing has been saved yet
}
void platOpenSave() {
    id panel = ask((id)objc_getClass("NSOpenPanel"), "openPanel"); if (!panel) return; ((void(*)(id, SEL, id))objc_msgSend)(panel, sel_registerName("setMessage:"), @"Choose a Starkindler save, or the zip the browser version gives you. It joins the journeys you have, and none of them is changed.");
    if (((long(*)(id, SEL))objc_msgSend)(panel, sel_registerName("runModal")) != 1) return; id path = ask(ask(panel, "URL"), "path"); if (const char* p = path ? [(NSString*)path UTF8String] : nullptr) appOpenSave(p);
}

@interface GameView : NSView
@end
@implementation GameView
- (BOOL)acceptsFirstResponder { return YES; }
- (BOOL)acceptsFirstMouse:(NSEvent*)e { return YES; }
- (void)moveTo:(NSEvent*)e {
    NSPoint p = [self convertPoint:[e locationInWindow] fromView:nil];
    gIn.mx = (float)p.x; gIn.my = (float)(self.bounds.size.height - p.y);
}
- (void)motion:(NSEvent*)e { gIn.dx += (float)[e deltaX]; gIn.dy += (float)[e deltaY]; [self moveTo:e]; }
- (void)button:(int)b down:(BOOL)d event:(NSEvent*)e {
    [self moveTo:e];
    if (d) { gIn.mdown[b] = true; gIn.mpressed[b] = true; } else { gIn.mdown[b] = false; gIn.mreleased[b] = true; }
}
- (void)mouseMoved:(NSEvent*)e { [self motion:e]; }
- (void)mouseDragged:(NSEvent*)e { [self motion:e]; }
- (void)rightMouseDragged:(NSEvent*)e { [self motion:e]; }
- (void)otherMouseDragged:(NSEvent*)e { [self motion:e]; }
- (void)mouseDown:(NSEvent*)e { [self button:0 down:YES event:e]; }
- (void)mouseUp:(NSEvent*)e { [self button:0 down:NO event:e]; }
- (void)rightMouseDown:(NSEvent*)e { [self button:1 down:YES event:e]; }
- (void)rightMouseUp:(NSEvent*)e { [self button:1 down:NO event:e]; }
- (void)otherMouseDown:(NSEvent*)e { [self button:2 down:YES event:e]; }
- (void)otherMouseUp:(NSEvent*)e { [self button:2 down:NO event:e]; }
- (void)scrollWheel:(NSEvent*)e { float d = (float)[e scrollingDeltaY]; gIn.wheel += [e hasPreciseScrollingDeltas] ? d * 0.05f : d; }
- (void)keyDown:(NSEvent*)e {
    int k = mapKey([e keyCode]);
    if (k && !([e modifierFlags] & NSEventModifierFlagCommand)) { if (![e isARepeat]) gIn.pressed[k] = true; gIn.down[k] = true; }
    NSString* s = [e isARepeat] ? @"" : [e characters];
    for (NSUInteger i = 0; i < [s length]; i++) { unichar c = [s characterAtIndex:i]; if (c >= 32 && c < 127) gIn.text.push_back((char)c); }
}
- (void)keyUp:(NSEvent*)e { int k = mapKey([e keyCode]); if (k) gIn.down[k] = false; }
- (void)flagsChanged:(NSEvent*)e {
    NSEventModifierFlags f = [e modifierFlags];
    struct { NSEventModifierFlags m; int k; } t[] = {{NSEventModifierFlagShift, K_SHIFT}, {NSEventModifierFlagControl, K_CTRL}, {NSEventModifierFlagOption, K_ALT}, {NSEventModifierFlagCommand, K_CMD}};
    for (auto& x : t) { bool d = (f & x.m) != 0; if (d && !gIn.down[x.k]) gIn.pressed[x.k] = true; gIn.down[x.k] = d; }
}
@end

@interface GameDelegate : NSObject <NSApplicationDelegate, NSWindowDelegate>
@end
@implementation GameDelegate
- (NSApplicationTerminateReply)applicationShouldTerminate:(id)s { gPlat.quit = true; return NSTerminateCancel; }
- (BOOL)windowShouldClose:(NSWindow*)w { gPlat.quit = true; return NO; }
- (void)windowDidBecomeKey:(NSNotification*)n { gPlat.focused = true; applyCapture(); }
- (void)windowDidResignKey:(NSNotification*)n { gPlat.focused = false; gIn.releaseAll(); applyCapture(); }
- (void)toggleFull:(id)s { platToggleFullscreen(); }
- (void)showSave:(id)s { platSaves(appSaveFile(), ""); }
- (void)openSave:(id)s { platOpenSave(); }
- (void)updates:(id)s { appUpdates(); }
@end

static void audioCallback(void*, AudioQueueRef q, AudioQueueBufferRef b) {
    int frames = (int)(b->mAudioDataBytesCapacity / 8);
    appAudio((float*)b->mAudioData, frames, 44100);
    b->mAudioDataByteSize = (uint32_t)frames * 8;
    AudioQueueEnqueueBuffer(q, b, 0, nullptr);
}
static AudioQueueRef startAudio() {
    AudioStreamBasicDescription f = {};
    f.mSampleRate = 44100; f.mFormatID = kAudioFormatLinearPCM; f.mFormatFlags = kAudioFormatFlagIsFloat | kAudioFormatFlagIsPacked;
    f.mBytesPerPacket = f.mBytesPerFrame = 8; f.mFramesPerPacket = 1; f.mChannelsPerFrame = 2; f.mBitsPerChannel = 32;
    AudioQueueRef q = nullptr;
    if (AudioQueueNewOutput(&f, audioCallback, nullptr, nullptr, nullptr, 0, &q) != 0) return nullptr;
    for (int i = 0; i < 3; i++) { AudioQueueBufferRef b; if (AudioQueueAllocateBuffer(q, 1024 * 8, &b) == 0) audioCallback(nullptr, q, b); }
    AudioQueueStart(q, nullptr);
    return q;
}

static double now() {
    static mach_timebase_info_data_t tb; if (!tb.denom) mach_timebase_info(&tb);
    return (double)mach_absolute_time() * tb.numer / tb.denom * 1e-9;
}

int main(int, const char**) {
    const char* home = getenv("HOME");
    devLogInit(std::string(home ? home : ".") + "/Applications/Starkindler Playtest");
    @autoreleasepool {
        NSApplication* app = [NSApplication sharedApplication];
        [app setActivationPolicy:NSApplicationActivationPolicyRegular];
        GameDelegate* del = [[GameDelegate alloc] init];
        app.delegate = del;

        NSMenu* bar = [[NSMenu alloc] initWithTitle:@""];
        NSMenuItem* root = [[NSMenuItem alloc] initWithTitle:@"" action:nil keyEquivalent:@""];
        NSMenu* m = [[NSMenu alloc] initWithTitle:@"Starkindler"];
        [m addItemWithTitle:@"About Starkindler" action:@selector(orderFrontStandardAboutPanel:) keyEquivalent:@""];
        NSMenuItem* up = [m addItemWithTitle:@"Check for Updates…" action:@selector(updates:) keyEquivalent:@""]; up.target = del;
        [m addItem:[NSMenuItem separatorItem]];
        NSMenuItem* fs = [m addItemWithTitle:@"Toggle Full Screen" action:@selector(toggleFull:) keyEquivalent:@"f"];
        fs.target = del; fs.keyEquivalentModifierMask = NSEventModifierFlagCommand | NSEventModifierFlagControl;
        NSMenuItem* sv = [m addItemWithTitle:@"Show Save File in Finder" action:@selector(showSave:) keyEquivalent:@""]; sv.target = del;
        NSMenuItem* op = [m addItemWithTitle:@"Open Save File…" action:@selector(openSave:) keyEquivalent:@"o"]; op.target = del;
        [m addItem:[NSMenuItem separatorItem]];
        [m addItemWithTitle:@"Quit Starkindler" action:@selector(terminate:) keyEquivalent:@"q"];
        root.submenu = m; [bar addItem:root]; app.mainMenu = bar;

        NSRect vis = [NSScreen mainScreen].visibleFrame;
        CGFloat w = vis.size.width * 0.86, h = w * 0.62;
        if (h > vis.size.height * 0.92) { h = vis.size.height * 0.92; w = h / 0.62; }
        gWindow = [[NSWindow alloc] initWithContentRect:NSMakeRect(0, 0, w, h)
            styleMask:NSWindowStyleMaskTitled | NSWindowStyleMaskClosable | NSWindowStyleMaskMiniaturizable | NSWindowStyleMaskResizable
            backing:NSBackingStoreBuffered defer:NO];
        gWindow.title = @"Starkindler"; gWindow.releasedWhenClosed = NO; gWindow.delegate = del;
        gWindow.collectionBehavior = NSWindowCollectionBehaviorFullScreenPrimary;
        gWindow.contentMinSize = NSMakeSize(960, 600);
        GameView* view = [[GameView alloc] initWithFrame:NSMakeRect(0, 0, w, h)];
        gLayer = [[CAMetalLayer alloc] init];
        if (!gfxMetalInit(gLayer)) { devLog(std::string("FATAL ") + gfxMetalError()); return 1; }
        view.layer = gLayer; view.wantsLayer = YES;
        gWindow.contentView = view; gWindow.acceptsMouseMovedEvents = YES;
        [gWindow center]; [gWindow makeKeyAndOrderFront:nil]; [gWindow makeFirstResponder:view];
        if (NSImage* icon = [[NSImage alloc] initWithContentsOfFile:[[[NSBundle mainBundle] resourcePath] stringByAppendingString:@"/Starkindler.icns"]]) [app setApplicationIconImage:icon];
        [app finishLaunching]; [app activateIgnoringOtherApps:YES];
        id activity = [[NSProcessInfo processInfo] beginActivityWithOptions:NSActivityUserInitiated | NSActivityLatencyCritical reason:@"Playing"];
        (void)activity;


        std::string dir = std::string(home ? home : ".") + "/Library/Application Support/Starkindler";
        mkdir(dir.c_str(), 0755); gPlat.saveDir = dir;

        auto measure = [&] {
            CGFloat s = gWindow.backingScaleFactor * gPlat.renderScale; CGSize b = view.bounds.size;
            int pw = (int)(b.width * s), ph = (int)(b.height * s);
            if (pw < 16 || ph < 16) return;
            if (pw != gPlat.pxW || ph != gPlat.pxH || (float)s != gPlat.scale) {
                gPlat.pxW = pw; gPlat.pxH = ph; gPlat.scale = (float)s;
            }
            gLayer.contentsScale = s; gLayer.drawableSize = CGSizeMake(pw, ph);
        };
        measure();
        appInit(); updateStart();
        AudioQueueRef aq = startAudio();
        double last = now();
        while (!gPlat.quit && !updateDone()) {
            @autoreleasepool {
                for (;;) {
                    NSEvent* e = [app nextEventMatchingMask:NSEventMaskAny untilDate:[NSDate distantPast] inMode:NSDefaultRunLoopMode dequeue:YES];
                    if (!e) break;
                    [app sendEvent:e];
                }
                measure();
                double t = now(), dt = t - last; last = t;
                if (dt > 0.1) dt = 0.1;
                padPoll(); appFrame(dt, gIn);
                gIn.endFrame();
                if (!gPlat.focused) usleep(25000); // easy on the battery in the background
            }
        }
        platCapture(false); updateStop();
        if (aq) AudioQueueStop(aq, 1);
        appShutdown();
    }
    return 0;
}
