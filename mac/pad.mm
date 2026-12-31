// Game controllers, through Apple's GameController. It is asked by name while the game runs (as the menu in main.mm does), so building
// needs nothing more than before, and a Mac without it only goes without.
#import <Foundation/Foundation.h>
#include <dlfcn.h>
#include <objc/message.h>
#include <objc/runtime.h>
#include "../src/platform.h"
#include "pad.h"

static bool can(id o, const char* what) { return o && [o respondsToSelector:sel_registerName(what)]; }
static id get(id o, const char* what) { return can(o, what) ? ((id(*)(id, SEL))objc_msgSend)(o, sel_registerName(what)) : nil; }
static float value(id o) { return can(o, "value") ? ((float(*)(id, SEL))objc_msgSend)(o, sel_registerName("value")) : 0.0f; }
static bool pressed(id o) { return can(o, "isPressed") && ((bool(*)(id, SEL))objc_msgSend)(o, sel_registerName("isPressed")); }

void padPoll() {
    static bool tried = false; static id all = nil; if (!tried) { tried = true; dlopen("/System/Library/Frameworks/GameController.framework/GameController", RTLD_LAZY); all = (id)objc_getClass("GCController"); }
    Gamepad p; if (!all) { gPlat.pad = p; return; } NSArray* list = get(all, "controllers"); id best = nil, who = nil; id now = get(all, "current"); if (id g = get(now, "extendedGamepad")) { best = g; who = now; }
    for (NSUInteger i = 0; !best && i < [list count]; i++) if (id g = get([list objectAtIndex:i], "extendedGamepad")) { best = g; who = [list objectAtIndex:i]; }
    if (best) {
        p.on = true; NSString* kind = get(who, "productCategory"); if (kind && strstr([kind UTF8String], "Dual")) p.kind = 1; // DualShock 4, DualSense
        id l = get(best, "leftThumbstick"), r = get(best, "rightThumbstick"), d = get(best, "dpad"); p.lx = value(get(l, "xAxis")); p.ly = value(get(l, "yAxis")); p.rx = value(get(r, "xAxis")); p.ry = value(get(r, "yAxis")); p.lt = value(get(best, "leftTrigger")); p.rt = value(get(best, "rightTrigger"));
        id b[14] = {get(best, "buttonA"), get(best, "buttonB"), get(best, "buttonX"), get(best, "buttonY"), get(best, "leftShoulder"), get(best, "rightShoulder"), get(best, "buttonOptions"), get(best, "buttonMenu"), get(best, "leftThumbstickButton"), get(best, "rightThumbstickButton"), get(d, "up"), get(d, "down"), get(d, "left"), get(d, "right")};
        for (int i = 0; i < 14; i++) if (pressed(b[i])) p.buttons |= 1u << i;
    }
    gPlat.pad = p;
}
