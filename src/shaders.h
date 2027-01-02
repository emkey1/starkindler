// All shaders. SH_COMMON is written in a subset that compiles as both GLSL and Metal
// (each back end defines vec3, FP, FA and the texture macros first), so lighting, sky, fog
// and water are the same code everywhere. Only the entry points differ.
#pragma once

static const char* SH_COMMON = R"SH(
float hash1(vec3 p) { p = fract(p * 0.1031); p += dot(p, p.zyx + 31.32); return fract((p.x + p.y) * p.z); }
float vnoise(vec3 p) {
    vec3 i = floor(p), f = fract(p); f = f * f * (3.0 - 2.0 * f);
    return mix(mix(mix(hash1(i), hash1(i + vec3(1, 0, 0)), f.x), mix(hash1(i + vec3(0, 1, 0)), hash1(i + vec3(1, 1, 0)), f.x), f.y),
               mix(mix(hash1(i + vec3(0, 0, 1)), hash1(i + vec3(1, 0, 1)), f.x), mix(hash1(i + vec3(0, 1, 1)), hash1(i + vec3(1, 1, 1)), f.x), f.y), f.z);
}
float fbm(vec3 p) { return vnoise(p) * 0.5 + vnoise(p * 2.03 + 7.1) * 0.27 + vnoise(p * 4.1 + 3.7) * 0.15 + vnoise(p * 8.3 + 1.9) * 0.08; }

