#!/usr/bin/env python3
"""Writes Xcode/Starkindler.xcodeproj from what is in src and mac, so that no file is forgotten.
The project is only there for the signed release (scripts/publish.sh); to build and run the game, ./build.sh is enough.
  tools/make_xcodeproj.py           write it          tools/make_xcodeproj.py --check    fail if it is out of date"""
import pathlib, sys
root = pathlib.Path(__file__).resolve().parent.parent; proj = root / "Xcode/Starkindler.xcodeproj"
APP, TEAM, BUNDLE, LOWEST = "Starkindler", "UYU5FM4LQ4", "io.github.emkey1.Starkindler", "12.0"
FRAMEWORKS = ["Cocoa", "CoreGraphics", "Metal", "QuartzCore", "AudioToolbox"]
KIND = {".cpp": "sourcecode.cpp.cpp", ".mm": "sourcecode.cpp.objcpp", ".h": "sourcecode.c.h", ".plist": "text.plist.xml", ".icns": "image.icns"}
sources = sorted(p.relative_to(root).as_posix() for p in [*root.glob("src/*.cpp"), *root.glob("mac/*.cpp"), *root.glob("mac/*.mm")]); headers = sorted(p.relative_to(root).as_posix() for p in [*root.glob("src/*.h"), *root.glob("mac/*.h")]); others = ["mac/Info.plist", "assets/Starkindler.icns"]

ids = {}
def i(what): return ids.setdefault(what, "5C0A%020X" % (len(ids) + 1)) # the same every time, so that the file only changes when the list does
def q(s): return s if s and all(c.isalnum() or c in "._/" for c in s) else '"' + s.replace("\\", "\\\\").replace('"', '\\"') + '"'
def obj(what, name, body): return f"\t\t{i(what)} /* {name} */ = {{\n" + "".join(f"\t\t\t{l}\n" for l in body) + "\t\t};\n"
def many(items): return ["(", *("\t" + x + "," for x in items), ");"]
def listed(key, items): m = many(items); return [f"{key} = {m[0]}", *m[1:]]
def base(p): return p.rsplit("/", 1)[-1]

common = {"ALWAYS_SEARCH_USER_PATHS": "NO", "CLANG_CXX_LANGUAGE_STANDARD": "c++20", "CLANG_CXX_LIBRARY": "libc++", "CLANG_ENABLE_OBJC_ARC": "YES", "ENABLE_USER_SCRIPT_SANDBOXING": "YES", "GCC_WARN_ABOUT_DEPRECATED_FUNCTIONS": "NO", "GCC_OPTIMIZATION_LEVEL": "2", "MACOSX_DEPLOYMENT_TARGET": LOWEST,
    "OTHER_CFLAGS": "-ffp-contract=off", "SDKROOT": "macosx", "USE_HEADERMAP": "NO"} # -ffp-contract=off: every build has to grow the same worlds. No header map: src has a math.h of its own
project = {"Debug": {**common, "DEBUG_INFORMATION_FORMAT": "dwarf", "ONLY_ACTIVE_ARCH": "YES"}, "Release": {**common, "ARCHS": "arm64 x86_64", "DEBUG_INFORMATION_FORMAT": "dwarf-with-dsym", "ONLY_ACTIVE_ARCH": "NO"}}
target = {"CODE_SIGN_IDENTITY": "Apple Development", "CODE_SIGN_STYLE": "Automatic", "COMBINE_HIDPI_IMAGES": "YES", "DEVELOPMENT_TEAM": TEAM, "ENABLE_HARDENED_RUNTIME": "YES", "GENERATE_INFOPLIST_FILE": "NO", "INFOPLIST_FILE": "$(SRCROOT)/../mac/Info.plist", "LD_RUNPATH_SEARCH_PATHS": "$(inherited) @executable_path/../Frameworks", "PRODUCT_BUNDLE_IDENTIFIER": BUNDLE, "PRODUCT_NAME": APP}

o = "// !$*UTF8*$!\n{\n\tarchiveVersion = 1;\n\tclasses = {\n\t};\n\tobjectVersion = 60;\n\tobjects = {\n"
def section(name, text):
    global o; o += f"\n/* Begin {name} section */\n{text}/* End {name} section */\n"
