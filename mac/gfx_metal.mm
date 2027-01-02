// Metal back end for gfx.h.
#import <Metal/Metal.h>
#import <QuartzCore/CAMetalLayer.h>
#include <algorithm>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <string>
#include <vector>
#include "../src/gfx.h"
#include "../src/platform.h"
#include "../src/shaders.h"
#include "gfx_metal.h"

static id<MTLDevice> dev; static id<MTLCommandQueue> queue; static CAMetalLayer* layer;
static id<MTLRenderPipelineState> pipes[gfx::P_COUNT], traced[gfx::P_COUNT]; static id<MTLTexture> texVox, texShape, texInfo; static int traceState = 0; /* 0 not tried, 1 ready, 2 cannot be done */ static bool tracing = false; static std::vector<std::pair<int, id<MTLBuffer>>> chunksIn; // chunks on their way into texVox
static id<MTLDepthStencilState> dsWrite, dsRead, dsNone, dsHidden;
static id<MTLBuffer> quadIx, ring[3]; static size_t ringPos; static int slot;
static id<MTLCommandBuffer> inflight[3], cmd;
static id<MTLRenderCommandEncoder> enc;
static id<MTLTexture> texTerrain, texUI[3], rtCol[gfx::T_COUNT], rtDepth[gfx::T_COUNT];
static id<CAMetalDrawable> drawable;
static Frame frame; static std::vector<id<MTLBuffer>> bufs(1); static std::vector<uint32_t> freeIds;
static std::string devName, lastError;
static bool wantCap = false; static id<MTLTexture> capTex; static id<MTLBuffer> capBuf; static int capW, capH; static bool capReady = false;
constexpr size_t RING = 24 << 20;
constexpr uint32_t MAX_QUADS = 200000;

const char* gfxMetalError() { return lastError.c_str(); }