vec3 skyBase(FP vec3 d) {
    float y = max(d.y, 0.0);
    vec3 c = mix(F.horizon.rgb, F.zenith.rgb, 1.0 - pow(1.0 - y, 3.2));
    float s = max(dot(d, F.trueSun.xyz), 0.0);
    c += F.starCol.rgb * F.starCol.w * (pow(s, 6.0) * 0.16 + pow(s, 48.0) * 0.30) * (1.0 - 0.6 * y);
    return c;
}
vec3 bodyShade(FP int i, vec3 n, vec3 L, vec3 v) {
    vec4 A = F.bodyA[i], B = F.bodyB[i], C = F.bodyC[i];
    vec3 q = n * 2.3 + vec3(A.w, A.w * 1.7, A.w * 0.3);
    float h = fbm(q) + 0.12 * (fbm(q * 5.0) - 0.5);
    float land = smoothstep(C.w - 0.012, C.w + 0.012, h);
    vec3 surf = mix(A.rgb, B.rgb, smoothstep(C.w, C.w + 0.22, h));
    surf *= 0.8 + 0.5 * fbm(q * 9.0);
    vec3 sea = C.rgb * 0.55;
    vec3 c = mix(sea, surf, land);
    float ice = smoothstep(0.80, 0.9, abs(n.y) + 0.1 * h); c = mix(c, vec3(0.85, 0.9, 0.95), ice * 0.8);
    float cl = smoothstep(0.52, 0.72, fbm(n * 3.1 + vec3(F.camPos.w * 0.004, A.w, 2.0))); c = mix(c, vec3(0.95), cl * 0.55);
    float nl = dot(n, L); float lit = smoothstep(-0.12, 0.45, nl);
    c *= lit * 1.25 + 0.012;
    float rim = pow(1.0 - max(dot(n, -v), 0.0), 3.0);
    return c + C.rgb * rim * (lit * 1.1 + 0.02);
}
// Planets and moons are drawn analytically, both from the ground and in open space.
vec3 bodies(FP vec3 d, vec3 col, float haze) {
    vec3 star = F.trueSun.xyz * F.nebB.w;
    for (int i = 0; i < 6; i++) {
        vec4 P = F.bodyPos[i]; if (P.w <= 0.0) continue;
        vec3 L = normalize(star - P.xyz);
        float b = dot(d, P.xyz), c2 = dot(P.xyz, P.xyz) - b * b, r2 = P.w * P.w, dist = length(P.xyz);
        float rs = F.bodyB[i].w; vec4 ring = vec4(0.0); bool front = false;
        if (rs > 0.0) {
            vec3 rn = normalize(vec3(0.35, 1.0, 0.22)); float dn = dot(d, rn);
            float t = dot(P.xyz, rn) / (abs(dn) < 1e-4 ? 1e-4 : dn);
            if (t > 0.0) {
                float rr = length(d * t - P.xyz) / P.w;
                if (rr > 1.35 && rr < rs) { float k = vnoise(vec3(rr * 26.0, F.bodyA[i].w, 0.0)); ring = vec4(mix(F.bodyA[i].rgb, vec3(0.9, 0.85, 0.8), 0.5) * (0.35 + 0.65 * k), smoothstep(1.35, 1.45, rr) * smoothstep(rs, rs - 0.12, rr) * (0.25 + 0.6 * k)); }
                front = t < b;
            }
        }
        vec3 cc = col; float a = 0.0;
        if (b > 0.0) {
            if (c2 < r2) {
                float t = b - sqrt(r2 - c2); vec3 n = normalize(d * t - P.xyz);
                float aa = smoothstep(0.0, 0.004 * dist / P.w, 1.0 - sqrt(c2) / P.w);
                cc = bodyShade(FA i, n, L, d); a = aa;
            } else {
                float e = (sqrt(c2) - P.w) / P.w; vec3 n = normalize(d * b - P.xyz);
                col += F.bodyC[i].rgb * exp(-e * 22.0) * smoothstep(-0.3, 0.5, dot(n, L)) * 0.55 * (1.0 - haze);
            }
        }
        if (ring.a > 0.0 && !front) col = mix(col, mix(ring.rgb, col, haze), ring.a);
        if (a > 0.0) col = mix(col, mix(cc, col, haze * 0.85) + col * haze * 0.4, a);
        if (ring.a > 0.0 && front) col = mix(col, mix(ring.rgb, col, haze), ring.a);
    }
    return col;
}
// disc: 1 for the sky itself, 0 for its mirror in the water, which has a glint of the sun of its own and dimmer stars
vec3 skyAll(FP vec3 d, float disc) {
    vec3 c = skyBase(FA d);
    float up = smoothstep(-0.02, 0.10, d.y), space = F.nebA.w;
    float sv = F.zenith.w * max(up, space);
    if (space > 0.0) {
        float n = fbm(d * 2.6 + 4.0), m = fbm(d * 5.2 + n * 2.0 + 9.0);
        c += (F.nebA.rgb * smoothstep(0.38, 0.85, n) + F.nebB.rgb * smoothstep(0.42, 0.9, m) * 0.8) * space * (0.4 + m);
    }
    if (sv > 0.01) {
        for (int k = 0; k < 2; k++) {
            vec3 p = d * (k == 0 ? 90.0 : 210.0); vec3 g = floor(p); float h = hash1(g + 17.0 * float(k));
            if (h > (k == 0 ? 0.985 : 0.975)) {
                vec3 o = vec3(hash1(g + 3.1), hash1(g + 5.7), hash1(g + 9.3)) * 0.5 + 0.25;
                float r = length(p - g - o), tw = 0.75 + 0.25 * sin(F.camPos.w * 2.0 + h * 900.0);
                vec3 sc = mix(vec3(0.6, 0.75, 1.0), vec3(1.0, 0.8, 0.6), hash1(g + 1.3));
                c += sc * smoothstep(0.26, 0.02, r) * sv * (k == 0 ? 1.8 : 0.8) * tw * F.misc.z * (0.45 + 0.55 * disc);
            }
        }
    }
    float s = dot(d, F.trueSun.xyz);
    if (F.trueSun.w > 0.0 && disc > 0.5) {
        float a = acos(clamp(s, -1.0, 1.0)) / F.trueSun.w;
        c += F.starCol.rgb * (smoothstep(1.08, 0.92, a) * 14.0 + 0.9 * exp(-a * 0.9) + 0.25 * exp(-a * 0.22) * F.starCol.w) * max(up, space);
    }
    c = bodies(FA d, c, 1.0 - smoothstep(0.0, 0.25, d.y) * 0.55 - space);
    if (F.horizon.w > 0.0 && d.y > 0.015) {
        float t = (190.0 - F.camPos.y) / d.y;
        if (t > 0.0) {
            vec2 p = (F.camPos.xz + d.xz * t) * 0.0045 + vec2(F.camPos.w * 0.006, 0.0);
            float n = fbm(vec3(p.x, 1.7, p.y)) , cov = 1.0 - F.horizon.w * 0.75;
            float a = smoothstep(cov, cov + 0.16, n + 0.12) * smoothstep(0.015, 0.16, d.y);
            float thick = smoothstep(cov, cov + 0.35, n + 0.12);
            vec3 lit = (F.sunCol.rgb * 0.42 + F.ambCol.rgb * 0.7) * F.ambCol.w;
            c = mix(c, mix(lit, lit * 0.62, thick) + F.starCol.rgb * pow(max(s, 0.0), 12.0) * 0.35 * F.starCol.w, a * 0.9);
        }
    }
    return c;
}
vec3 skyFull(FP vec3 d) { return skyAll(FA d, 1.0); }
// Nothing in the distance is switched on or off: it dissolves, pixel by pixel in an even grain. how.x says what this is: 1 the detailed land, which
// goes where the land beyond takes over (F.misc.y); 2 the coarse form of that and 3 the fine one, which share out exactly the pixels that the detailed
// land leaves. The fine one ends at F.relief.y, and how.y says how much of it there is yet. how.z: how much of anything is missing.
bool gone(FP vec2 px, vec3 wp, vec3 how) {
    if (how.x < 0.5 && how.z <= 0.0) return false; float g = fract(52.9829189 * fract(dot(floor(px), vec2(0.06711056, 0.00583715)))); if (how.x < 0.5) return g < how.z;
    float d = length(wp.xz), t = smoothstep(max(F.misc.y - 28.0, F.misc.y * 0.5), F.misc.y, d); if (how.x < 1.5) return g < t;
    float k = t * (1.0 - how.y * (1.0 - smoothstep(F.relief.y - 40.0, F.relief.y, d))); return how.x < 2.5 ? g >= k * (1.0 - how.z) : g < k || g >= t;
}
vec3 applyFog(FP vec3 c, vec3 wp) {
    float dist = length(wp); vec3 d = wp / max(dist, 1e-3);
    float f = clamp((dist - F.fogP.x) / (F.fogP.y - F.fogP.x), 0.0, 1.0); f = f * f * (3.0 - 2.0 * f);
    float low = F.fogP.w * (1.0 - exp(-dist * 0.006)) * clamp(1.0 - (wp.y + F.camPos.y - 36.0) / 60.0, 0.0, 1.0);
    f = max(f, low);
    vec3 fc = mix(skyBase(FA normalize(vec3(d.x, max(d.y, 0.02), d.z))), F.fog.rgb, F.misc.x);
    return mix(c, fc, f);
}
// The shadow picture. With fine shadows it is two side by side: on the left the wide one, on the right one of the ground close by, four times
// as sharp (F.fog.w is 1 then). Each fades into the next at its edge.
float shadowTaps(SHTEX sh, vec3 p, vec2 t) { return (SHS(sh, p.xy + vec2(-0.6, -0.6) * t, p.z) + SHS(sh, p.xy + vec2(0.7, -0.5) * t, p.z) + SHS(sh, p.xy + vec2(-0.5, 0.7) * t, p.z) + SHS(sh, p.xy + vec2(0.6, 0.6) * t, p.z)) * 0.25; }
// Soft ones: first four looks tell whether what stands in the light is near or far, for a shadow gets softer with distance. Then ten looks go
// round in a circle of that size, turned a little for each small square of the ground. m and n are the light's view and the ground's own
// slope, so that a wide circle does not find the ground itself in its way. u is how much of the picture's width this view has.
float softTaps(SHTEX sh, mat4 m, vec3 p, vec3 n, vec3 cell, vec2 u) {
    vec3 row = vec3(m[0].x, m[1].x, m[2].x), k = (m * vec4(n, 0.0)).xyz; float per = length(row) * 0.5, deep = 1.0 / 440.0; // per: a block's width in the picture; deep: a block's depth
    vec2 slope = vec2(0.0); if (abs(k.z) > 1e-5) slope = clamp(-k.xy * (deep * deep / (4.0 * per * per)) * 2.0 / k.z, vec2(-0.5), vec2(0.5)); slope.y = -slope.y;
    float turn = hash1(cell) * 6.2832, far_ = 0.0, near_ = 0.0;
    for (int i = 0; i < 4; i++) { float a = turn + float(i) * 1.5708; vec2 d = vec2(cos(a), sin(a)) * per * 0.30; float z = p.z + dot(d, slope); far_ += 1.0 - SHS(sh, p.xy + d * u, z - 5.0 * deep); near_ += 1.0 - SHS(sh, p.xy + d * u, z - 1.5 * deep); }
    float wide = per * (0.05 + 0.09 * min(near_ * 0.5, 1.0) + 0.22 * min(far_ * 0.5, 1.0)), s = 0.0;
    for (int i = 0; i < 10; i++) { float a = turn + float(i) * 2.39996, r = sqrt((float(i) + 0.5) / 10.0) * wide; vec2 d = vec2(cos(a), sin(a)) * r; s += SHS(sh, p.xy + d * u, p.z + dot(d, slope)); }
    return s / 10.0;
}
#ifdef RAYTRACE
// Ray tracing. The blocks round you are kept in a picture with depth (gfx::blocksNear), and a ray walks through it from block to block, over empty
// air in long steps. It needs no special chip, so the Mac and a browser do exactly the same. Every spot of a block's picture has its own fixed
// scatter of rays: nothing flickers. What a block holds: its id, its light (sky and lamps), what it is to a ray, how far the next thing is.
struct TraceT { float t, far_; vec3 n; int id, layer; }; // t below 0: nothing in the way, and the ray left what is known after far_
vec3 faceUV(vec3 f, vec3 n) { // where on a block's picture a point of its side lies (and the third number is not used)
    if (n.x > 0.5) return vec3(1.0 - f.z, 1.0 - f.y, 0.0); if (n.x < -0.5) return vec3(f.z, 1.0 - f.y, 0.0); if (n.y > 0.5) return vec3(f.x, f.z, 0.0);
    if (n.y < -0.5) return vec3(f.x, 1.0 - f.z, 0.0); if (n.z > 0.5) return vec3(f.x, 1.0 - f.y, 0.0); return vec3(1.0 - f.x, 1.0 - f.y, 0.0);
}
int layerOf(RTP int id, vec3 n) { uvec4 k = INF(id); return n.y > 0.5 ? int(k.x) : n.y < -0.5 ? int(k.z) : int(k.y); }
bool inBox(FP vec3 o) { return o.x > F.rtBox.x && o.z > F.rtBox.y && o.x < F.rtBox.z && o.z < F.rtBox.w && o.y > 0.0 && o.y < 128.0; }
vec3 safeDir(vec3 d) { return vec3(abs(d.x) < 1e-5 ? 1e-5 : d.x, abs(d.y) < 1e-5 ? 1e-5 : d.y, abs(d.z) < 1e-5 ? 1e-5 : d.z); }
// Through the small boxes of a machine, or a plant: 16 steps to a block. x is how far, below 0 for a miss, and y what it is made of; z the side it came in by.
vec4 traceShape(RTP int id, vec3 o, vec3 d, vec3 inv, float t0, vec3 n0) {
    vec3 q = clamp((o + d * t0) * 16.0, vec3(0.001), vec3(15.999)); ivec3 c = ivec3(floor(q)), g = ivec3(d.x > 0.0 ? 1 : 0, d.y > 0.0 ? 1 : 0, d.z > 0.0 ? 1 : 0); float t = 0.0, side = abs(n0.x) > 0.5 ? 0.0 : abs(n0.y) > 0.5 ? 1.0 : 2.0;
    for (int i = 0; i < 46; i++) {
        int k = SHAPE(id, c); if (k > 0) return vec4(t0 + t / 16.0, float(k - 1), side, 0.0);
        vec3 e = (vec3(c + g) - q) * inv; if (e.x <= e.y && e.x <= e.z) { t = e.x; c.x += g.x * 2 - 1; side = 0.0; } else if (e.y <= e.z) { t = e.y; c.y += g.y * 2 - 1; side = 1.0; } else { t = e.z; c.z += g.z * 2 - 1; side = 2.0; }
        if (c.x < 0 || c.y < 0 || c.z < 0 || c.x > 15 || c.y > 15 || c.z > 15) break;
    }
    return vec4(-1.0, 0.0, 0.0, 0.0);
}
// o is a place in the world. wet: water stops the ray too, as it must for a mirror and must not for a shadow.
TraceT trace(FP RTP vec3 o, vec3 dir, float most, int steps, bool wet) {
    vec3 d = safeDir(dir), inv = 1.0 / d; ivec3 c = ivec3(floor(o)), g = ivec3(d.x > 0.0 ? 1 : 0, d.y > 0.0 ? 1 : 0, d.z > 0.0 ? 1 : 0), lo = ivec3(int(F.rtBox.x), 0, int(F.rtBox.y)), hi = ivec3(int(F.rtBox.z), 128, int(F.rtBox.w));
    TraceT r; r.t = -1.0; r.far_ = 0.0; r.n = vec3(0.0, 1.0, 0.0); r.id = 0; r.layer = 0; float t = 0.0; vec3 n = vec3(0.0);
    for (int i = 0; i < steps; i++) {
        if (t > most || c.x < lo.x || c.y < lo.y || c.z < lo.z || c.x >= hi.x || c.y >= hi.y || c.z >= hi.z) break;
        uvec4 v = VOX(c); int kind = int(v.z), D = kind == 0 ? max(int(v.w), 1) : 1;
        vec3 e = (vec3(c + g * D + (1 - g) * (1 - D)) - o) * inv; int ax = e.x <= e.y && e.x <= e.z ? 0 : e.y <= e.z ? 1 : 2; float out_ = ax == 0 ? e.x : ax == 1 ? e.y : e.z;
        vec3 m = ax == 0 ? vec3(-sign(d.x), 0.0, 0.0) : ax == 1 ? vec3(0.0, -sign(d.y), 0.0) : vec3(0.0, 0.0, -sign(d.z));
        if (kind == 1) { if (i > 0) { r.t = t; r.n = n; r.id = int(v.x); r.layer = layerOf(RTA r.id, n); return r; } }
        else if (kind == 2) { // glass and leaves: the side it comes in by, and the one it goes out by
            if (i > 0) { int l = layerOf(RTA int(v.x), n); if (PIC(faceUV(o + d * t - vec3(c), n), l).a > 0.5) { r.t = t; r.n = n; r.id = int(v.x); r.layer = l; return r; } }
            int l2 = layerOf(RTA int(v.x), -m); if (i > 0 && PIC(faceUV(o + d * out_ - vec3(c), -m), l2).a > 0.5) { r.t = out_; r.n = m; r.id = int(v.x); r.layer = l2; return r; }
        } else if ((kind == 3 && (i > 0 || !wet)) || (kind == 4 && i > 0)) {
            vec4 k = traceShape(RTA int(v.x), o - vec3(c), d, inv, t, n); if (k.x >= 0.0) { r.t = k.x; r.id = int(v.x); r.layer = int(k.y); r.n = k.z < 0.5 ? vec3(-sign(d.x), 0.0, 0.0) : k.z < 1.5 ? vec3(0.0, -sign(d.y), 0.0) : vec3(0.0, 0.0, -sign(d.z)); return r; }
        } else if (kind == 5 && wet && i > 0) { // its surface lies a little below the top of its block
            float y = o.y + d.y * t - float(c.y); if (y < 0.875) { r.t = t; r.n = n; r.id = int(v.x); return r; } float s = (float(c.y) + 0.875 - o.y) * inv.y; if (d.y < 0.0 && s < out_) { r.t = s; r.id = int(v.x); return r; }
        }
        ivec3 w = clamp(ivec3(floor(o + d * out_)), c - (D - 1), c + (D - 1)); if (ax == 0) w.x = c.x + (g.x * 2 - 1) * D; else if (ax == 1) w.y = c.y + (g.y * 2 - 1) * D; else w.z = c.z + (g.z * 2 - 1) * D;
        c = w; t = out_; n = m;
    }
    r.far_ = t; return r;
}
// 1 where the light comes through. Past the blocks that are known the wide shadow picture goes on with it.
float sunRay(FP RTP SHTEX sh, vec3 wp, vec3 d, int steps) {
    TraceT r = trace(FA RTA wp + F.camPos.xyz, d, 200.0, steps, false); if (r.t >= 0.0) return 0.0; vec3 e = wp + d * (r.far_ + 0.5); if (e.y + F.camPos.y > 127.0) return 1.0;
    vec4 q = F.shadowVP * vec4(e, 1.0); if (max(abs(q.x), abs(q.y)) > 0.995 || q.z > 1.0) return 1.0; return SHS(sh, vec2((q.x * 0.5 + 0.5) * 0.5, 0.5 - q.y * 0.5), q.z - 0.0006);
}
vec3 besideOf(vec3 n) { return normalize(cross(n, abs(n.y) > 0.9 ? vec3(1.0, 0.0, 0.0) : vec3(0.0, 1.0, 0.0))); }
vec3 spotOf(FP vec3 wp, vec3 n) { return floor((wp + F.camPos.xyz) * 16.0 + n * 0.5); }
float tracedShadow(FP RTP SHTEX sh, vec3 wp, vec3 n) {
    vec3 d = F.sunDir.xyz; if (dot(n, d) <= 0.0 && dot(n, n) > 0.5) return 0.0; vec3 o = wp + n * 0.02; float s = 0.0;
    if (F.rt.w > 0.5) { // the sun is a disc, so a shadow gets softer the further it falls
        vec3 a = besideOf(d), b = cross(d, a); float turn = hash1(spotOf(FA wp, n)) * 6.2832;
        for (int i = 4; i >= 0; i--) { if (i == 1 && (s < 0.5 || s > 2.5)) { s = s > 2.5 ? 5.0 : 0.0; break; } /* the three widest agree */ float k = turn + float(i) * 2.39996, r = sqrt((float(i) + 0.5) / 5.0) * 0.035; s += sunRay(FA RTA sh, o, normalize(d + a * (cos(k) * r) + b * (sin(k) * r)), 72); } s *= 0.2;
    } else s = sunRay(FA RTA sh, o, d, 96);
    if (s > 0.0) { vec4 q = F.shadowVP2 * vec4(wp + n * 0.03, 1.0); float e = max(abs(q.x), abs(q.y)); if (e < 0.99 && q.z < 1.0) s *= mix(shadowTaps(sh, vec3(q.x * 0.25 + 0.75, 0.5 - q.y * 0.5, q.z - 0.00015), vec2(0.5, 1.0) / 2048.0), 1.0, smoothstep(0.84, 0.99, e)); } // people, creatures and ships: the near picture has only those in it now
    return s;
}
#endif
float shadowAt(FP RTP SHTEX sh, vec3 wp, vec3 n) {
#ifdef RAYTRACE
    if (F.rt.x > 0.5 && inBox(FA wp + n * 0.05 + F.camPos.xyz)) return tracedShadow(FA RTA sh, wp, n);
#endif
    float two = F.fog.w, k = 1.0, s = 1.0, e; vec2 t = vec2(1.0 / (1.0 + two), 1.0) / 2048.0; vec4 q;
    if (two > 0.5) {
        q = F.shadowVP2 * vec4(wp + n * 0.03, 1.0); e = max(abs(q.x), abs(q.y));
        if (e < 0.99 && q.z < 1.0) { vec3 p = vec3(q.x * 0.25 + 0.75, 0.5 - q.y * 0.5, q.z - 0.00015); if (F.fx.w > 0.5) s = softTaps(sh, F.shadowVP2, p, n, floor((wp + F.camPos.xyz) * 16.0 + n * 0.5), vec2(0.5, 1.0)); else s = shadowTaps(sh, p, t); k = smoothstep(0.84, 0.99, e); if (k <= 0.0) return s; }
    }
    q = F.shadowVP * vec4(wp + n * 0.07, 1.0); e = max(abs(q.x), abs(q.y)); if (e > 0.995 || q.z > 1.0) return mix(s, 1.0, k);
    vec3 w = vec3((q.x * 0.5 + 0.5) / (1.0 + two), 0.5 - q.y * 0.5, q.z - 0.0006); float far_;
    if (two < 0.5 && F.fx.w > 0.5) far_ = softTaps(sh, F.shadowVP, w, n, floor((wp + F.camPos.xyz) * 16.0 + n * 0.5), vec2(1.0)); else far_ = shadowTaps(sh, w, t);
    return mix(s, mix(far_, 1.0, smoothstep(0.82, 0.99, e)), k);
}
vec3 skyLight(FP vec3 n, float sky, float ao) { return F.ambCol.rgb * (0.72 + 0.28 * n.y) * (sky * sky * 0.96 + 0.04) * (0.35 + 0.65 * ao); }
vec3 lightWith(FP vec3 n, vec3 wp, float sky, float blk, float ao, float sh, vec3 around) { // around: what comes from everywhere else than the sun, lamps and your own light
    float nl = max(dot(n, F.sunDir.xyz), 0.0);
    vec3 L = F.sunCol.rgb * nl * mix(1.0, sh, F.sunDir.w) * smoothstep(0.15, 0.75, sky);
    L += around;
    float b2 = blk * blk; L += vec3(1.0, 0.72, 0.42) * (b2 * b2 * 0.85 + b2 * 0.32) * (0.5 + 0.5 * ao);
    float lr = length(wp) / max(F.lamp.w, 0.1); L += F.lamp.rgb * max(1.0 - lr, 0.0) * (0.45 + 0.55 * max(dot(n, -normalize(wp)), 0.0)) * (0.4 + 0.6 * ao);
    return L + 0.010;
}
vec3 lightAt(FP vec3 n, vec3 wp, float sky, float blk, float ao, float sh) { return lightWith(FA n, wp, sky, blk, ao, sh, skyLight(FA n, sky, ao)); }
#ifdef RAYTRACE
// How the thing a ray has met looks from there: its own picture, the light it stands in and its own shadow. glow: whether it may shine by itself
vec3 metBy(FP RTP SHTEX sh, TraceT r, vec3 wp, vec3 d, float glow) {
    vec3 p = wp + d * r.t, w = p + F.camPos.xyz, f = w - floor(w - r.n * 0.01); ivec3 c = ivec3(floor(w + r.n * 0.02)); uvec4 k = INF(r.id); uint l = 240u; if (c.y < 128) l = VOX(c).y; float sky = float(l >> 4u) / 15.0, blk = float(l & 15u) / 15.0, s = 0.0;
    if (int(k.w) == 5) { if (F.water.w > 1.0) return F.water.rgb * 1.6; return F.water.rgb * lightAt(FA r.n, p, sky, blk, 1.0, 1.0) + skyBase(FA reflect(d, r.n)) * 0.25 * sky; }
    if (sky > 0.1 && dot(r.n, F.sunDir.xyz) > 0.0) s = sunRay(FA RTA sh, p + r.n * 0.02, F.sunDir.xyz, 48);
    vec4 t = PIC(int(k.w) == 4 ? vec3((f.x - 0.1) / 0.8, 1.0 - f.y / 0.95, 0.0) : faceUV(f, r.n), r.layer); vec3 al = t.rgb * 0.96; al *= al; float e = float(INF2(r.id).x) / 255.0; if (e > 0.03 && e < 0.045) e = 0.17 * (1.0 - smoothstep(0.12, 0.70, F.sunCol.w));
    return al * lightAt(FA r.n, p, sky, blk, 1.0, s) + al * e * 5.0 * t.a * glow;
}
// What a mirror shows in the direction d; none is what it shows where there is nothing but sky.
vec3 mirrored(FP RTP SHTEX sh, vec3 wp, vec3 d, vec3 none) { TraceT r = trace(FA RTA wp + F.camPos.xyz, d, 90.0, 80, true); if (r.t < 0.0) return none; return applyFog(FA metBy(FA RTA sh, r, wp, d, 1.0), wp + d * r.t); }
// Light that has bounced. Every open cell near you that touches something keeps what light comes to it from each of six sides (T_GA and T_GB in gfx.h), and
// gathers it over many frames, two rays at a time. So it is smooth, costs the same however large the picture is, and follows a change within a second.
ivec3 sideCell(FP vec2 px) { int x = int(px.x) & 511, y = int(px.y) & 255; ivec3 s = ivec3(x & 63, (y >> 6) * 8 + (x >> 6), y & 63), lo = ivec3(floor(F.rtG.xyz + 0.5)); return lo + ((s - lo) & ivec3(63, 31, 63)); } // which cell of the world a spot of that picture stands for
ivec2 sideSpot(ivec3 c, int side) { return ivec2((c.x & 63) + (c.y & 7) * 64 + (side & 1) * 512, (c.z & 63) + ((c.y & 31) >> 3) * 64 + (side >> 1) * 256); }
bool inCells(ivec3 c, vec3 from) { ivec3 k = c - ivec3(floor(from + 0.5)); return k.x >= 0 && k.y >= 0 && k.z >= 0 && k.x < 64 && k.y < 32 && k.z < 64; }
vec4 gather(FP RTP SHTEX sh, TEX2 last, vec2 uv) {
    vec2 px = floor(uv * vec2(1024.0, 768.0)); int side = int(px.x) / 512 + int(px.y) / 256 * 2; ivec3 c = sideCell(FA px); vec3 w = vec3(c) + 0.5; if (!inBox(FA w)) return vec4(0.0);
    uvec4 v = VOX(c); if (int(v.z) == 1 || int(v.w) > 1) return vec4(0.0); // stone, or the middle of the air
    vec3 n = side == 0 ? vec3(1.0, 0.0, 0.0) : side == 1 ? vec3(-1.0, 0.0, 0.0) : side == 2 ? vec3(0.0, 1.0, 0.0) : side == 3 ? vec3(0.0, -1.0, 0.0) : side == 4 ? vec3(0.0, 0.0, 1.0) : vec3(0.0, 0.0, -1.0);
    vec3 a = besideOf(n), b = cross(n, a), g = vec3(0.0), o = w - F.camPos.xyz; float sky = float(v.y >> 4u) / 15.0, h = hash1(w), h2 = hash1(w + 41.7);
    for (int i = 0; i < 2; i++) {
        float k = F.rtG.w * 2.0 + float(i), u = fract(h + k * 0.7548777), t = 6.2831853 * fract(h2 + k * 0.5698403), r = sqrt(u); vec3 d = normalize(a * (cos(t) * r) + b * (sin(t) * r) + n * sqrt(1.0 - u));
        TraceT q = trace(FA RTA w, d, 24.0, 30, true); if (q.t < 0.0) g += F.ambCol.rgb * (0.80 + 0.28 * d.y) * (sky * sky * 0.96 + 0.04); else g += min(metBy(FA RTA sh, q, o, d, 0.35), vec3(1.5));
    }
    g *= 0.5; vec4 was = vec4(0.0); if (F.rtP.w > 0.5 && inCells(c, F.rtP.xyz)) was = TF(last, sideSpot(c, side)); float many = min(was.a + 1.0, 64.0); return vec4(mix(was.rgb, g, 1.0 / many), many);
}
vec3 bounced(FP RTP TEX2 bnc, vec3 wp, vec3 n, float sky, float ao) {
    vec3 was = skyLight(FA n, sky, ao), w = wp + F.camPos.xyz + n * 0.5, e = w - F.rtG.xyz; float k = min(min(min(e.x, 64.0 - e.x), min(e.z, 64.0 - e.z)) / 8.0, min(e.y, 32.0 - e.y) / 4.0) - 0.25; if (k <= 0.0) return was;
    int side = abs(n.x) > 0.7 ? (n.x > 0.0 ? 0 : 1) : abs(n.y) > 0.7 ? (n.y > 0.0 ? 2 : 3) : n.z > 0.0 ? 4 : 5; vec3 q = w - 0.5, f = fract(q); ivec3 c = ivec3(floor(q)); vec4 s = vec4(0.0);
    for (int i = 0; i < 8; i++) { ivec3 m = ivec3(i & 1, (i >> 1) & 1, i >> 2); vec3 z = mix(1.0 - f, f, vec3(m)); float much = z.x * z.y * z.z; if (much < 0.002) continue; vec4 t = TF(bnc, sideSpot(c + m, side)); if (t.a > 0.5) s += vec4(t.rgb, 1.0) * much; }
    if (s.a < 0.01) return was; return mix(was, max(s.rgb / s.a * (0.55 + 0.45 * ao), was * 0.55), min(k, 1.0)); // never much darker than without, so that whatever comes at you is as easy to see
}
#endif
// How a block looks in its light: al is its colour, n0 the way its face looks and n the same with the relief in it. lit: sky, lamps, corners, and
// last what it is made of: above 0 how much it shines, -1 a leaf or a plant, which lets the sun through.
vec3 blockShade(FP RTP RTB SHTEX shm, vec3 al, vec3 n0, vec3 n, vec3 wp, vec4 lit) {
    float sky = lit.x, sh = 0.0; if (sky > 0.1) sh = shadowAt(FA RTA shm, wp, n0); vec3 around = skyLight(FA n, sky, lit.z);
#ifdef RAYTRACE
    if (F.rt.z > 0.5) around = bounced(FA RTA bnc, wp, n0, sky, lit.z);
#endif
    vec3 c = al * lightWith(FA n, wp, sky, lit.y, lit.z, sh, around), v = normalize(wp); float open = smoothstep(0.15, 0.75, sky);
    if (lit.w > 0.01 && F.fx.y > 0.5) {
        float g = lit.w, face = max(dot(n, -v), 0.0), lr = length(wp) / max(F.lamp.w, 0.1); vec3 r = reflect(v, n);
        c += F.sunCol.rgb * pow(max(dot(r, F.sunDir.xyz), 0.0), 20.0 + 130.0 * g) * g * 1.5 * sh * open;
        vec3 mirror = skyBase(FA vec3(r.x, abs(r.y), r.z)) * sky * sky * lit.z; float much = 0.04 + 0.5 * pow(1.0 - face, 5.0);
#ifdef RAYTRACE
        if (F.rt.y > 0.5 && g > 0.3 && length(wp) < 48.0 && inBox(FA wp + n0 * 0.05 + F.camPos.xyz)) { vec3 rr = reflect(v, normalize(n0 + (n - n0) * 0.25)); if (dot(rr, n0) > 0.0) { mirror = mirrored(FA RTA shm, wp + n0 * 0.02, rr, mirror); much = 0.10 + 0.7 * pow(1.0 - face, 4.0); } }
#endif
        c += mirror * much * g;
        c += F.lamp.rgb * pow(face, 60.0) * g * 0.35 * max(1.0 - lr, 0.0);
    } else if (lit.w < -0.5 && F.fx.x > 0.5 && sky > 0.2) {
        float to = max(dot(v, F.sunDir.xyz), 0.0), k = 0.12 + 0.88 * to * to * to;
        if (n0.y < 0.5 && dot(n0, F.sunDir.xyz) < 0.1) sh = shadowAt(FA RTA shm, wp + F.sunDir.xyz * 1.45, F.sunDir.xyz); // the side turned away from the sun: does the light reach the other side of the leaf?
        c += sqrt(al) * al * F.sunCol.rgb * vec3(1.15, 1.05, 0.55) * k * sh * open * 1.5;
    }
    return c;
}
// Relief: brighter spots of a block's picture stand out and darker ones lie deeper. h is the brightness here, hx and hy that of the next spot along
// and down. Which way those lie in the world follows from how both change from pixel to pixel.
vec3 reliefAt(vec3 n, vec3 wp, vec2 uv, float h, float hx, float hy) {
    float k = 1.1 * (1.0 - smoothstep(9.0, 26.0, length(wp))); if (k <= 0.0) return n;
    vec3 p1 = DDX(wp), p2 = DDY(wp); vec2 u1 = DDX(uv), u2 = DDY(uv); vec3 a = cross(p2, n), b = cross(n, p1); float s = dot(n, cross(p1, p2)) < 0.0 ? -k : k;
    vec3 T = a * u1.x + b * u2.x, B = a * u1.y + b * u2.y; float t = max(length(T), length(B)); if (t < 1e-12) return n;
    return normalize(n - (T * (hx - h) + B * (hy - h)) * (s / t));
}
vec3 waterShade(FP RTP SHTEX shm, vec3 wp, vec3 n0, float sky, float blk, float sh) {
    vec3 w = wp + F.camPos.xyz; float t = F.camPos.w;
    vec3 v = normalize(wp);
    float a = vnoise(vec3(w.xz * 0.55 + vec2(t * 0.35, t * 0.2), t * 0.3)), b = vnoise(vec3(w.xz * 0.9 - vec2(t * 0.3, t * 0.42), t * 0.4 + 9.0));
    float fade = 1.0 / (1.0 + dot(wp, wp) * 0.0006);
    vec3 n = n0.y > 0.5 ? normalize(vec3((a - 0.5) * 0.35 * fade, 1.0, (b - 0.5) * 0.35 * fade)) : n0;
    if (F.water.w > 1.0) { // molten or glowing fluid
        float k = fbm(vec3(w.xz * 0.35, t * 0.12)); return F.water.rgb * (0.35 + 2.6 * smoothstep(0.35, 0.75, k));
    }
    float fr = 0.04 + 0.96 * pow(1.0 - max(dot(n, -v), 0.0), 5.0);
    vec3 r = reflect(v, n); r.y = abs(r.y);
    vec3 body = F.water.rgb * (F.sunCol.rgb * 0.45 * max(F.sunDir.y, 0.0) * mix(1.0, sh, 0.5) + F.ambCol.rgb * 0.8 + 0.01) * (sky * sky);
    vec3 spec = F.sunCol.rgb * pow(max(dot(r, F.sunDir.xyz), 0.0), 220.0) * 5.0 * sh * sky;
    // seen from right above, clear water reflects next to nothing: whatever lights the ground lights it too, and ripples run over it, so that a puddle in a hole never passes for dark ground
    vec3 L = lightAt(FA n0, wp, sky, blk, 1.0, sh); body = max(body, F.water.rgb * L * 0.9);
    if (n0.y > 0.5) {
        float c = vnoise(vec3(w.xz * 2.3 + vec2(t * 0.25, -t * 0.2), t * 0.45)), d = vnoise(vec3(w.xz * 3.1 - vec2(t * 0.2, t * 0.3), t * 0.4 + 5.0));
        float line = 1.0 - smoothstep(0.0, 0.10, abs(c - d)); body += (F.water.rgb * 1.1 + 0.02 + line * 0.09) * L * max(1.0 - length(wp) / 28.0, 0.0);
    }
    vec3 above; if (F.fx.z > 0.5 && sky > 0.2 && F.misc.x < 0.5) above = skyAll(FA normalize(r), 0.0); else above = skyBase(FA r); above *= 0.2 + 0.8 * sky;
#ifdef RAYTRACE
    if (F.rt.y > 0.5 && F.misc.x < 0.5 && n0.y > 0.5 && inBox(FA wp + F.camPos.xyz)) above = mirrored(FA RTA shm, wp + n0 * 0.01, normalize(mix(reflect(v, n0), r, 0.3)), above);
#endif
    return mix(body, above, fr * 0.85) + spec;
}
float waterAlpha(FP vec3 wp) { if (F.water.w > 1.0) return 1.0; float f = pow(1.0 - abs(normalize(wp).y), 3.0); return mix(F.water.w, 0.97, f); }
// The mood of a world and of the time of day: one tint for the dark parts and one for the bright ones, how rich the colours are, and a little contrast.
vec3 gradeAt(FP vec3 c) {
    float l = dot(c, vec3(0.3, 0.6, 0.1)); c = mix(vec3(l), c, F.gradeA.w) * mix(F.gradeA.rgb, F.gradeB.rgb, smoothstep(0.05, 0.75, l)); c = clamp(c, 0.0, 1.0);
    return mix(c, c * c * (3.0 - 2.0 * c), F.gradeB.w * smoothstep(0.12, 0.45, l)); // the dark parts are left as light as they were
}
vec3 tonemap(vec3 x) { x = max(x, vec3(0.0)); return clamp((x * (2.51 * x + 0.03)) / (x * (2.43 * x + 0.59) + 0.14), 0.0, 1.0); }
// Rays of the sun: how much bright sky lies between here and the sun. The sky leaves 0 in the picture's alpha and everything that stands in
// front of it 1, and it counts for more the nearer the sun it is. Two passes of 16 looks each do the work of 256: the first takes long steps over the picture, the second short ones over the first.
vec3 sunRays(TEX2 t, vec2 uv, vec2 sun, float part, float wide, bool first) {
    vec2 d = (sun - uv) * part / 16.0, p = uv; vec3 c = vec3(0.0);
    for (int i = 0; i < 16; i++) {
        vec4 q = T2(t, p); vec3 k = q.rgb;
        if (first) { vec2 v = (p - sun) * vec2(wide, 1.0); k = vec3(max(1.0 - q.a, 0.0) * exp(-dot(v, v) * 26.0) * step(abs(p.x - 0.5), 0.5) * step(abs(p.y - 0.5), 0.5)); }
        c += k; p += d;
    }
    return c / 16.0;
}
// Smooth edges: finds where the finished picture has an edge, follows it both ways to see how long that stair is, and moves the sample
// across it by as much as the step covers (the idea is FXAA's). e is the size of a pixel. The words and menus are drawn afterwards.
float lumaOf(vec3 c) { return dot(c, vec3(0.299, 0.587, 0.114)); }
vec3 smoothEdges(TEX2 t, vec2 uv, vec2 e) {
    vec3 c = T2(t, uv).rgb; float m = lumaOf(c);
    float n = lumaOf(T2(t, uv + vec2(0.0, -e.y)).rgb), s = lumaOf(T2(t, uv + vec2(0.0, e.y)).rgb), w = lumaOf(T2(t, uv + vec2(-e.x, 0.0)).rgb), o = lumaOf(T2(t, uv + vec2(e.x, 0.0)).rgb);
    float hi = max(m, max(max(n, s), max(w, o))), lo = min(m, min(min(n, s), min(w, o))), range = hi - lo; if (range < max(0.04, hi * 0.125)) return c;
    float nw = lumaOf(T2(t, uv - e).rgb), se = lumaOf(T2(t, uv + e).rgb), ne = lumaOf(T2(t, uv + vec2(e.x, -e.y)).rgb), sw = lumaOf(T2(t, uv + vec2(-e.x, e.y)).rgb);
    float across = abs(nw + ne - 2.0 * n) + 2.0 * abs(w + o - 2.0 * m) + abs(sw + se - 2.0 * s);
    bool flat_ = abs(n + s - 2.0 * m) * 2.0 + abs(nw + sw - 2.0 * w) + abs(ne + se - 2.0 * o) >= across; // the edge runs from left to right
    float a = flat_ ? n : w, b = flat_ ? s : o, ga = abs(a - m), gb = abs(b - m), step1 = flat_ ? e.y : e.x; if (ga >= gb) step1 = -step1;
    float mid = 0.5 * (m + (ga >= gb ? a : b)), limit = 0.25 * max(ga, gb);
    vec2 p = uv + (flat_ ? vec2(0.0, step1 * 0.5) : vec2(step1 * 0.5, 0.0)), d = flat_ ? vec2(e.x, 0.0) : vec2(0.0, e.y), p1 = p - d, p2 = p + d;
    float l1 = lumaOf(T2(t, p1).rgb) - mid, l2 = lumaOf(T2(t, p2).rgb) - mid; bool end1 = abs(l1) >= limit, end2 = abs(l2) >= limit;
    for (int i = 0; i < 9; i++) {
        if (end1 && end2) break; float far_ = i < 4 ? 1.0 : i < 7 ? 2.0 : 4.0;
        if (!end1) { p1 -= d * far_; l1 = lumaOf(T2(t, p1).rgb) - mid; end1 = abs(l1) >= limit; }
        if (!end2) { p2 += d * far_; l2 = lumaOf(T2(t, p2).rgb) - mid; end2 = abs(l2) >= limit; }
    }
    float d1 = flat_ ? uv.x - p1.x : uv.y - p1.y, d2 = flat_ ? p2.x - uv.x : p2.y - uv.y; bool near1 = d1 < d2;
    float shift = ((near1 ? l1 : l2) < 0.0) != (m - mid < 0.0) ? 0.5 - min(d1, d2) / (d1 + d2) : 0.0;
    float mean = (2.0 * (n + s + w + o) + nw + ne + sw + se) / 12.0, sp = clamp(abs(mean - m) / range, 0.0, 1.0); sp = sp * sp * (3.0 - 2.0 * sp); // single bright pixels, such as a far leaf
    shift = max(shift, sp * sp * 0.4);
    return T2(t, uv + (flat_ ? vec2(0.0, shift * step1) : vec2(shift * step1, 0.0))).rgb;
}
)SH";

