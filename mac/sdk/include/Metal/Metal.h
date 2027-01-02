#pragma once
#include <Foundation/Foundation.h>
typedef NS_ENUM(NSUInteger, MTLPixelFormat) { MTLPixelFormatInvalid=0, MTLPixelFormatR8Unorm=10, MTLPixelFormatRGBA8Unorm=70, MTLPixelFormatRGBA8Unorm_sRGB=71, MTLPixelFormatRGBA8Uint=73, MTLPixelFormatR8Uint=13, MTLPixelFormatBGRA8Unorm=80, MTLPixelFormatBGRA8Unorm_sRGB=81, MTLPixelFormatRG11B10Float=92, MTLPixelFormatRGBA16Float=115, MTLPixelFormatDepth32Float=252 };
typedef NS_ENUM(NSUInteger, MTLPrimitiveType) { MTLPrimitiveTypePoint=0, MTLPrimitiveTypeLine=1, MTLPrimitiveTypeLineStrip=2, MTLPrimitiveTypeTriangle=3, MTLPrimitiveTypeTriangleStrip=4 };
typedef NS_ENUM(NSUInteger, MTLIndexType) { MTLIndexTypeUInt16=0, MTLIndexTypeUInt32=1 };
typedef NS_ENUM(NSUInteger, MTLLoadAction) { MTLLoadActionDontCare=0, MTLLoadActionLoad=1, MTLLoadActionClear=2 };
typedef NS_ENUM(NSUInteger, MTLStoreAction) { MTLStoreActionDontCare=0, MTLStoreActionStore=1, MTLStoreActionMultisampleResolve=2 };
typedef NS_ENUM(NSUInteger, MTLCompareFunction) { MTLCompareFunctionNever=0, MTLCompareFunctionLess=1, MTLCompareFunctionEqual=2, MTLCompareFunctionLessEqual=3, MTLCompareFunctionGreater=4, MTLCompareFunctionNotEqual=5, MTLCompareFunctionGreaterEqual=6, MTLCompareFunctionAlways=7 };
typedef NS_ENUM(NSUInteger, MTLCullMode) { MTLCullModeNone=0, MTLCullModeFront=1, MTLCullModeBack=2 };
typedef NS_ENUM(NSUInteger, MTLWinding) { MTLWindingClockwise=0, MTLWindingCounterClockwise=1 };
typedef NS_ENUM(NSUInteger, MTLBlendFactor) { MTLBlendFactorZero=0, MTLBlendFactorOne=1, MTLBlendFactorSourceAlpha=4, MTLBlendFactorOneMinusSourceAlpha=5 };
typedef NS_ENUM(NSUInteger, MTLTextureType) { MTLTextureType2D=2, MTLTextureType2DArray=3, MTLTextureType3D=7 };
typedef NSUInteger MTLTextureUsage; enum : NSUInteger { MTLTextureUsageShaderRead=1, MTLTextureUsageRenderTarget=4 };
typedef NS_ENUM(NSUInteger, MTLStorageMode) { MTLStorageModeShared=0, MTLStorageModeManaged=1, MTLStorageModePrivate=2, MTLStorageModeMemoryless=3 };
typedef NSUInteger MTLResourceOptions; enum : NSUInteger { MTLResourceStorageModeShared=0, MTLResourceStorageModePrivate=32 };
typedef NS_ENUM(NSUInteger, MTLSamplerMinMagFilter) { MTLSamplerMinMagFilterNearest=0, MTLSamplerMinMagFilterLinear=1 };
typedef NS_ENUM(NSUInteger, MTLSamplerMipFilter) { MTLSamplerMipFilterNotMipmapped=0, MTLSamplerMipFilterNearest=1, MTLSamplerMipFilterLinear=2 };
typedef NS_ENUM(NSUInteger, MTLSamplerAddressMode) { MTLSamplerAddressModeClampToEdge=0, MTLSamplerAddressModeRepeat=2 };
typedef struct { double red, green, blue, alpha; } MTLClearColor;
static inline MTLClearColor MTLClearColorMake(double r,double g,double b,double a){ MTLClearColor c; c.red=r;c.green=g;c.blue=b;c.alpha=a; return c; }
typedef struct { double originX, originY, width, height, znear, zfar; } MTLViewport;
typedef struct { NSUInteger x, y, width, height; } MTLScissorRect;
typedef struct { NSUInteger x, y, z; } MTLOrigin; typedef struct { NSUInteger width, height, depth; } MTLSize;
typedef struct { MTLOrigin origin; MTLSize size; } MTLRegion;
static inline MTLRegion MTLRegionMake2D(NSUInteger x, NSUInteger y, NSUInteger w, NSUInteger h){ MTLRegion r; r.origin.x=x;r.origin.y=y;r.origin.z=0;r.size.width=w;r.size.height=h;r.size.depth=1; return r; }
static inline MTLOrigin MTLOriginMake(NSUInteger x, NSUInteger y, NSUInteger z){ MTLOrigin o; o.x=x;o.y=y;o.z=z; return o; }
static inline MTLSize MTLSizeMake(NSUInteger w, NSUInteger h, NSUInteger d){ MTLSize s; s.width=w;s.height=h;s.depth=d; return s; }
@protocol MTLDevice, MTLCommandQueue, MTLCommandBuffer, MTLRenderCommandEncoder, MTLBlitCommandEncoder, MTLBuffer, MTLTexture, MTLLibrary, MTLFunction, MTLRenderPipelineState, MTLDepthStencilState, MTLSamplerState, MTLDrawable;
@interface MTLTextureDescriptor : NSObject
+ (MTLTextureDescriptor*)texture2DDescriptorWithPixelFormat:(MTLPixelFormat)f width:(NSUInteger)w height:(NSUInteger)h mipmapped:(BOOL)m;
@property MTLTextureType textureType; @property MTLPixelFormat pixelFormat; @property NSUInteger width, height, depth, arrayLength, mipmapLevelCount; @property MTLTextureUsage usage; @property MTLStorageMode storageMode;
@end
@interface MTLSamplerDescriptor : NSObject
@property MTLSamplerMinMagFilter minFilter, magFilter; @property MTLSamplerMipFilter mipFilter; @property MTLSamplerAddressMode sAddressMode, tAddressMode; @property NSUInteger maxAnisotropy; @property MTLCompareFunction compareFunction;
@end
@interface MTLDepthStencilDescriptor : NSObject
@property MTLCompareFunction depthCompareFunction; @property (getter=isDepthWriteEnabled) BOOL depthWriteEnabled;
@end
@interface MTLRenderPipelineColorAttachmentDescriptor : NSObject
@property MTLPixelFormat pixelFormat; @property (getter=isBlendingEnabled) BOOL blendingEnabled; @property MTLBlendFactor sourceRGBBlendFactor, destinationRGBBlendFactor, sourceAlphaBlendFactor, destinationAlphaBlendFactor;
@end
@interface MTLRenderPipelineColorAttachmentDescriptorArray : NSObject
- (MTLRenderPipelineColorAttachmentDescriptor*)objectAtIndexedSubscript:(NSUInteger)i;
@end
@interface MTLRenderPipelineDescriptor : NSObject
@property (nullable, strong) id<MTLFunction> vertexFunction; @property (nullable, strong) id<MTLFunction> fragmentFunction;
@property (readonly) MTLRenderPipelineColorAttachmentDescriptorArray* colorAttachments; @property MTLPixelFormat depthAttachmentPixelFormat;
@end
@interface MTLRenderPassAttachmentDescriptor : NSObject
@property (nullable, strong) id<MTLTexture> texture; @property MTLLoadAction loadAction; @property MTLStoreAction storeAction; @property NSUInteger level, slice;
@end
@interface MTLRenderPassColorAttachmentDescriptor : MTLRenderPassAttachmentDescriptor
@property MTLClearColor clearColor;
@end
@interface MTLRenderPassDepthAttachmentDescriptor : MTLRenderPassAttachmentDescriptor
@property double clearDepth;
@end
@interface MTLRenderPassColorAttachmentDescriptorArray : NSObject
- (MTLRenderPassColorAttachmentDescriptor*)objectAtIndexedSubscript:(NSUInteger)i;
@end
@interface MTLRenderPassDescriptor : NSObject
+ (MTLRenderPassDescriptor*)renderPassDescriptor;
@property (readonly) MTLRenderPassColorAttachmentDescriptorArray* colorAttachments; @property (null_resettable, strong) MTLRenderPassDepthAttachmentDescriptor* depthAttachment;
@end
@interface MTLCompileOptions : NSObject
@property BOOL fastMathEnabled;
@end
@protocol MTLResource <NSObject>
@end
@protocol MTLBuffer <MTLResource>
- (void*)contents; - (NSUInteger)length;
@end
@protocol MTLTexture <MTLResource>
- (void)replaceRegion:(MTLRegion)r mipmapLevel:(NSUInteger)l slice:(NSUInteger)s withBytes:(const void*)b bytesPerRow:(NSUInteger)bpr bytesPerImage:(NSUInteger)bpi;
- (void)getBytes:(void*)p bytesPerRow:(NSUInteger)bpr fromRegion:(MTLRegion)r mipmapLevel:(NSUInteger)l;
- (NSUInteger)width; - (NSUInteger)height; - (MTLPixelFormat)pixelFormat;
@end
@protocol MTLFunction <NSObject>
@end
@protocol MTLLibrary <NSObject>
- (id<MTLFunction>)newFunctionWithName:(NSString*)n;
@end
@protocol MTLRenderPipelineState <NSObject>
@end
@protocol MTLDepthStencilState <NSObject>
@end
@protocol MTLSamplerState <NSObject>
@end
@protocol MTLDrawable <NSObject>
- (void)present;
@end
@protocol MTLCommandEncoder <NSObject>
- (void)endEncoding;
@end
@protocol MTLRenderCommandEncoder <MTLCommandEncoder>
- (void)setRenderPipelineState:(id<MTLRenderPipelineState>)s; - (void)setDepthStencilState:(id<MTLDepthStencilState>)s;
- (void)setVertexBuffer:(id<MTLBuffer>)b offset:(NSUInteger)o atIndex:(NSUInteger)i; - (void)setFragmentBuffer:(id<MTLBuffer>)b offset:(NSUInteger)o atIndex:(NSUInteger)i;
- (void)setVertexBytes:(const void*)p length:(NSUInteger)l atIndex:(NSUInteger)i; - (void)setFragmentBytes:(const void*)p length:(NSUInteger)l atIndex:(NSUInteger)i;
- (void)setFragmentTexture:(id<MTLTexture>)t atIndex:(NSUInteger)i; - (void)setFragmentSamplerState:(id<MTLSamplerState>)s atIndex:(NSUInteger)i;
- (void)setCullMode:(MTLCullMode)c; - (void)setFrontFacingWinding:(MTLWinding)w; - (void)setViewport:(MTLViewport)v; - (void)setScissorRect:(MTLScissorRect)r;
- (void)setDepthBias:(float)b slopeScale:(float)s clamp:(float)c;
- (void)drawPrimitives:(MTLPrimitiveType)t vertexStart:(NSUInteger)s vertexCount:(NSUInteger)c;
- (void)drawIndexedPrimitives:(MTLPrimitiveType)t indexCount:(NSUInteger)c indexType:(MTLIndexType)it indexBuffer:(id<MTLBuffer>)b indexBufferOffset:(NSUInteger)o;
@end
@protocol MTLBlitCommandEncoder <MTLCommandEncoder>
- (void)generateMipmapsForTexture:(id<MTLTexture>)t;
- (void)copyFromBuffer:(id<MTLBuffer>)b sourceOffset:(NSUInteger)o sourceBytesPerRow:(NSUInteger)r sourceBytesPerImage:(NSUInteger)i sourceSize:(MTLSize)z toTexture:(id<MTLTexture>)t destinationSlice:(NSUInteger)s destinationLevel:(NSUInteger)l destinationOrigin:(MTLOrigin)d;
- (void)copyFromTexture:(id<MTLTexture>)t sourceSlice:(NSUInteger)s sourceLevel:(NSUInteger)l sourceOrigin:(MTLOrigin)o sourceSize:(MTLSize)z toBuffer:(id<MTLBuffer>)b destinationOffset:(NSUInteger)d destinationBytesPerRow:(NSUInteger)r destinationBytesPerImage:(NSUInteger)i;
@end
@protocol MTLCommandBuffer <NSObject>
- (id<MTLRenderCommandEncoder>)renderCommandEncoderWithDescriptor:(MTLRenderPassDescriptor*)d; - (id<MTLBlitCommandEncoder>)blitCommandEncoder;
- (void)presentDrawable:(id<MTLDrawable>)d; - (void)commit; - (void)waitUntilCompleted; - (NSError*)error;
@end
@protocol MTLCommandQueue <NSObject>
- (id<MTLCommandBuffer>)commandBuffer;
@end
@protocol MTLDevice <NSObject>
- (NSString*)name; - (id<MTLCommandQueue>)newCommandQueue;
- (id<MTLBuffer>)newBufferWithLength:(NSUInteger)l options:(MTLResourceOptions)o; - (id<MTLBuffer>)newBufferWithBytes:(const void*)p length:(NSUInteger)l options:(MTLResourceOptions)o;
- (id<MTLTexture>)newTextureWithDescriptor:(MTLTextureDescriptor*)d; - (id<MTLSamplerState>)newSamplerStateWithDescriptor:(MTLSamplerDescriptor*)d; - (id<MTLDepthStencilState>)newDepthStencilStateWithDescriptor:(MTLDepthStencilDescriptor*)d;
- (id<MTLLibrary>)newLibraryWithSource:(NSString*)s options:(MTLCompileOptions*)o error:(NSError**)e;
- (id<MTLRenderPipelineState>)newRenderPipelineStateWithDescriptor:(MTLRenderPipelineDescriptor*)d error:(NSError**)e;
@end
extern "C" id<MTLDevice> MTLCreateSystemDefaultDevice(void) NS_RETURNS_RETAINED;
