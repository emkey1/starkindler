# Writes linker stubs (.tbd) listing just the system symbols the game uses.
import os,sys
out=sys.argv[1]; os.makedirs(out,exist_ok=True)
T="[ x86_64-macos, arm64-macos, arm64e-macos ]"
def tbd(path,install,syms=(),classes=(),cur="1"):
    os.makedirs(os.path.dirname(path),exist_ok=True)
    s=f"--- !tapi-tbd\ntbd-version:     4\ntargets:         {T}\ninstall-name:    '{install}'\ncurrent-version: {cur}\ncompatibility-version: 1\nexports:\n  - targets:         {T}\n"
    if syms: s+="    symbols:         [ "+", ".join("'%s'"%x for x in syms)+" ]\n"
    if classes: s+="    objc-classes:    [ "+", ".join(classes)+" ]\n"
    open(path,"w").write(s+"...\n")
def fw(name,ver,syms=(),classes=()):
    tbd(f"{out}/Frameworks/{name}.framework/{name}.tbd",f"/System/Library/Frameworks/{name}.framework/Versions/{ver}/{name}",syms,classes)
objc="objc_getClass objc_msgSend objc_msgSendSuper objc_msgSendSuper2 objc_msgSend_stret objc_msgSend_fpret objc_alloc objc_allocWithZone objc_alloc_init objc_opt_new objc_opt_class objc_opt_self objc_opt_respondsToSelector objc_opt_isKindOfClass objc_retain objc_release objc_autorelease objc_storeStrong objc_retainAutorelease objc_autoreleaseReturnValue objc_retainAutoreleaseReturnValue objc_retainAutoreleasedReturnValue objc_claimAutoreleasedReturnValue objc_unsafeClaimAutoreleasedReturnValue objc_autoreleasePoolPush objc_autoreleasePoolPop objc_retainBlock objc_initWeak objc_storeWeak objc_loadWeak objc_loadWeakRetained objc_destroyWeak objc_moveWeak objc_copyWeak objc_getProperty objc_setProperty objc_setProperty_nonatomic objc_setProperty_nonatomic_copy objc_setProperty_atomic objc_enumerationMutation sel_registerName objc_terminate __objc_personality_v0 _objc_empty_cache _objc_empty_vtable objc_exception_throw objc_begin_catch objc_end_catch objc_ehtype_vtable OBJC_EHTYPE_id object_getClass class_getName".split()
regs=[f"objc_{o}_x{r}" for o in ("retain","release") for r in range(0,29)]
tbd(f"{out}/lib/libobjc.tbd","/usr/lib/libobjc.A.dylib",["_"+x for x in objc+regs],["NSObject"],"228")
fw("CoreFoundation","A",["___CFConstantStringClassReference","_CFRelease","_CFRetain"])
fw("Foundation","C",["_NSDefaultRunLoopMode","_NSLog"],"NSString NSArray NSDate NSError NSBundle NSProcessInfo NSNotification NSDictionary".split())
fw("AppKit","C",["_NSApp"],"NSApplication NSResponder NSWindow NSView NSEvent NSCursor NSScreen NSMenu NSMenuItem NSColor NSImage".split())
fw("Metal","A",["_MTLCreateSystemDefaultDevice"],"MTLTextureDescriptor MTLSamplerDescriptor MTLDepthStencilDescriptor MTLRenderPipelineDescriptor MTLRenderPassDescriptor MTLCompileOptions".split())
fw("QuartzCore","A",[],"CALayer CAMetalLayer".split())
fw("CoreGraphics","A",["_CGAssociateMouseAndMouseCursorPosition","_CGWarpMouseCursorPosition"])
fw("AudioToolbox","A",["_AudioQueueNewOutput","_AudioQueueAllocateBuffer","_AudioQueueEnqueueBuffer","_AudioQueueStart","_AudioQueueStop"])