// ---------------------------------------------------------------------------------- GLSL
static const char* SH_GLSL_HEAD = R"SH(#version 430 core

#define FP
#define FA
#define SHTEX sampler2DShadow
#define SHS(t, uv, z) texture(t, vec3(uv, z))
#define TEX2 sampler2D
#define DDX(x) dFdx(x)
#define DDY(x) dFdy(x)
#define T2(t, uv) textureLod(t, uv, 0.0)
#define RTP
#define RTA
#define RTB
#ifdef RAYTRACE
#define TF(t, c) texelFetch(t, c, 0)
uniform sampler2D bnc; uniform usampler3D vox, shp; uniform usampler2D inf; uniform sampler2DArray pic;
#define VOX(c) texelFetch(vox, ivec3((c).x & 127, (c).z & 127, (c).y), 0)
#define SHAPE(id, c) int(texelFetch(shp, ivec3((c).x + ((id) & 15) * 16, (c).z + ((id) >> 4) * 16, (c).y), 0).x)
#define INF(id) texelFetch(inf, ivec2(id, 0), 0)
#define INF2(id) texelFetch(inf, ivec2(id, 1), 0)
#define PIC(uv, l) textureLod(pic, vec3((uv).xy, float(l)), 0.0)
#endif
#define PAGE_UV(u) (u)
layout(std140, binding = 0) uniform FrameBlock {
    mat4 vp, invVP, shadowVP;
    vec4 camPos, sunDir, sunCol, ambCol, zenith, horizon, fog, fogP, water, misc, trueSun, starCol, view, lamp, nebA, nebB;
    vec4 bodyPos[6], bodyA[6], bodyB[6], bodyC[6];
    mat4 shadowVP2; vec4 fx, gradeA, gradeB, relief, gloss[24], rt, rtBox, rtG, rtP;
} F;
struct DrawT { mat4 model; vec4 a, b; };
uniform mat4 uModel; uniform vec4 uA, uB;
)SH";
// The same for WebGL 2, which has no fixed binding points, no implicit precision and its own version line.
static const char* SH_ESSL_HEAD = R"SH(#version 300 es
precision highp float; precision highp int; precision highp sampler2D; precision highp sampler2DArray; precision highp sampler2DShadow;
#define FP
#define FA
#define SHTEX highp sampler2DShadow
#define SHS(t, uv, z) texture(t, vec3(uv, z))
#define TEX2 sampler2D
#define DDX(x) dFdx(x)
#define DDY(x) dFdy(x)
#define T2(t, uv) textureLod(t, uv, 0.0)
#define RTP
#define RTA
#define RTB
#ifdef RAYTRACE
#define TF(t, c) texelFetch(t, c, 0)
uniform sampler2D bnc; uniform highp usampler3D vox, shp; uniform highp usampler2D inf; uniform highp sampler2DArray pic;
#define VOX(c) texelFetch(vox, ivec3((c).x & 127, (c).z & 127, (c).y), 0)
#define SHAPE(id, c) int(texelFetch(shp, ivec3((c).x + ((id) & 15) * 16, (c).z + ((id) >> 4) * 16, (c).y), 0).x)
#define INF(id) texelFetch(inf, ivec2(id, 0), 0)
#define INF2(id) texelFetch(inf, ivec2(id, 1), 0)
#define PIC(uv, l) textureLod(pic, vec3((uv).xy, float(l)), 0.0)
#endif
#define PAGE_UV(u) vec2((u).x, 1.0 - (u).y) // the page's own passes are not turned over (see vertexSource), so what P_FINAL leaves for P_SMOOTH stands on its head
layout(std140) uniform FrameBlock {
    mat4 vp, invVP, shadowVP;
    vec4 camPos, sunDir, sunCol, ambCol, zenith, horizon, fog, fogP, water, misc, trueSun, starCol, view, lamp, nebA, nebB;
    vec4 bodyPos[6], bodyA[6], bodyB[6], bodyC[6];
    mat4 shadowVP2; vec4 fx, gradeA, gradeB, relief, gloss[24], rt, rtBox, rtG, rtP;
} F;
uniform mat4 uModel; uniform vec4 uA, uB;
)SH";
#define V(...) #__VA_ARGS__
static const char* GL_TERRAIN_VS = V(
    layout(location = 0) in vec3 p; layout(location = 1) in vec2 na; layout(location = 2) in vec4 uvle; layout(location = 3) in vec4 cl;
    out vec3 wp; out vec3 nrm; out vec3 uvl; out vec4 col; out vec4 lit;
    void main() {
        vec3 q = p / 32.0 + uA.xyz; int n = int(na.x + 0.5);
        nrm = n == 0 ? vec3(1, 0, 0) : n == 1 ? vec3(-1, 0, 0) : n == 2 ? vec3(0, 1, 0) : n == 3 ? vec3(0, -1, 0) : n == 4 ? vec3(0, 0, 1) : n == 5 ? vec3(0, 0, -1) : vec3(0, 1, 0);
        if (n == 6 && uvle.y < 8.0) { vec3 w = q + F.camPos.xyz; q.x += sin(F.camPos.w * 1.8 + w.x * 0.7 + w.z) * 0.07; q.z += cos(F.camPos.w * 1.5 + w.z * 0.8) * 0.06; }
        wp = q; uvl = vec3(uvle.xy / 16.0, uvle.z); col = vec4(cl.rgb / 255.0, uvle.w / 255.0);
        int l = int(cl.w + 0.5); int m = int(uvle.z + 0.5); lit = vec4(float(l / 16) / 15.0, float(l % 16) / 15.0, na.y / 255.0, F.gloss[m / 4][m % 4]);
        q.y -= dot(q.xz, q.xz) * F.fogP.z; gl_Position = F.vp * vec4(q, 1.0);
    });
