#pragma once
#include <Metal/Metal.h>
@interface CALayer : NSObject
@property CGFloat contentsScale; @property CGRect frame, bounds; @property (getter=isOpaque) BOOL opaque;
@end
@protocol CAMetalDrawable <MTLDrawable>
- (id<MTLTexture>)texture;
@end
@interface CAMetalLayer : CALayer
@property (nullable, strong) id<MTLDevice> device; @property MTLPixelFormat pixelFormat; @property BOOL framebufferOnly; @property CGSize drawableSize; @property BOOL displaySyncEnabled; @property NSUInteger maximumDrawableCount;
- (nullable id<CAMetalDrawable>)nextDrawable;
@end