i("project"); i("target")
section("PBXBuildFile", "".join(f"\t\t{i('build ' + p)} /* {base(p)} in {k} */ = {{isa = PBXBuildFile; fileRef = {i('file ' + p)} /* {base(p)} */; }};\n" for k, ps in (("Sources", sources), ("Resources", ["assets/Starkindler.icns"])) for p in ps) + "".join(f"\t\t{i('build fw ' + f)} /* {f}.framework in Frameworks */ = {{isa = PBXBuildFile; fileRef = {i('fw ' + f)} /* {f}.framework */; }};\n" for f in FRAMEWORKS))
section("PBXFileReference", f"\t\t{i('product')} /* {APP}.app */ = {{isa = PBXFileReference; explicitFileType = wrapper.application; includeInIndex = 0; path = {APP}.app; sourceTree = BUILT_PRODUCTS_DIR; }};\n" + "".join(f"\t\t{i('file ' + p)} /* {base(p)} */ = {{isa = PBXFileReference; lastKnownFileType = {KIND['.' + p.rsplit('.', 1)[-1]]}; name = {q(base(p))}; path = {q('../' + p)}; sourceTree = SOURCE_ROOT; }};\n" for p in sources + headers + others) + "".join(f"\t\t{i('fw ' + f)} /* {f}.framework */ = {{isa = PBXFileReference; lastKnownFileType = wrapper.framework; name = {f}.framework; path = System/Library/Frameworks/{f}.framework; sourceTree = SDKROOT; }};\n" for f in FRAMEWORKS))
def phase(what, isa, name, files): return obj(what, name, [f"isa = {isa};", "buildActionMask = 2147483647;", *listed("files", files), "runOnlyForDeploymentPostprocessing = 0;"])
section("PBXFrameworksBuildPhase", phase("frameworks", "PBXFrameworksBuildPhase", "Frameworks", [f"{i('build fw ' + f)} /* {f}.framework in Frameworks */" for f in FRAMEWORKS]))
def group(what, name, kids, top=False): return obj(what, name or "Main", ["isa = PBXGroup;", *listed("children", [f"{i(k)} /* {n} */" for k, n in kids]), *([] if top else [f"name = {q(name)};"]), 'sourceTree = "<group>";'])
files = lambda d: [("file " + p, base(p)) for p in sorted(sources + headers + others) if p.startswith(d + "/")]
section("PBXGroup", group("main group", "", [("game group", "Game"), ("mac group", "Mac"), ("assets group", "Assets"), ("fw group", "Frameworks"), ("products", "Products")], True) + group("game group", "Game", files("src")) + group("mac group", "Mac", files("mac")) + group("assets group", "Assets", files("assets")) + group("fw group", "Frameworks", [("fw " + f, f + ".framework") for f in FRAMEWORKS]) + group("products", "Products", [("product", APP + ".app")]))
section("PBXNativeTarget", obj("target", APP, ["isa = PBXNativeTarget;", f'buildConfigurationList = {i("target configs")} /* Build configuration list for PBXNativeTarget "{APP}" */;', *listed("buildPhases", [f"{i('sources')} /* Sources */", f"{i('frameworks')} /* Frameworks */", f"{i('resources')} /* Resources */"]), *listed("buildRules", []), *listed("dependencies", []), f"name = {APP};", f"productName = {APP};", f"productReference = {i('product')} /* {APP}.app */;", 'productType = "com.apple.product-type.application";']))
section("PBXProject", obj("project", "Project object", ["isa = PBXProject;", "attributes = {", "\tBuildIndependentTargetsInParallel = 1;", "\tLastUpgradeCheck = 2700;", "\tTargetAttributes = {", f"\t\t{i('target')} = {{", "\t\t\tCreatedOnToolsVersion = 16.0;", "\t\t};", "\t};", "};", f'buildConfigurationList = {i("project configs")} /* Build configuration list for PBXProject "{APP}" */;', 'compatibilityVersion = "Xcode 15.0";', "developmentRegion = en;", "hasScannedForEncodings = 0;", *listed("knownRegions", ["en", "Base"]), f"mainGroup = {i('main group')};", f"productRefGroup = {i('products')} /* Products */;", 'projectDirPath = "";', 'projectRoot = "";', *listed("targets", [f"{i('target')} /* {APP} */"])]))
section("PBXResourcesBuildPhase", phase("resources", "PBXResourcesBuildPhase", "Resources", [f"{i('build assets/Starkindler.icns')} /* Starkindler.icns in Resources */"]))
section("PBXSourcesBuildPhase", phase("sources", "PBXSourcesBuildPhase", "Sources", [f"{i('build ' + p)} /* {base(p)} in Sources */" for p in sources]))
def config(what, name, settings): return obj(f"{what} {name}", name, ["isa = XCBuildConfiguration;", "buildSettings = {", *(f"\t{k} = {q(v)};" for k, v in sorted(settings.items())), "};", f"name = {name};"])
section("XCBuildConfiguration", config("project", "Debug", project["Debug"]) + config("project", "Release", project["Release"]) + config("target", "Debug", target) + config("target", "Release", target))
def configs(what, name): return obj(what + " configs", f'Build configuration list for {name} "{APP}"', ["isa = XCConfigurationList;", *listed("buildConfigurations", [f"{i(what + ' ' + c)} /* {c} */" for c in ("Debug", "Release")]), "defaultConfigurationIsVisible = 0;", "defaultConfigurationName = Release;"])
section("XCConfigurationList", configs("project", "PBXProject") + configs("target", "PBXNativeTarget"))
o += f"\t}};\n\trootObject = {i('project')} /* Project object */;\n}}\n"