static const char* GL_TERRAIN_FS = V(
    in vec3 wp; in vec3 nrm; in vec3 uvl; in vec4 col; in vec4 lit; out vec4 o;
    uniform sampler2DArray tex; uniform sampler2DShadow shm;
    void main() {
        if (gone(gl_FragCoord.xy, wp, uB.yzw)) discard; vec4 t = texture(tex, uvl); if (uB.x > 0.5 && t.a < 0.5) discard;
        vec3 al = t.rgb * col.rgb; al *= al; vec3 n = nrm;
        if (F.relief.x > 0.5 && uB.x < 0.5) n = reliefAt(nrm, wp, uvl.xy, lumaOf(t.rgb), lumaOf(texture(tex, uvl + vec3(0.0625, 0.0, 0.0)).rgb), lumaOf(texture(tex, uvl + vec3(0.0, 0.0625, 0.0)).rgb));
        float w = col.w; vec3 sun = vec3(0.0);
        if (w > 0.03 && w < 0.045) { // a window: dark glass by day and lamplight after sunset; from inside, daylight comes in through it
            float day = smoothstep(0.12, 0.70, F.sunCol.w); if (lit.x < 0.55) { al = mix(al, vec3(0.010, 0.014, 0.024), t.a); sun = (F.horizon.rgb * 0.5 + 0.12) * t.a * day; w = 0.0; } else { al = mix(al, vec3(0.012, 0.018, 0.026) + F.horizon.rgb * 0.07, t.a * day); w = 0.17 * (1.0 - day); }
        }
        vec3 c = blockShade(shm, al, nrm, n, wp, lit) + al * w * 5.0 * t.a + sun;
        o = vec4(applyFog(c, wp), 1.0);
    });