static bool makePipe(id<MTLRenderPipelineState> __strong* pipes, id<MTLLibrary> lib, gfx::Pipe p, NSString* vs, NSString* fs, MTLPixelFormat col, bool depth, int blend) { // blend: 0 none, 1 alpha, 2 additive
    MTLRenderPipelineDescriptor* d = [[MTLRenderPipelineDescriptor alloc] init];
    d.vertexFunction = [lib newFunctionWithName:vs]; if (fs) d.fragmentFunction = [lib newFunctionWithName:fs];
    if (col != MTLPixelFormatInvalid) {
        d.colorAttachments[0].pixelFormat = col;
        if (blend) { d.colorAttachments[0].blendingEnabled = YES; d.colorAttachments[0].sourceRGBBlendFactor = MTLBlendFactorSourceAlpha; d.colorAttachments[0].destinationRGBBlendFactor = blend == 2 ? MTLBlendFactorOne : MTLBlendFactorOneMinusSourceAlpha; d.colorAttachments[0].sourceAlphaBlendFactor = MTLBlendFactorZero; d.colorAttachments[0].destinationAlphaBlendFactor = MTLBlendFactorOne; }
    }
    if (depth) d.depthAttachmentPixelFormat = MTLPixelFormatDepth32Float;
    NSError* e = nil; pipes[p] = [dev newRenderPipelineStateWithDescriptor:d error:&e];
    if (!pipes[p]) { lastError = std::string("pipeline ") + [vs UTF8String] + ": " + (e ? [[e localizedDescription] UTF8String] : "?"); return false; }
    return true;
}
bool gfxMetalInit(CAMetalLayer* l) {
    layer = l; dev = MTLCreateSystemDefaultDevice(); if (!dev) { lastError = "no Metal device"; return false; }
    devName = [[dev name] UTF8String]; queue = [dev newCommandQueue];
    layer.device = dev; layer.pixelFormat = MTLPixelFormatBGRA8Unorm; layer.framebufferOnly = YES; layer.maximumDrawableCount = 3; layer.opaque = YES;
    std::string src = std::string(SH_MSL_HEAD) + SH_COMMON + SH_MSL_MAIN; NSError* e = nil;
    id<MTLLibrary> lib = [dev newLibraryWithSource:[NSString stringWithUTF8String:src.c_str()] options:nil error:&e];
    if (!lib) { lastError = std::string("shaders: ") + (e ? [[e localizedDescription] UTF8String] : "?"); return false; }
    const MTLPixelFormat H = MTLPixelFormatRGBA16Float, B = MTLPixelFormatBGRA8Unorm, X = MTLPixelFormatInvalid; bool ok = true;
    ok &= makePipe(pipes, lib, gfx::P_TERRAIN, @"terrain_vs", @"terrain_fs", H, true, 0) && makePipe(pipes, lib, gfx::P_FADE, @"terrain_vs", @"fade_fs", H, true, 0) && makePipe(pipes, lib, gfx::P_CUTOUT, @"terrain_vs", @"cutout_fs", H, true, 0) && makePipe(pipes, lib, gfx::P_WATER, @"terrain_vs", @"water_fs", H, true, 1);
    ok = ok && makePipe(pipes, lib, gfx::P_ENTITY, @"entity_vs", @"entity_fs", H, true, 0) && makePipe(pipes, lib, gfx::P_GHOST, @"entity_vs", @"entity_fs", H, true, 1) && makePipe(pipes, lib, gfx::P_XRAY, @"entity_vs", @"xray_fs", H, true, 1) && makePipe(pipes, lib, gfx::P_OUTLINE, @"entity_vs", @"entity_fs", H, true, 0) && makePipe(pipes, lib, gfx::P_FAR, @"entity_vs", @"far_fs", H, true, 0) && makePipe(pipes, lib, gfx::P_SKY, @"full_vs", @"sky_fs", H, true, 0);
    ok = ok && makePipe(pipes, lib, gfx::P_PADD, @"part_vs", @"part_fs", H, true, 2) && makePipe(pipes, lib, gfx::P_PALPHA, @"part_vs", @"part_fs", H, true, 1) && makePipe(pipes, lib, gfx::P_UI, @"ui_vs", @"ui_fs", B, false, 1);
    ok = ok && makePipe(pipes, lib, gfx::P_SH_TERRAIN, @"sh_terrain_vs", nil, X, true, 0) && makePipe(pipes, lib, gfx::P_SH_ENTITY, @"sh_entity_vs", nil, X, true, 0) && makePipe(pipes, lib, gfx::P_SH_CUTOUT, @"sh_cutout_vs", @"sh_cutout_fs", X, true, 0);
    ok = ok && makePipe(pipes, lib, gfx::P_BRIGHT, @"full_vs", @"bright_fs", H, false, 0) && makePipe(pipes, lib, gfx::P_BLUR, @"full_vs", @"blur_fs", H, false, 0) && makePipe(pipes, lib, gfx::P_FINAL, @"full_vs", @"final_fs", B, false, 0) && makePipe(pipes, lib, gfx::P_SMOOTH, @"full_vs", @"smooth_fs", B, false, 0) && makePipe(pipes, lib, gfx::P_RAYS, @"full_vs", @"rays_fs", H, false, 0);
    if (!ok) return false;
    MTLDepthStencilDescriptor* ds = [[MTLDepthStencilDescriptor alloc] init]; ds.depthCompareFunction = MTLCompareFunctionLessEqual; ds.depthWriteEnabled = YES; dsWrite = [dev newDepthStencilStateWithDescriptor:ds];
    ds.depthWriteEnabled = NO; dsRead = [dev newDepthStencilStateWithDescriptor:ds]; ds.depthCompareFunction = MTLCompareFunctionGreater; dsHidden = [dev newDepthStencilStateWithDescriptor:ds]; ds.depthCompareFunction = MTLCompareFunctionAlways; dsNone = [dev newDepthStencilStateWithDescriptor:ds];
    std::vector<uint32_t> ix; ix.reserve(MAX_QUADS * 6); for (uint32_t q = 0; q < MAX_QUADS; q++) for (uint32_t k : {0u, 1u, 2u, 0u, 2u, 3u}) ix.push_back(q * 4 + k);
    quadIx = [dev newBufferWithBytes:ix.data() length:ix.size() * 4 options:MTLResourceStorageModeShared];
    for (int i = 0; i < 3; i++) ring[i] = [dev newBufferWithLength:RING options:MTLResourceStorageModeShared];
    return true;
}
static id<MTLTexture> makeRT(int w, int h, MTLPixelFormat f) {
    MTLTextureDescriptor* d = [MTLTextureDescriptor texture2DDescriptorWithPixelFormat:f width:(NSUInteger)std::max(1, w) height:(NSUInteger)std::max(1, h) mipmapped:NO];
    d.usage = MTLTextureUsageRenderTarget | MTLTextureUsageShaderRead; d.storageMode = MTLStorageModePrivate; return [dev newTextureWithDescriptor:d];
}
static void upload(id<MTLTexture> t, int w, int h, int slices, const uint8_t* p, bool mips) {
    for (int i = 0; i < slices; i++) [t replaceRegion:MTLRegionMake2D(0, 0, (NSUInteger)w, (NSUInteger)h) mipmapLevel:0 slice:(NSUInteger)i withBytes:p + (size_t)i * w * h * 4 bytesPerRow:(NSUInteger)w * 4 bytesPerImage:(NSUInteger)w * h * 4];
    if (mips) { id<MTLCommandBuffer> c = [queue commandBuffer]; id<MTLBlitCommandEncoder> b = [c blitCommandEncoder]; [b generateMipmapsForTexture:t]; [b endEncoding]; [c commit]; }
}
namespace gfx {
const char* deviceName() { return devName.c_str(); }
Buf newBuf(const void* p, size_t n) {
    if (!n) return 0; id<MTLBuffer> b = [dev newBufferWithBytes:p length:n options:MTLResourceStorageModeShared];
    if (!freeIds.empty()) { uint32_t i = freeIds.back(); freeIds.pop_back(); bufs[i] = b; return i; } bufs.push_back(b); return (Buf)bufs.size() - 1;
}
void freeBuf(Buf b) { if (b && b < bufs.size() && bufs[b]) { bufs[b] = nil; freeIds.push_back(b); } } // command buffers keep their own reference
void setTerrainTex(int s, int layers, const uint8_t* p) {
    MTLTextureDescriptor* d = [MTLTextureDescriptor texture2DDescriptorWithPixelFormat:MTLPixelFormatRGBA8Unorm width:(NSUInteger)s height:(NSUInteger)s mipmapped:YES];
    d.textureType = MTLTextureType2DArray; d.arrayLength = (NSUInteger)layers; d.usage = MTLTextureUsageShaderRead; texTerrain = [dev newTextureWithDescriptor:d]; upload(texTerrain, s, s, layers, p, true);
}
void setUITex(int slotI, int w, int h, const uint8_t* p) {
    MTLTextureDescriptor* d = [MTLTextureDescriptor texture2DDescriptorWithPixelFormat:MTLPixelFormatRGBA8Unorm width:(NSUInteger)w height:(NSUInteger)h mipmapped:NO];
    d.usage = MTLTextureUsageShaderRead; texUI[slotI] = [dev newTextureWithDescriptor:d]; upload(texUI[slotI], w, h, 1, p, false);
}
// The pieces that a ray can reach get a second pipeline each, made the first time somebody turns ray tracing on, so that nobody else pays for it.
static id<MTLTexture> numbers(MTLTextureType type, MTLPixelFormat f, int w, int h, int d) { MTLTextureDescriptor* q = [[MTLTextureDescriptor alloc] init]; q.textureType = type; q.pixelFormat = f; q.width = (NSUInteger)w; q.height = (NSUInteger)h; q.depth = (NSUInteger)d; q.usage = MTLTextureUsageShaderRead; return [dev newTextureWithDescriptor:q]; }
bool traceReady(const uint8_t* shapes, const uint8_t* info) {
    if (traceState) return traceState == 1; traceState = 2; const std::string was = lastError; std::string src = std::string("#define RAYTRACE 1\n") + SH_MSL_HEAD + SH_COMMON + SH_MSL_MAIN; NSError* e = nil; id<MTLLibrary> lib = [dev newLibraryWithSource:[NSString stringWithUTF8String:src.c_str()] options:nil error:&e];
    if (!lib) { fprintf(stderr, "ray tracing: %s\n", e ? [[e localizedDescription] UTF8String] : "?"); return false; } const MTLPixelFormat H = MTLPixelFormatRGBA16Float;
    if (!makePipe(traced, lib, P_TERRAIN, @"terrain_vs", @"terrain_fs", H, true, 0) || !makePipe(traced, lib, P_FADE, @"terrain_vs", @"fade_fs", H, true, 0) || !makePipe(traced, lib, P_CUTOUT, @"terrain_vs", @"cutout_fs", H, true, 0) || !makePipe(traced, lib, P_WATER, @"terrain_vs", @"water_fs", H, true, 1) || !makePipe(traced, lib, P_ENTITY, @"entity_vs", @"entity_fs", H, true, 0) || !makePipe(traced, lib, P_GHOST, @"entity_vs", @"entity_fs", H, true, 1) || !makePipe(traced, lib, P_BOUNCE, @"full_vs", @"bounce_fs", H, false, 0)) { fprintf(stderr, "ray tracing: %s\n", lastError.c_str()); lastError = was; return false; }
    texVox = numbers(MTLTextureType3D, MTLPixelFormatRGBA8Uint, RT_SIDE * 16, RT_SIDE * 16, 128); texShape = numbers(MTLTextureType3D, MTLPixelFormatR8Uint, 256, 256, 16); texInfo = numbers(MTLTextureType2D, MTLPixelFormatRGBA8Uint, 256, 2, 1); if (!texVox || !texShape || !texInfo) return false;
    MTLRegion r = MTLRegionMake2D(0, 0, 256, 256); r.size.depth = 16; [texShape replaceRegion:r mipmapLevel:0 slice:0 withBytes:shapes bytesPerRow:256 bytesPerImage:256 * 256]; [texInfo replaceRegion:MTLRegionMake2D(0, 0, 256, 2) mipmapLevel:0 slice:0 withBytes:info bytesPerRow:1024 bytesPerImage:0]; traceState = 1; return true;
}
bool traceWorks() { return traceState != 2; }
void traceChunk(int cx, int cz, const uint8_t* b) { // goes in with the next frame's commands, as the chip may still be drawing the last one with what is there
    static id<MTLBuffer> none; if (!b && !none) { none = [dev newBufferWithLength:RT_CHUNK options:MTLResourceStorageModeShared]; memset([none contents], 0, RT_CHUNK); } chunksIn.push_back({(cz & (RT_SIDE - 1)) * RT_SIDE + (cx & (RT_SIDE - 1)), b ? [dev newBufferWithBytes:b length:RT_CHUNK options:MTLResourceStorageModeShared] : none});
}
bool begin(const Frame& f) {
    slot = (slot + 1) % 3; if (inflight[slot]) { [inflight[slot] waitUntilCompleted]; if ([inflight[slot] error]) lastError = [[[inflight[slot] error] localizedDescription] UTF8String]; inflight[slot] = nil; }
    ringPos = 0; frame = f; int w = gPlat.pxW, h = gPlat.pxH;
    static int cw, ch; const int sw = SHADOW_SIZE * (gPlat.nearShadows() ? 2 : 1); if (!rtDepth[T_SHADOW] || (int)[rtDepth[T_SHADOW] width] != sw) rtDepth[T_SHADOW] = makeRT(sw, SHADOW_SIZE, MTLPixelFormatDepth32Float);
    if (cw != w || ch != h) { cw = w; ch = h; const MTLPixelFormat H = MTLPixelFormatRGBA16Float; rtCol[T_SCENE] = makeRT(w, h, H); rtDepth[T_SCENE] = makeRT(w, h, MTLPixelFormatDepth32Float); rtCol[T_B0A] = makeRT(w / 4, h / 4, H); rtCol[T_B0B] = makeRT(w / 4, h / 4, H); rtCol[T_B1A] = makeRT(w / 16, h / 16, H); rtCol[T_B1B] = makeRT(w / 16, h / 16, H); rtCol[T_LDR] = rtCol[T_RA] = rtCol[T_RB] = nil; }
    if (!gPlat.rays) rtCol[T_RA] = rtCol[T_RB] = nil; else if (!rtCol[T_RA]) { rtCol[T_RA] = makeRT(w / 4, h / 4, MTLPixelFormatRGBA16Float); rtCol[T_RB] = makeRT(w / 4, h / 4, MTLPixelFormatRGBA16Float); }
    if (!gPlat.smooth) rtCol[T_LDR] = nil; else if (!rtCol[T_LDR]) rtCol[T_LDR] = makeRT(w, h, MTLPixelFormatBGRA8Unorm);
    cmd = [queue commandBuffer]; enc = nil; drawable = nil; tracing = f.rt.x > 0.5f && traceState == 1;
    if (!(tracing && f.rt.z > 0.5f)) rtCol[T_GA] = rtCol[T_GB] = nil; else if (!rtCol[T_GA]) { rtCol[T_GA] = makeRT(GATHER_W, GATHER_H, MTLPixelFormatRGBA16Float); rtCol[T_GB] = makeRT(GATHER_W, GATHER_H, MTLPixelFormatRGBA16Float); }
    if (!chunksIn.empty()) { id<MTLBlitCommandEncoder> b = [cmd blitCommandEncoder]; for (auto& q : chunksIn) [b copyFromBuffer:q.second sourceOffset:0 sourceBytesPerRow:16 * 4 sourceBytesPerImage:16 * 16 * 4 sourceSize:MTLSizeMake(16, 16, 128) toTexture:texVox destinationSlice:0 destinationLevel:0 destinationOrigin:MTLOriginMake((NSUInteger)(q.first % RT_SIDE * 16), (NSUInteger)(q.first / RT_SIDE * 16), 0)]; [b endEncoding]; chunksIn.clear(); }
    return true;
}
void target(Target t) {
    if (enc) { [enc endEncoding]; enc = nil; }
    MTLRenderPassDescriptor* rp = [MTLRenderPassDescriptor renderPassDescriptor];
    if (t == T_BACK && wantCap) { capW = gPlat.pxW; capH = gPlat.pxH; capTex = makeRT(capW, capH, MTLPixelFormatBGRA8Unorm); rp.colorAttachments[0].texture = capTex; }
    else if (t == T_BACK) { drawable = [layer nextDrawable]; if (!drawable) return; rp.colorAttachments[0].texture = drawable.texture; }
    else if (rtCol[t]) rp.colorAttachments[0].texture = rtCol[t];
    if (t != T_SHADOW) { rp.colorAttachments[0].loadAction = t == T_SCENE ? MTLLoadActionClear : MTLLoadActionDontCare; rp.colorAttachments[0].storeAction = MTLStoreActionStore; rp.colorAttachments[0].clearColor = MTLClearColorMake(0, 0, 0, 1); }
    if (rtDepth[t]) { rp.depthAttachment.texture = rtDepth[t]; rp.depthAttachment.loadAction = MTLLoadActionClear; rp.depthAttachment.clearDepth = 1.0; rp.depthAttachment.storeAction = t == T_SHADOW ? MTLStoreActionStore : MTLStoreActionDontCare; }
    enc = [cmd renderCommandEncoderWithDescriptor:rp];
    [enc setFrontFacingWinding:MTLWindingCounterClockwise]; [enc setVertexBytes:&frame length:sizeof frame atIndex:1]; [enc setFragmentBytes:&frame length:sizeof frame atIndex:1];
    if (t == T_SHADOW) { [enc setDepthBias:1.5f slopeScale:2.0f clamp:0.01f]; if (texTerrain) [enc setFragmentTexture:texTerrain atIndex:0]; }
    if (t == T_SCENE) { if (texTerrain) [enc setFragmentTexture:texTerrain atIndex:0]; [enc setFragmentTexture:rtDepth[T_SHADOW] atIndex:1]; }
    if (t == T_GA || t == T_GB) [enc setFragmentTexture:rtDepth[T_SHADOW] atIndex:1];
    if (tracing && (t == T_SCENE || t == T_GA || t == T_GB)) { [enc setFragmentTexture:texVox atIndex:9]; [enc setFragmentTexture:texShape atIndex:10]; [enc setFragmentTexture:texInfo atIndex:11]; [enc setFragmentTexture:texTerrain atIndex:12]; if (t == T_SCENE) [enc setFragmentTexture:rtCol[T_B1B] atIndex:13]; /* never leave a declared texture unbound; gathered() puts the real one there */ }
    if (t == T_BACK) { if (texUI[0]) [enc setFragmentTexture:texUI[0] atIndex:2]; if (texUI[1]) [enc setFragmentTexture:texUI[1] atIndex:3]; if (texUI[1]) [enc setFragmentTexture:texUI[2] ? texUI[2] : texUI[1] atIndex:8]; /* never leave a declared texture unbound */ }
}
void gathered(Target t) { if (enc && rtCol[t]) [enc setFragmentTexture:rtCol[t] atIndex:13]; }
void shadowPart(int i) { if (enc) [enc setViewport:(MTLViewport){(double)(i * SHADOW_SIZE), 0, (double)SHADOW_SIZE, (double)SHADOW_SIZE, 0, 1}]; }
static void state(Pipe p, const DrawU& d) {
    [enc setRenderPipelineState:tracing && traced[p] ? traced[p] : pipes[p]]; bool post = p >= P_BRIGHT || p == P_UI, blend = p == P_WATER || p == P_GHOST || p == P_PADD || p == P_PALPHA;
    [enc setDepthStencilState:post ? dsNone : p == P_XRAY ? dsHidden : (blend || p == P_SKY) ? dsRead : dsWrite]; [enc setCullMode:p == P_OUTLINE ? MTLCullModeFront : (p == P_TERRAIN || p == P_FADE || p == P_ENTITY || p == P_FAR || p == P_GHOST || p == P_XRAY) ? MTLCullModeBack : MTLCullModeNone];
    [enc setVertexBytes:&d length:sizeof d atIndex:2]; [enc setFragmentBytes:&d length:sizeof d atIndex:2];
}
void quads(Pipe p, Buf vb, int first, int n, const DrawU& d) {
    if (!enc || !vb || n <= 0 || !bufs[vb]) return; state(p, d); [enc setVertexBuffer:bufs[vb] offset:0 atIndex:0];
    [enc drawIndexedPrimitives:MTLPrimitiveTypeTriangle indexCount:(NSUInteger)n * 6 indexType:MTLIndexTypeUInt32 indexBuffer:quadIx indexBufferOffset:(NSUInteger)first * 24];
}
void quadsTemp(Pipe p, const void* v, size_t stride, int n, const DrawU& d) {
    size_t bytes = stride * 4 * (size_t)std::max(0, n); if (!enc || n <= 0 || n > (int)MAX_QUADS || ringPos + bytes > RING) return;
    memcpy((uint8_t*)[ring[slot] contents] + ringPos, v, bytes); state(p, d); [enc setVertexBuffer:ring[slot] offset:ringPos atIndex:0]; ringPos = (ringPos + bytes + 255) & ~(size_t)255;
    [enc drawIndexedPrimitives:MTLPrimitiveTypeTriangle indexCount:(NSUInteger)n * 6 indexType:MTLIndexTypeUInt32 indexBuffer:quadIx indexBufferOffset:0];
}
void fullscreen(Pipe p, const DrawU& d, Target a, Target b, Target c) {
    if (!enc) return; state(p, d); Target t[3] = {a, b, c}; for (int i = 0; i < 3; i++) if (t[i] != T_COUNT) [enc setFragmentTexture:rtCol[t[i]] atIndex:(NSUInteger)(4 + i)];
    [enc drawPrimitives:MTLPrimitiveTypeTriangle vertexStart:0 vertexCount:3];
}
void requestCapture() { wantCap = true; }
bool takeCapture(int& w, int& h, uint8_t*& rgba) {
    if (!capReady) return false; capReady = false; w = capW; h = capH; size_t n = (size_t)w * h * 4; rgba = (uint8_t*)malloc(n); memcpy(rgba, [capBuf contents], n); for (size_t i = 0; i < n; i += 4) std::swap(rgba[i], rgba[i + 2]); capBuf = nil; return true;
}
void end() { if (enc) { [enc endEncoding]; enc = nil; }
    if (wantCap && capTex) {
        size_t row = (size_t)capW * 4; capBuf = [dev newBufferWithLength:row * (size_t)capH options:MTLResourceStorageModeShared]; id<MTLBlitCommandEncoder> b = [cmd blitCommandEncoder];
        [b copyFromTexture:capTex sourceSlice:0 sourceLevel:0 sourceOrigin:MTLOriginMake(0, 0, 0) sourceSize:MTLSizeMake((NSUInteger)capW, (NSUInteger)capH, 1) toBuffer:capBuf destinationOffset:0 destinationBytesPerRow:row destinationBytesPerImage:row * (size_t)capH];
        [b endEncoding]; [cmd commit]; [cmd waitUntilCompleted]; inflight[slot] = cmd; cmd = nil; capTex = nil; wantCap = false; capReady = true; return;
    }
    if (drawable) [cmd presentDrawable:drawable]; [cmd commit]; inflight[slot] = cmd; cmd = nil; drawable = nil; }
}
