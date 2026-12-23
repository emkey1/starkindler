#pragma once
#include <Foundation/Foundation.h>
#include <CoreGraphics/CoreGraphics.h>
#include <QuartzCore/CAMetalLayer.h>
@class NSWindow, NSView, NSEvent, NSMenu, NSMenuItem, NSScreen, NSColor;
typedef NS_ENUM(NSInteger, NSApplicationActivationPolicy) { NSApplicationActivationPolicyRegular=0 };
typedef NS_ENUM(NSUInteger, NSApplicationTerminateReply) { NSTerminateCancel=0, NSTerminateNow=1 };
typedef NS_ENUM(NSUInteger, NSBackingStoreType) { NSBackingStoreBuffered=2 };
typedef NSUInteger NSWindowStyleMask; enum : NSUInteger { NSWindowStyleMaskTitled=1, NSWindowStyleMaskClosable=2, NSWindowStyleMaskMiniaturizable=4, NSWindowStyleMaskResizable=8, NSWindowStyleMaskFullScreen=1<<14 };
typedef NSUInteger NSWindowCollectionBehavior; enum : NSUInteger { NSWindowCollectionBehaviorFullScreenPrimary=1<<7 };
typedef NSUInteger NSEventModifierFlags; enum : NSUInteger { NSEventModifierFlagCapsLock=1<<16, NSEventModifierFlagShift=1<<17, NSEventModifierFlagControl=1<<18, NSEventModifierFlagOption=1<<19, NSEventModifierFlagCommand=1<<20 };
typedef unsigned long long NSEventMask; enum : unsigned long long { NSEventMaskAny=~0ULL };
@interface NSResponder : NSObject
- (BOOL)acceptsFirstResponder; - (void)keyDown:(NSEvent*)e; - (void)keyUp:(NSEvent*)e; - (void)flagsChanged:(NSEvent*)e; - (void)mouseDown:(NSEvent*)e; - (void)mouseUp:(NSEvent*)e; - (void)rightMouseDown:(NSEvent*)e; - (void)rightMouseUp:(NSEvent*)e; - (void)otherMouseDown:(NSEvent*)e; - (void)otherMouseUp:(NSEvent*)e; - (void)mouseMoved:(NSEvent*)e; - (void)mouseDragged:(NSEvent*)e; - (void)rightMouseDragged:(NSEvent*)e; - (void)otherMouseDragged:(NSEvent*)e; - (void)scrollWheel:(NSEvent*)e;
@end
@interface NSEvent : NSObject
- (unsigned short)keyCode; - (NSString*)characters; - (NSString*)charactersIgnoringModifiers; - (NSEventModifierFlags)modifierFlags; - (CGFloat)deltaX; - (CGFloat)deltaY; - (CGFloat)scrollingDeltaY; - (BOOL)hasPreciseScrollingDeltas; - (NSPoint)locationInWindow; - (BOOL)isARepeat; - (NSInteger)buttonNumber;
@end
@protocol NSApplicationDelegate <NSObject>
@optional
- (void)applicationDidFinishLaunching:(NSNotification*)n; - (NSApplicationTerminateReply)applicationShouldTerminate:(id)s; - (BOOL)applicationShouldTerminateAfterLastWindowClosed:(id)s;
@end
@protocol NSWindowDelegate <NSObject>
@optional
- (BOOL)windowShouldClose:(NSWindow*)w; - (void)windowDidResize:(NSNotification*)n; - (void)windowDidBecomeKey:(NSNotification*)n; - (void)windowDidResignKey:(NSNotification*)n;
@end
@interface NSImage : NSObject
- (instancetype)initWithContentsOfFile:(NSString*)path;
@end
@interface NSApplication : NSResponder
- (void)setApplicationIconImage:(NSImage*)image;
+ (NSApplication*)sharedApplication;
- (BOOL)setActivationPolicy:(NSApplicationActivationPolicy)p; - (void)activateIgnoringOtherApps:(BOOL)f; - (void)finishLaunching; - (void)terminate:(id)s; - (void)sendEvent:(NSEvent*)e; - (void)updateWindows; - (BOOL)isActive;
- (NSEvent*)nextEventMatchingMask:(NSEventMask)m untilDate:(NSDate*)d inMode:(NSRunLoopMode)mode dequeue:(BOOL)f;
@property (weak) id<NSApplicationDelegate> delegate; @property (strong) NSMenu* mainMenu;
@end
@interface NSView : NSResponder
- (instancetype)initWithFrame:(NSRect)r; - (NSPoint)convertPoint:(NSPoint)p fromView:(NSView*)v;
@property NSRect bounds, frame; @property BOOL wantsLayer; @property (strong) CALayer* layer;
@end
@interface NSWindow : NSResponder
- (instancetype)initWithContentRect:(NSRect)r styleMask:(NSWindowStyleMask)m backing:(NSBackingStoreType)b defer:(BOOL)d;
- (void)center; - (void)makeKeyAndOrderFront:(id)s; - (BOOL)makeFirstResponder:(NSResponder*)r; - (void)toggleFullScreen:(id)s; - (BOOL)isKeyWindow; - (void)close;
@property (copy) NSString* title; @property (strong) NSView* contentView; @property (weak) id<NSWindowDelegate> delegate; @property BOOL acceptsMouseMovedEvents; @property (getter=isReleasedWhenClosed) BOOL releasedWhenClosed; @property (readonly) CGFloat backingScaleFactor; @property NSWindowCollectionBehavior collectionBehavior; @property NSWindowStyleMask styleMask; @property NSSize contentMinSize;
@end
@interface NSCursor : NSObject
+ (void)hide; + (void)unhide;
@end
@interface NSScreen : NSObject
+ (NSScreen*)mainScreen; @property (readonly) NSRect frame, visibleFrame;
@end
@interface NSMenu : NSObject
- (instancetype)initWithTitle:(NSString*)t; - (void)addItem:(NSMenuItem*)i; - (NSMenuItem*)addItemWithTitle:(NSString*)t action:(SEL)a keyEquivalent:(NSString*)k;
@end
@interface NSMenuItem : NSObject
+ (NSMenuItem*)separatorItem; - (instancetype)initWithTitle:(NSString*)t action:(SEL)a keyEquivalent:(NSString*)k;
@property (strong) NSMenu* submenu; @property (weak) id target; @property NSEventModifierFlags keyEquivalentModifierMask;
@end