// The fine shadow picture of leaves and plants, which knows their holes and moves with the wind as they do.
static const char* GL_SHCUT_VS = V(
    layout(location = 0) in vec3 p; layout(location = 1) in vec2 na; layout(location = 2) in vec4 uvle; out vec3 uvl;
    void main() { vec3 q = p / 32.0 + uA.xyz; if (na.x > 5.5 && uvle.y < 8.0) { vec3 w = q + F.camPos.xyz; q.x += sin(F.camPos.w * 1.8 + w.x * 0.7 + w.z) * 0.07; q.z += cos(F.camPos.w * 1.5 + w.z * 0.8) * 0.06; } uvl = vec3(uvle.xy / 16.0, uvle.z); gl_Position = F.shadowVP2 * vec4(q, 1.0); });
static const char* GL_SHCUT_FS = V(in vec3 uvl; uniform sampler2DArray tex; void main() { if (texture(tex, uvl).a < 0.5) discard; });
static const char* GL_WATER_FS = V(
    in vec3 wp; in vec3 nrm; in vec3 uvl; in vec4 col; in vec4 lit; out vec4 o;
    uniform sampler2DShadow shm;
    void main() { if (gone(gl_FragCoord.xy, wp, uB.yzw)) discard; float sh = shadowAt(shm, wp, nrm); vec3 c = waterShade(shm, wp, nrm, lit.x, lit.y, sh); o = vec4(applyFog(c, wp), waterAlpha(wp)); });