ref = f'<BuildableReference BuildableIdentifier = "primary" BlueprintIdentifier = "{i("target")}" BuildableName = "{APP}.app" BlueprintName = "{APP}" ReferencedContainer = "container:{APP}.xcodeproj">\n{{}}</BuildableReference>'
def r(pad): return pad + ref.format(pad)
scheme = f'''<?xml version="1.0" encoding="UTF-8"?>
<Scheme LastUpgradeVersion = "2700" version = "1.7">
   <BuildAction parallelizeBuildables = "YES" buildImplicitDependencies = "YES">
      <BuildActionEntries>
         <BuildActionEntry buildForTesting = "NO" buildForRunning = "YES" buildForProfiling = "YES" buildForArchiving = "YES" buildForAnalyzing = "YES">
{r(" " * 12)}
         </BuildActionEntry>
      </BuildActionEntries>
   </BuildAction>
   <LaunchAction buildConfiguration = "Debug" selectedDebuggerIdentifier = "Xcode.DebuggerFoundation.Debugger.LLDB" selectedLauncherIdentifier = "Xcode.DebuggerFoundation.Launcher.LLDB" launchStyle = "0" useCustomWorkingDirectory = "NO" ignoresPersistentStateOnLaunch = "NO" debugDocumentVersioning = "YES" debugServiceExtension = "internal" allowLocationSimulation = "YES">
      <BuildableProductRunnable runnableDebuggingMode = "0">
{r(" " * 9)}
      </BuildableProductRunnable>
   </LaunchAction>
   <ProfileAction buildConfiguration = "Release" shouldUseLaunchSchemeArgsEnv = "YES" savedToolIdentifier = "" useCustomWorkingDirectory = "NO" debugDocumentVersioning = "YES">
   </ProfileAction>
   <AnalyzeAction buildConfiguration = "Debug">
   </AnalyzeAction>
   <ArchiveAction buildConfiguration = "Release" revealArchiveInOrganizer = "YES">
   </ArchiveAction>
</Scheme>
'''
want = {proj / "project.pbxproj": o, proj / f"xcshareddata/xcschemes/{APP}.xcscheme": scheme}
if "--check" in sys.argv:
    old = [p.relative_to(root).as_posix() for p, t in want.items() if not p.exists() or p.read_text() != t]
    if old: sys.exit("Out of date, run tools/make_xcodeproj.py: " + ", ".join(old))
    print(f"The Xcode project has all {len(sources)} source files.")
else:
    for p, t in want.items(): p.parent.mkdir(parents=True, exist_ok=True); p.write_text(t)
    print(f"Wrote {proj.relative_to(root)}, with {len(sources)} source files.")
