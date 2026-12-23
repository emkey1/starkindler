// Minimal declarations used only when cross-compiling from Linux.
// On a Mac the real SDK headers are used instead.
#pragma once
#include <objc/objc.h>
#include <objc/NSObject.h>
#include <objc/runtime.h>
#include <stdint.h>
#include <stddef.h>
#ifndef NS_ENUM
#define NS_ENUM(t,n) enum n : t n; enum n : t
#endif
#ifndef NS_RETURNS_RETAINED
#define NS_RETURNS_RETAINED __attribute__((ns_returns_retained))
#endif
typedef double CGFloat;
struct CGPoint { CGFloat x, y; }; typedef struct CGPoint CGPoint;
struct CGSize { CGFloat width, height; }; typedef struct CGSize CGSize;
struct CGRect { CGPoint origin; CGSize size; }; typedef struct CGRect CGRect;
typedef CGPoint NSPoint; typedef CGSize NSSize; typedef CGRect NSRect;
static inline CGRect CGRectMake(CGFloat x, CGFloat y, CGFloat w, CGFloat h){ CGRect r; r.origin.x=x; r.origin.y=y; r.size.width=w; r.size.height=h; return r; }
static inline NSRect NSMakeRect(CGFloat x, CGFloat y, CGFloat w, CGFloat h){ return CGRectMake(x,y,w,h); }
static inline CGSize CGSizeMake(CGFloat w, CGFloat h){ CGSize s; s.width=w; s.height=h; return s; }
static inline NSSize NSMakeSize(CGFloat w, CGFloat h){ return CGSizeMake(w,h); }
typedef double NSTimeInterval;
typedef unsigned short unichar;
@class NSArray, NSDictionary, NSDate, NSError;
@interface NSString : NSObject
+ (instancetype)stringWithUTF8String:(const char*)s;
- (const char*)UTF8String;
- (NSUInteger)length;
- (unichar)characterAtIndex:(NSUInteger)i;
- (BOOL)isEqualToString:(NSString*)s;
@end
@interface NSConstantString : NSString
@end
typedef NSString* NSRunLoopMode;
extern "C" NSRunLoopMode const NSDefaultRunLoopMode;
@interface NSArray : NSObject
- (NSUInteger)count;
- (id)objectAtIndex:(NSUInteger)i;
@end
@interface NSDate : NSObject
+ (NSDate*)distantPast;
+ (instancetype)dateWithTimeIntervalSinceNow:(NSTimeInterval)t;
@end
@interface NSError : NSObject
- (NSString*)localizedDescription;
@end
@interface NSNotification : NSObject
@end
@interface NSString (SKAppend)
- (NSString*)stringByAppendingString:(NSString*)s;
@end
@interface NSBundle : NSObject
+ (NSBundle*)mainBundle;
- (NSString*)resourcePath;
- (NSString*)bundlePath;
@end
typedef uint64_t NSActivityOptions;
enum { NSActivityLatencyCritical = 0xFF00000000ULL, NSActivityUserInitiated = 0x00FFFFFFULL | (1ULL<<20) };
@interface NSProcessInfo : NSObject
+ (NSProcessInfo*)processInfo;
- (id)beginActivityWithOptions:(NSActivityOptions)o reason:(NSString*)r;
@end