static const char* GL_ENTITY_VS = V(
    layout(location = 0) in vec3 p; layout(location = 1) in vec4 ne; layout(location = 2) in vec4 c;
    out vec3 wp; out vec3 nrm; out vec4 col; out float em;
    void main() {
        vec3 q = (uModel * vec4(p, 1.0)).xyz; nrm = mat3(uModel) * (ne.xyz / 127.0); wp = q; col = c / 255.0; em = max(ne.w, 0.0) / 127.0;
        q.y -= dot(q.xz, q.xz) * F.fogP.z; gl_Position = F.vp * vec4(q, 1.0);
    });
static const char* GL_ENTITY_FS = V(
    in vec3 wp; in vec3 nrm; in vec4 col; in float em; out vec4 o; uniform sampler2DShadow shm;
    void main() {
        if (gone(gl_FragCoord.xy, wp, vec3(0.0, 0.0, uB.w))) discard; vec3 n = normalize(nrm), al = col.rgb * uB.rgb; al *= al; float sh = shadowAt(shm, wp, n);
        vec3 c = al * lightAt(n, wp, uA.x, uA.y, 1.0, sh) + al * em * 6.0; c = mix(c, vec3(1.6, 0.35, 0.25), uA.z);
        o = vec4(applyFog(c, wp), uA.w);
    });
static const char* GL_XRAY_FS = V(in vec3 wp; in vec3 nrm; in vec4 col; in float em; out vec4 o; void main() { o = vec4(uB.rgb, uB.w); });
static const char* GL_FAR_FS = V(
    in vec3 wp; in vec3 nrm; in vec4 col; in float em; out vec4 o; uniform sampler2DShadow shm;
    void main() {
        if (gone(gl_FragCoord.xy, wp, vec3(2.0, 0.0, 0.0))) discard;
        vec3 n = normalize(nrm), al = col.rgb; al *= al;
        vec3 c = em > 0.5 ? waterShade(shm, wp, vec3(0, 1, 0), 1.0, 0.0, 1.0) : al * lightAt(n, wp, 1.0, 0.0, 1.0, 1.0);
        if (em > 0.02 && em < 0.5) { vec3 g = floor((wp + F.camPos.xyz) * vec3(0.34, 0.25, 0.34) + 0.01); float on = step(0.62, fract(sin(dot(g, vec3(12.9898, 78.233, 37.719))) * 43758.5453)); c += vec3(1.0, 0.58, 0.22) * (em * 2.6 * on * (1.0 - smoothstep(0.12, 0.70, F.sunCol.w))); } // the windows of a town far away
        o = vec4(applyFog(c, wp), 1.0);
    });
static const char* GL_FULL_VS = V(out vec2 uv; void main() { vec2 q = vec2(float((gl_VertexID << 1) & 2), float(gl_VertexID & 2)); uv = vec2(q.x, 1.0 - q.y); gl_Position = vec4(q * 2.0 - 1.0, 1.0, 1.0); });
static const char* GL_SKY_FS = V(in vec2 uv; out vec4 o; void main() { vec4 q = F.invVP * vec4(uv.x * 2.0 - 1.0, 1.0 - uv.y * 2.0, 0.5, 1.0); o = vec4(skyFull(normalize(q.xyz / q.w)), 0.0); });
static const char* GL_PART_VS = V(
    layout(location = 0) in vec3 p; layout(location = 1) in vec2 t; layout(location = 2) in vec4 c; out vec2 uv; out vec4 col;
    void main() { uv = t; col = c / 255.0; vec3 q = p; q.y -= dot(q.xz, q.xz) * F.fogP.z; gl_Position = F.vp * vec4(q, 1.0); });
static const char* GL_PART_FS = V(in vec2 uv; in vec4 col; out vec4 o; void main() {
    float r = length(uv * 2.0 - 1.0); float a = uA.x > 0.5 ? smoothstep(1.0, 0.0, r) : (max(abs(uv.x - 0.5), abs(uv.y - 0.5)) < 0.5 ? 1.0 : 0.0); vec3 c = col.rgb * col.rgb * (uA.y > 0.0 ? uA.y : 1.0); o = vec4(c, a * col.a); });
static const char* GL_UI_VS = V(
    layout(location = 0) in vec2 p; layout(location = 1) in vec2 t; layout(location = 2) in vec4 c; layout(location = 3) in float m; out vec2 uv; out vec4 col; flat out float mode;
    void main() { uv = t; col = c / 255.0; mode = m; gl_Position = vec4(p.x * uA.x - 1.0, 1.0 - p.y * uA.y, 0.0, 1.0); });
static const char* GL_UI_FS = V(
    in vec2 uv; in vec4 col; flat in float mode; out vec4 o; uniform sampler2D font; uniform sampler2D icons; uniform sampler2D pmap;
    void main() {
        float d = texture(font, uv).r; float w = max(fwidth(d) * 0.75, 0.02); vec4 ic = texture(icons, uv);
        if (mode < 0.5) o = col; else if (mode < 1.5) o = vec4(col.rgb, col.a * smoothstep(0.5 - w, 0.5 + w, d)); else if (mode < 2.5) o = ic * col; else o = texture(pmap, uv) * col;
    });
static const char* GL_BRIGHT_FS = V(in vec2 uv; out vec4 o; uniform sampler2D s0; void main() {
    vec2 e = uA.xy; vec3 c = min(texture(s0, uv + vec2(-e.x, -e.y)).rgb, vec3(12.0)) + min(texture(s0, uv + vec2(e.x, -e.y)).rgb, vec3(12.0)) + min(texture(s0, uv + vec2(-e.x, e.y)).rgb, vec3(12.0)) + min(texture(s0, uv + e).rgb, vec3(12.0));
    c *= 0.25; float l = max(c.r, max(c.g, c.b)); o = vec4(c * (uA.z > 0.0 ? smoothstep(uA.z, uA.z * 2.4, l) : 1.0), 1.0); });
static const char* GL_BLUR_FS = V(in vec2 uv; out vec4 o; uniform sampler2D s0; void main() {
    vec2 e = uA.xy; vec3 c = texture(s0, uv).rgb * 0.227; c += (texture(s0, uv + e * 1.385).rgb + texture(s0, uv - e * 1.385).rgb) * 0.316; c += (texture(s0, uv + e * 3.231).rgb + texture(s0, uv - e * 3.231).rgb) * 0.0703; o = vec4(c, 1.0); });
static const char* GL_FINAL_FS = V(in vec2 uv; out vec4 o; uniform sampler2D s0; uniform sampler2D s1; uniform sampler2D s2; void main() {
    vec2 q = uv; if (F.misc.x > 0.5) q += vec2(sin(uv.y * 28.0 + F.camPos.w * 2.2), cos(uv.x * 24.0 + F.camPos.w * 1.9)) * 0.0022;
    vec3 c = texture(s0, q).rgb + (texture(s1, q).rgb * 0.55 + texture(s2, q).rgb * 0.75) * F.view.z;
    c = tonemap(c * F.misc.w); c = pow(c, vec3(1.0 / 2.2));
    c = gradeAt(c);
    vec2 v = uv - 0.5; c *= 1.0 - dot(v, v) * 0.42; c = mix(c, uB.rgb, uB.w * smoothstep(0.12, 0.62, length(v)));
    c = mix(c, vec3(1.0, 0.98, 0.94), clamp(F.view.w, 0.0, 1.0)); c = mix(c, vec3(0.0), clamp(-F.view.w, 0.0, 1.0));
    o = vec4(c + (hash1(vec3(uv * F.view.xy, F.camPos.w)) - 0.5) / 200.0, 1.0); });
static const char* GL_RAYS_FS = V(in vec2 uv; out vec4 o; uniform sampler2D s0; uniform sampler2D s1; void main() {
    vec3 c = sunRays(s0, uv, uA.xy, uA.z, uB.w, uA.w > 0.5); if (uA.w < 0.5) { vec2 v = (uv - uA.xy) * vec2(uB.w, 1.0); c = texture(s1, uv).rgb + c * uB.rgb * smoothstep(1.15, 0.0, length(v)); } o = vec4(c, 1.0); });
static const char* GL_BOUNCE_FS = V(in vec2 uv; out vec4 o; uniform sampler2D s0; uniform sampler2DShadow shm; void main() { o = gather(shm, s0, uv); });
static const char* GL_SMOOTH_FS = V(in vec2 uv; out vec4 o; uniform sampler2D s0; void main() { o = vec4(smoothEdges(s0, PAGE_UV(uv), uA.xy), 1.0); });
#undef V

// ---------------------------------------------------------------------------------- Metal
static const char* SH_MSL_HEAD = R"SH(#include <metal_stdlib>
using namespace metal;
#define vec2 float2
#define vec3 float3
#define vec4 float4
#define mat4 float4x4
#define FP constant Frame& F,
#define FA F,
#define SHTEX depth2d<float>
constexpr sampler smpS(coord::normalized, address::clamp_to_edge, filter::linear, compare_func::less_equal);
constexpr sampler smpT(coord::normalized, address::repeat, mag_filter::nearest, min_filter::linear, mip_filter::linear, max_anisotropy(4));
constexpr sampler smpL(coord::normalized, address::clamp_to_edge, filter::linear);
#define SHS(t, uv, z) t.sample_compare(smpS, uv, z)
#define ivec2 int2
#define ivec3 int3
#define uvec4 uint4
#ifdef RAYTRACE
#define RTP texture3d<uint> vox, texture3d<uint> shp, texture2d<uint> inf, texture2d_array<float> pic,
#define RTA vox, shp, inf, pic,
#define RTB texture2d<float> bnc,
#define RTBA bnc,
#define RTBIN , texture2d<float> bnc [[texture(13)]]
#define TF(t, c) t.read(uint2(c))
#define RTIN , texture3d<uint> vox [[texture(9)]], texture3d<uint> shp [[texture(10)]], texture2d<uint> inf [[texture(11)]], texture2d_array<float> pic [[texture(12)]]
#define VOX(c) vox.read(uint3(uint((c).x & 127), uint((c).z & 127), uint((c).y)))
#define SHAPE(id, c) int(shp.read(uint3(uint((c).x + ((id) & 15) * 16), uint((c).z + ((id) >> 4) * 16), uint((c).y))).x)
#define INF(id) inf.read(uint2(uint(id), 0u))
#define INF2(id) inf.read(uint2(uint(id), 1u))
#define PIC(uv, l) pic.sample(smpT, (uv).xy, uint(l), level(0.0))
#else
#define RTP
#define RTA
#define RTIN
#define RTB
#define RTBA
#define RTBIN
#endif
#define TEX2 texture2d<float>
#define DDX(x) dfdx(x)
#define DDY(x) dfdy(x)
#define T2(t, uv) t.sample(smpL, uv, level(0.0))
struct Frame {
    mat4 vp, invVP, shadowVP;
    vec4 camPos, sunDir, sunCol, ambCol, zenith, horizon, fog, fogP, water, misc, trueSun, starCol, view, lamp, nebA, nebB;
    vec4 bodyPos[6], bodyA[6], bodyB[6], bodyC[6];
    mat4 shadowVP2; vec4 fx, gradeA, gradeB, relief, gloss[24], rt, rtBox, rtG, rtP;
};
struct DrawT { mat4 model; vec4 a, b; };
struct TVert { short x, y, z; uchar n, ao, u, v, layer, emis, r, g, b, light; };
struct EVert { packed_float3 p; packed_char3 n; uchar emis; packed_uchar4 c; };
struct PVert { packed_float3 p; packed_float2 uv; packed_uchar4 c; };
struct UVert { packed_float2 p; packed_float2 uv; packed_uchar4 c; float mode; };
)SH";
static const char* SH_MSL_MAIN = R"SH(
struct TOut { vec4 pos [[position]]; vec3 wp; vec3 nrm; vec3 uvl; vec4 col; vec4 lit; };
vertex TOut terrain_vs(uint id [[vertex_id]], const device TVert* V [[buffer(0)]], constant Frame& F [[buffer(1)]], constant DrawT& D [[buffer(2)]]) {
    const device TVert& v = V[id]; TOut o; vec3 q = vec3(v.x, v.y, v.z) / 32.0 + D.a.xyz; int n = v.n;
    o.nrm = n == 0 ? vec3(1, 0, 0) : n == 1 ? vec3(-1, 0, 0) : n == 2 ? vec3(0, 1, 0) : n == 3 ? vec3(0, -1, 0) : n == 4 ? vec3(0, 0, 1) : n == 5 ? vec3(0, 0, -1) : vec3(0, 1, 0);
    if (n == 6 && v.v < 8) { vec3 w = q + F.camPos.xyz; q.x += sin(F.camPos.w * 1.8 + w.x * 0.7 + w.z) * 0.07; q.z += cos(F.camPos.w * 1.5 + w.z * 0.8) * 0.06; }
    o.wp = q; o.uvl = vec3(float(v.u) / 16.0, float(v.v) / 16.0, float(v.layer)); o.col = vec4(float(v.r), float(v.g), float(v.b), float(v.emis)) / 255.0;
    o.lit = vec4(float(v.light >> 4) / 15.0, float(v.light & 15) / 15.0, float(v.ao) / 255.0, F.gloss[v.layer / 4][v.layer % 4]);
    q.y -= dot(q.xz, q.xz) * F.fogP.z; o.pos = F.vp * vec4(q, 1.0); return o;
}
static void paneAt(constant Frame& F, float sky, float a, thread vec3& al, thread float& w, thread vec3& sun) { // a window: dark glass by day and lamplight after sunset; from inside, daylight comes in through it
    if (w <= 0.03 || w >= 0.045) return; float day = smoothstep(0.12, 0.70, F.sunCol.w);
    if (sky < 0.55) { al = mix(al, vec3(0.010, 0.014, 0.024), a); sun = (F.horizon.rgb * 0.5 + 0.12) * a * day; w = 0.0; } else { al = mix(al, vec3(0.012, 0.018, 0.026) + F.horizon.rgb * 0.07, a * day); w = 0.17 * (1.0 - day); }
}
static vec4 terrainAt(TOut i, constant Frame& F, texture2d_array<float> tex, RTP RTB depth2d<float> shm) {
    vec4 t = tex.sample(smpT, i.uvl.xy, uint(i.uvl.z + 0.5));
    vec3 al = t.rgb * i.col.rgb; al *= al; vec3 n = i.nrm;
    if (F.relief.x > 0.5) n = reliefAt(i.nrm, i.wp, i.uvl.xy, lumaOf(t.rgb), lumaOf(tex.sample(smpT, i.uvl.xy + vec2(0.0625, 0.0), uint(i.uvl.z + 0.5)).rgb), lumaOf(tex.sample(smpT, i.uvl.xy + vec2(0.0, 0.0625), uint(i.uvl.z + 0.5)).rgb));
    float w = i.col.w; vec3 sun = vec3(0.0); paneAt(F, i.lit.x, t.a, al, w, sun);
    vec3 c = blockShade(F, RTA RTBA shm, al, i.nrm, n, i.wp, i.lit) + al * w * 5.0 * t.a + sun;
    return vec4(applyFog(F, c, i.wp), 1.0);
}
fragment vec4 terrain_fs(TOut i [[stage_in]], constant Frame& F [[buffer(1)]], constant DrawT& D [[buffer(2)]], texture2d_array<float> tex [[texture(0)]], depth2d<float> shm [[texture(1)]] RTIN RTBIN) { return terrainAt(i, F, tex, RTA RTBA shm); }
fragment vec4 fade_fs(TOut i [[stage_in]], constant Frame& F [[buffer(1)]], constant DrawT& D [[buffer(2)]], texture2d_array<float> tex [[texture(0)]], depth2d<float> shm [[texture(1)]] RTIN RTBIN) { if (gone(F, i.pos.xy, i.wp, D.b.yzw)) discard_fragment(); return terrainAt(i, F, tex, RTA RTBA shm); }
fragment vec4 cutout_fs(TOut i [[stage_in]], constant Frame& F [[buffer(1)]], constant DrawT& D [[buffer(2)]], texture2d_array<float> tex [[texture(0)]], depth2d<float> shm [[texture(1)]] RTIN RTBIN) {
    if (gone(F, i.pos.xy, i.wp, D.b.yzw)) discard_fragment(); vec4 t = tex.sample(smpT, i.uvl.xy, uint(i.uvl.z + 0.5)); if (t.a < 0.5) discard_fragment();
    vec3 al = t.rgb * i.col.rgb; al *= al;
    float w = i.col.w; vec3 sun = vec3(0.0); paneAt(F, i.lit.x, t.a, al, w, sun);
    vec3 c = blockShade(F, RTA RTBA shm, al, i.nrm, i.nrm, i.wp, i.lit) + al * w * 5.0 * t.a + sun;
    return vec4(applyFog(F, c, i.wp), 1.0);
}
fragment vec4 water_fs(TOut i [[stage_in]], constant Frame& F [[buffer(1)]], constant DrawT& D [[buffer(2)]], depth2d<float> shm [[texture(1)]] RTIN) {
    if (gone(F, i.pos.xy, i.wp, D.b.yzw)) discard_fragment(); float sh = shadowAt(F, RTA shm, i.wp, i.nrm); vec3 c = waterShade(F, RTA shm, i.wp, i.nrm, i.lit.x, i.lit.y, sh); return vec4(applyFog(F, c, i.wp), waterAlpha(F, i.wp));
}
vertex vec4 sh_terrain_vs(uint id [[vertex_id]], const device TVert* V [[buffer(0)]], constant Frame& F [[buffer(1)]], constant DrawT& D [[buffer(2)]]) {
    const device TVert& v = V[id]; return (D.b.w > 0.5 ? F.shadowVP2 : F.shadowVP) * vec4(vec3(v.x, v.y, v.z) / 32.0 + D.a.xyz, 1.0);
}
struct SOut { vec4 pos [[position]]; vec3 uvl; };
vertex SOut sh_cutout_vs(uint id [[vertex_id]], const device TVert* V [[buffer(0)]], constant Frame& F [[buffer(1)]], constant DrawT& D [[buffer(2)]]) {
    const device TVert& v = V[id]; SOut o; vec3 q = vec3(v.x, v.y, v.z) / 32.0 + D.a.xyz;
    if (v.n == 6 && v.v < 8) { vec3 w = q + F.camPos.xyz; q.x += sin(F.camPos.w * 1.8 + w.x * 0.7 + w.z) * 0.07; q.z += cos(F.camPos.w * 1.5 + w.z * 0.8) * 0.06; }
    o.uvl = vec3(float(v.u) / 16.0, float(v.v) / 16.0, float(v.layer)); o.pos = F.shadowVP2 * vec4(q, 1.0); return o;
}
fragment void sh_cutout_fs(SOut i [[stage_in]], texture2d_array<float> tex [[texture(0)]]) { if (tex.sample(smpT, i.uvl.xy, uint(i.uvl.z + 0.5)).a < 0.5) discard_fragment(); }
vertex vec4 sh_entity_vs(uint id [[vertex_id]], const device EVert* V [[buffer(0)]], constant Frame& F [[buffer(1)]], constant DrawT& D [[buffer(2)]]) {
    return (D.b.w > 0.5 ? F.shadowVP2 : F.shadowVP) * vec4((D.model * vec4(vec3(V[id].p), 1.0)).xyz, 1.0);
}
struct EOut { vec4 pos [[position]]; vec3 wp; vec3 nrm; vec4 col; float em; };
vertex EOut entity_vs(uint id [[vertex_id]], const device EVert* V [[buffer(0)]], constant Frame& F [[buffer(1)]], constant DrawT& D [[buffer(2)]]) {
    const device EVert& v = V[id]; EOut o; vec3 q = (D.model * vec4(vec3(v.p), 1.0)).xyz;
    o.nrm = (D.model * vec4(vec3(char3(v.n)) / 127.0, 0.0)).xyz; o.wp = q; o.col = vec4(uchar4(v.c)) / 255.0; o.em = float(v.emis) / 127.0;
    q.y -= dot(q.xz, q.xz) * F.fogP.z; o.pos = F.vp * vec4(q, 1.0); return o;
}
fragment vec4 entity_fs(EOut i [[stage_in]], constant Frame& F [[buffer(1)]], constant DrawT& D [[buffer(2)]], depth2d<float> shm [[texture(1)]] RTIN) {
    if (gone(F, i.pos.xy, i.wp, vec3(0.0, 0.0, D.b.w))) discard_fragment(); vec3 n = normalize(i.nrm), al = i.col.rgb * D.b.rgb; al *= al; float sh = shadowAt(F, RTA shm, i.wp, n);
    vec3 c = al * lightAt(F, n, i.wp, D.a.x, D.a.y, 1.0, sh) + al * i.em * 6.0; c = mix(c, vec3(1.6, 0.35, 0.25), D.a.z);
    return vec4(applyFog(F, c, i.wp), D.a.w);
}
fragment vec4 xray_fs(EOut i [[stage_in]], constant DrawT& D [[buffer(2)]]) { return vec4(D.b.rgb, D.b.w); }
fragment vec4 far_fs(EOut i [[stage_in]], constant Frame& F [[buffer(1)]], depth2d<float> shm [[texture(1)]] RTIN) {
    if (gone(F, i.pos.xy, i.wp, vec3(2.0, 0.0, 0.0))) discard_fragment();
    vec3 n = normalize(i.nrm), al = i.col.rgb; al *= al;
    vec3 c = i.em > 0.5 ? waterShade(F, RTA shm, i.wp, vec3(0, 1, 0), 1.0, 0.0, 1.0) : al * lightAt(F, n, i.wp, 1.0, 0.0, 1.0, 1.0);
    if (i.em > 0.02 && i.em < 0.5) { vec3 g = floor((i.wp + F.camPos.xyz) * vec3(0.34, 0.25, 0.34) + 0.01); float on = step(0.62, fract(sin(dot(g, vec3(12.9898, 78.233, 37.719))) * 43758.5453)); c += vec3(1.0, 0.58, 0.22) * (i.em * 2.6 * on * (1.0 - smoothstep(0.12, 0.70, F.sunCol.w))); } // the windows of a town far away
    return vec4(applyFog(F, c, i.wp), 1.0);
}
struct QOut { vec4 pos [[position]]; vec2 uv; };
vertex QOut full_vs(uint id [[vertex_id]]) { vec2 q = vec2(float((id << 1) & 2), float(id & 2)); QOut o; o.uv = vec2(q.x, 1.0 - q.y); o.pos = vec4(q * 2.0 - 1.0, 1.0, 1.0); return o; }
fragment vec4 sky_fs(QOut i [[stage_in]], constant Frame& F [[buffer(1)]]) { vec4 q = F.invVP * vec4(i.uv.x * 2.0 - 1.0, 1.0 - i.uv.y * 2.0, 0.5, 1.0); return vec4(skyFull(F, normalize(q.xyz / q.w)), 0.0); }
struct POut { vec4 pos [[position]]; vec2 uv; vec4 col; };
vertex POut part_vs(uint id [[vertex_id]], const device PVert* V [[buffer(0)]], constant Frame& F [[buffer(1)]]) {
    const device PVert& v = V[id]; POut o; o.uv = vec2(v.uv); o.col = vec4(uchar4(v.c)) / 255.0; vec3 q = vec3(v.p); q.y -= dot(q.xz, q.xz) * F.fogP.z; o.pos = F.vp * vec4(q, 1.0); return o;
}
fragment vec4 part_fs(POut i [[stage_in]], constant DrawT& D [[buffer(2)]]) {
    float r = length(i.uv * 2.0 - 1.0); float a = D.a.x > 0.5 ? smoothstep(1.0, 0.0, r) : 1.0; vec3 c = i.col.rgb * i.col.rgb * (D.a.y > 0.0 ? D.a.y : 1.0); return vec4(c, a * i.col.a);
}
struct UOut { vec4 pos [[position]]; vec2 uv; vec4 col; float mode [[flat]]; };
vertex UOut ui_vs(uint id [[vertex_id]], const device UVert* V [[buffer(0)]], constant DrawT& D [[buffer(2)]]) {
    const device UVert& v = V[id]; UOut o; o.uv = vec2(v.uv); o.col = vec4(uchar4(v.c)) / 255.0; o.mode = v.mode; vec2 p = vec2(v.p); o.pos = vec4(p.x * D.a.x - 1.0, 1.0 - p.y * D.a.y, 0.0, 1.0); return o;
}
fragment vec4 ui_fs(UOut i [[stage_in]], texture2d<float> font [[texture(2)]], texture2d<float> icons [[texture(3)]], texture2d<float> pmap [[texture(8)]]) {
    float d = font.sample(smpL, i.uv).r; float w = max(fwidth(d) * 0.75, 0.02); vec4 ic = icons.sample(smpL, i.uv);
    if (i.mode < 0.5) return i.col; if (i.mode < 1.5) return vec4(i.col.rgb, i.col.a * smoothstep(0.5 - w, 0.5 + w, d)); if (i.mode < 2.5) return ic * i.col; return pmap.sample(smpL, i.uv) * i.col;
}
fragment vec4 bright_fs(QOut i [[stage_in]], constant DrawT& D [[buffer(2)]], texture2d<float> s0 [[texture(4)]]) {
    vec2 e = D.a.xy; vec3 c = min(s0.sample(smpL, i.uv + vec2(-e.x, -e.y)).rgb, vec3(12.0)) + min(s0.sample(smpL, i.uv + vec2(e.x, -e.y)).rgb, vec3(12.0)) + min(s0.sample(smpL, i.uv + vec2(-e.x, e.y)).rgb, vec3(12.0)) + min(s0.sample(smpL, i.uv + e).rgb, vec3(12.0));
    c *= 0.25; float l = max(c.r, max(c.g, c.b)); return vec4(c * (D.a.z > 0.0 ? smoothstep(D.a.z, D.a.z * 2.4, l) : 1.0), 1.0);
}
fragment vec4 blur_fs(QOut i [[stage_in]], constant DrawT& D [[buffer(2)]], texture2d<float> s0 [[texture(4)]]) {
    vec2 e = D.a.xy; vec3 c = s0.sample(smpL, i.uv).rgb * 0.227; c += (s0.sample(smpL, i.uv + e * 1.385).rgb + s0.sample(smpL, i.uv - e * 1.385).rgb) * 0.316; c += (s0.sample(smpL, i.uv + e * 3.231).rgb + s0.sample(smpL, i.uv - e * 3.231).rgb) * 0.0703; return vec4(c, 1.0);
}
fragment vec4 final_fs(QOut i [[stage_in]], constant Frame& F [[buffer(1)]], constant DrawT& D [[buffer(2)]], texture2d<float> s0 [[texture(4)]], texture2d<float> s1 [[texture(5)]], texture2d<float> s2 [[texture(6)]]) {
    vec2 q = i.uv; if (F.misc.x > 0.5) q += vec2(sin(i.uv.y * 28.0 + F.camPos.w * 2.2), cos(i.uv.x * 24.0 + F.camPos.w * 1.9)) * 0.0022;
    vec3 c = s0.sample(smpL, q).rgb + (s1.sample(smpL, q).rgb * 0.55 + s2.sample(smpL, q).rgb * 0.75) * F.view.z;
    c = tonemap(c * F.misc.w); c = pow(c, vec3(1.0 / 2.2));
    c = gradeAt(F, c);
    vec2 v = i.uv - 0.5; c *= 1.0 - dot(v, v) * 0.42; c = mix(c, D.b.rgb, D.b.w * smoothstep(0.12, 0.62, length(v)));
    c = mix(c, vec3(1.0, 0.98, 0.94), clamp(F.view.w, 0.0, 1.0)); c = mix(c, vec3(0.0), clamp(-F.view.w, 0.0, 1.0));
    return vec4(c + (hash1(vec3(i.uv * F.view.xy, F.camPos.w)) - 0.5) / 200.0, 1.0);
}
fragment vec4 rays_fs(QOut i [[stage_in]], constant DrawT& D [[buffer(2)]], texture2d<float> s0 [[texture(4)]], texture2d<float> s1 [[texture(5)]]) {
    vec3 c = sunRays(s0, i.uv, D.a.xy, D.a.z, D.b.w, D.a.w > 0.5); if (D.a.w < 0.5) { vec2 v = (i.uv - D.a.xy) * vec2(D.b.w, 1.0); c = s1.sample(smpL, i.uv).rgb + c * D.b.rgb * smoothstep(1.15, 0.0, length(v)); } return vec4(c, 1.0);
}
#ifdef RAYTRACE
fragment vec4 bounce_fs(QOut i [[stage_in]], constant Frame& F [[buffer(1)]], depth2d<float> shm [[texture(1)]], texture2d<float> s0 [[texture(4)]] RTIN) { return gather(F, RTA shm, s0, i.uv); }
#endif
fragment vec4 smooth_fs(QOut i [[stage_in]], constant DrawT& D [[buffer(2)]], texture2d<float> s0 [[texture(4)]]) { return vec4(smoothEdges(s0, i.uv, D.a.xy), 1.0); }
)SH";
