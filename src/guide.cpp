// Finding your way between stars: where each one hangs in the sky, which to light next, and what to do about it.
#include <algorithm>
#include "game.h"
#include "uikit.h"

// ---- where the stars are ---------------------------------------------------------------------------------------------------------
vec3 Game::starDir(int i, bool ground) const { // the same way round as on the star map: up on the map is straight ahead at heading north
    const StarSys &a = stars[(size_t)curSys], &b = stars[(size_t)i]; float dx = b.pos.x - a.pos.x, dz = b.pos.y - a.pos.y, d = std::max(0.001f, hypotf(dx, dz)), h = h01(hash2((int)b.seed, 5, 77)), e = ground ? 0.24f + 0.72f * h : (h - 0.5f) * 0.80f;
    return {dx / d * cosf(e), sinf(e), dz / d * cosf(e)};
}
bool Game::starShown(int i) const { const StarSys& s = stars[(size_t)i]; return i != curSys && (s.known || s.lit || s.core || canReach(curSys, i)); }
bool Game::starHidden(vec3 d) const { // behind a planet, or lost in the glare of the sun here
    for (auto& b : spaceBodies) { vec3 c = b.pos - camPos; float t = dot(c, d); if (t > 0 && length(c - d * t) < b.radius * 1.03f) return true; }
    vec3 c = camPos * -1.0f; float t = dot(c, d); return t > 0 && length(c - d * t) < 470;
}
std::string Game::starState(int i) const {
    const StarSys& s = stars[(size_t)i]; if (s.core) return s.lit ? "The Heart, lit again" : "The Heart. The dark comes from here."; if (s.lit && act2()) { int h = markets[(size_t)i].holder; return h < 0 ? "Nobody holds its charter" : h ? std::string(hname(h)) + " holds its charter" : "You hold its charter"; } if (s.lit) return "A lit star"; if (s.hush >= 1) return "A dark star. Lighting it brings its base back."; return s.hush > 0 ? fmt("Not lit yet, and %.0f%% dark", s.hush * 100) : "Not lit yet";
}

// ---- which one next --------------------------------------------------------------------------------------------------------------
int Game::nextStar() const { // the star you chose on the map, or else the one you are at, or else the nearest you can reach
    if (stars.empty() || won > 0) return -1; /* the Heart lights the rest */ if ((creative || owned(I_HEART)) && !stars[0].lit) return 0; if (course >= 0 && course < (int)stars.size() && !stars[(size_t)course].lit) return course; if (!stars[(size_t)curSys].lit && curSys) return curSys;
    int best = -1; float bc = 1e9f; for (int i = 1; i < (int)stars.size(); i++) { const StarSys& s = stars[(size_t)i]; if (s.lit || i == curSys) continue; float c = hypotf(s.pos.x - stars[(size_t)curSys].pos.x, s.pos.y - stars[(size_t)curSys].pos.y) + (s.hush >= 1 ? 0.30f : 0) + (canReach(curSys, i) ? 0 : 5) + (captainFor(i) ? 0.6f : 0); if (c < bc) { bc = c; best = i; } } return best;
}
std::vector<int> Game::routeTo(int t) const { // the stars to warp through to get there, the last one being the star itself; fewest warps first
    int n = (int)stars.size(); if (t < 0 || t >= n || t == curSys) return {}; std::vector<int> from((size_t)n, -1), q{curSys}, way; from[(size_t)curSys] = curSys;
    for (size_t h = 0; h < q.size() && from[(size_t)t] < 0; h++) for (int i = 0; i < n; i++) if (from[(size_t)i] < 0 && canReach(q[h], i)) { from[(size_t)i] = q[h]; q.push_back(i); }
    if (from[(size_t)t] < 0) return {}; for (int k = t; k != curSys; k = from[(size_t)k]) way.insert(way.begin(), k); return way;
}
int Game::goingTo() const { return trip >= 0 ? trip : job.kind == 5 || (job.kind == 8 && act2() && hold[(size_t)job.base] >= job.n) ? job.target : -1; }
std::vector<Game::Mark> Game::marks() const { // which stars wear a ring: gold for the next one to light, blue for one you asked to be shown or a parcel's address. When it is several warps away, the ring is on the first stop
    std::vector<Mark> v; auto add = [&](int t, bool gold) { if (t < 0 || t == curSys || t >= (int)stars.size()) return; auto w = routeTo(t); v.push_back({w.empty() ? t : w[0], t, gold}); }; int n = nextStar(), g = goingTo(); add(n, true); if (g != n) add(g, false); return v;
}
std::string Game::markText(const Mark& m) const { return m.at != m.to ? "On the way to " + (stars[(size_t)m.to].known || stars[(size_t)m.to].core ? stars[(size_t)m.to].name : std::string("an unnamed star")) : m.gold ? "Next star" : trip == m.to ? "Where you are going" : job.kind == 8 ? "They are waiting for your crates" : "Your parcel goes here"; }
int Game::emberFor(int sys) const { const StarSys& s = stars[(size_t)sys]; return s.lit ? 4 : s.hush >= 1 ? 18 : 10; }
Quest Game::lightQuest(int t) const { // one thing to do at a time, from wherever you are to a lit star
    const StarSys& s = stars[(size_t)t]; std::string n = s.known || t == curSys ? s.name : "the marked star"; auto P = [](int a, int b) { return std::min(1.0f, (float)a / (float)b); };
    if (t == curSys) {
        int cold = -1, cost = emberFor(t); for (size_t i = 0; i < posts.size(); i++) if (posts[i].sys == t && !posts[i].kindled) cold = (int)i;
        if (cold >= 0) { const Outpost& o = posts[(size_t)cold]; bool there = !inSpace && !docked() && o.planet == curPlanet; std::string w = there ? "" : " Your Spire is on " + s.pname[o.planet] + "."; if (have(I_EMBER) < cost) return {"Light " + n, fmt("Last step: gather %d Ember for the Spire.", cost) + w, P(have(I_EMBER), cost)}; return {"Light " + n, there ? "Last step: press E on your Spire and kindle it." : "Last step: go back and kindle your Spire." + w, -1}; }
        if (count(B_SPIRE)) return {"Light " + n, inSpace ? "Step 2 of 3: fly at any planet here to land, then plant your Spire." : docked() ? "Step 2 of 3: launch, fly at any planet here to land, then plant your Spire." : "Step 2 of 3: plant the Spire. Right-click on open ground.", -1};
        return {"Light " + n, "Step 1 of 3: make a Spire from 4 Alloy, 2 Circuits and 6 Ember. Press Tab.", P(std::min(4, have(I_ALLOY)) + std::min(2, have(I_CIRCUIT)) + std::min(6, have(I_EMBER)), 12)};
    }
    if (!have(I_WARP) && !count(I_WARP)) return {"Travel to " + n, "Make a Warp Cell: 2 Alloy, 2 Circuits and 3 of any exotic. Exotics hide deep underground, and in some asteroids.", P(std::min(3, have(I_ANYEXO)), 3)};
    int hops = (int)routeTo(t).size(); std::string far = hops > 1 ? fmt(" It is %d warps away, and the ring marks the first stop.", hops) : "";
    if (docked()) return {"Travel to " + n, "Launch, turn to the star with the gold ring, point at it and hold E." + far, -1}; if (!inSpace) return {"Travel to " + n, "You have a Warp Cell. Board your ship and climb to space.", -1};
    return {"Travel to " + n, "Turn to the star with the gold ring. Point at it and hold E to warp." + far, -1};
}

// ---- point at a star and go ---------------------------------------------------------------------------------------------------------
void Game::stepGuide(float dt, Input& in) {
    if (trip == curSys) trip = -1; if (trip < 0) tripAuto = false; aimStar = -1; if (!inSpace || dockT > 0) { warpT = 0; return; } float best = 0; auto M = marks(); for (int i = 0; i < (int)stars.size(); i++) if (starShown(i)) { vec3 d = starDir(i); float k = dot(d, camFwd); if (k < 0.9978f || starHidden(d)) continue; if (canReach(curSys, i)) k += 0.0008f; for (auto& m : M) if (m.at == i) k += 0.0015f; if (k > best) { best = k; aimStar = i; } } /* of several close together, the one with a ring round it, then one you can reach */
    bool busy = dockable() >= 0 || (sosKind >= 0 && length(sosP - ship.pos) < 110); if (screen != UI_NONE || aimStar < 0 || busy || !in.down['E']) { warpT = std::max(0.0f, warpT - dt * 3); return; }
    if (!canReach(curSys, aimStar)) { if (in.pressed['E']) { toast("That star is out of range. Go by way of a nearer one.", {1, 0.6f, 0.45f}); sfx(S_DENY); } return; } if (have(I_WARP) < 1 && !freeWarp()) { if (in.pressed['E']) { toast("You need a Warp Cell: 2 Alloy, 2 Circuits and 3 of any exotic. Press Tab.", {1, 0.6f, 0.45f}); sfx(S_DENY); } return; }
    if (warpT <= 0) sfx(S_SCAN, 0.9f, 0.5f); warpT += dt; shake = std::max(shake, 0.10f * warpT); if (warpT >= 1.1f) { int to = aimStar; warpT = 0; aimStar = -1; warp(to); }
}

// ---- drawing ---------------------------------------------------------------------------------------------------------------------------
void Game::drawStars(Scene& s) { // every star you know of hangs in the sky: gold when lit, violet when dark
    bool ground = !inSpace; float night = ground ? sat(1.25f - daylight() * 2.2f) : 1; if (docked() || night <= 0.02f || (inSpace && launchT > 0)) return; float R = ground ? 900.0f : 9000.0f, k = R / 1000; auto M = marks(); auto marked = [&](int i) { for (auto& m : M) if (m.at == i) return true; return false; };
    for (int i = 0; i < (int)stars.size(); i++) { if (!starShown(i)) continue; vec3 d = starDir(i, ground); if (!ground && starHidden(d)) continue; const StarSys& q = stars[(size_t)i]; bool dark = q.hush >= 1 && !q.lit, near = canReach(curSys, i); vec3 p = d * R, u = camR, v = camU; float tw = 0.9f + 0.1f * sinf(time * 2.3f + i * 1.7f), big = (near ? 1.0f : 0.62f) * (marked(i) ? 1.25f : 1.0f) * tw, a = night * (near ? 1.0f : 0.65f); vec3 c = q.lit ? !act2() || q.core ? vec3(1, 0.72f, 0.30f) : houseCol(holderOf(i)) : dark ? vec3(0.62f, 0.32f, 1.0f) : lerp(q.col, vec3(0.75f, 0.60f, 1.0f), q.hush * 0.6f);
        bill(s.padd, p, 34 * k * big, c, (q.lit ? 0.34f : 0.24f) * a); bill(s.padd, p, 11 * k * big, c, 0.75f * a); bill(s.padd, p, (dark ? 3.2f : 5.0f) * k * big, dark ? c : lerp(c, vec3(1), 0.75f), a); float L = (q.lit ? 40.0f : 24.0f) * k * big; // a cross of light, so it does not look like the background stars
        quadBeam(s.padd, p - u * L, p + u * L, 0.55f * k, c, 0.55f * a); quadBeam(s.padd, p - v * L, p + v * L, 0.55f * k, c, 0.55f * a); }
}
void Game::ringAround(float x, float y, float r, vec4 c, float w, float from, float part) { int n = std::max(12, (int)(r * 1.1f)); for (int i = 0; i < n; i++) { float a = from + TAU * part * i / n, b = from + TAU * part * (i + 1) / n; line(x + cosf(a) * r, y + sinf(a) * r, x + cosf(b) * r, y + sinf(b) * r, w, c); } }
vec4 Game::starInk(int i) const { const StarSys& s = stars[(size_t)i]; if (!s.lit) return s.hush >= 1 ? PUR : INK; if (!act2() || s.core) return AMB; const int h = holderOf(i); return h < 0 ? INK : vec4(houseCol(h), 1); } // what its name is written in
void Game::uiStars() {
    if (screen != UI_NONE || dockT > 0) return; if (inSpace) { // the sun in the middle of it all is the star itself, so say so
        vec3 q = scene.cam * -1.0f; float x, y, ex, ey; if (ren.project(q, W, H, x, y)) { float r = 30; if (ren.project(q + normalize(cross(q, scene.up)) * 430.0f, W, H, ex, ey)) r = hypotf(ex - x, ey - y); y += r + 14; const StarSys& s = stars[(size_t)curSys]; bool dark = s.hush >= 1 && !s.lit; if (x > 60 && x < W - 60 && y > 70 && y < H - 120) { std::string how = s.core ? starState(0) : s.lit ? act2() ? starState(curSys) : std::string("This star is lit") : dark ? "This star has gone dark. Light it from any planet here." : "This star is burning low. Light it from any planet here."; if (x - std::max(textW(how, 13.5f), textW(s.name, 17, 1)) / 2 < goalBox.z + 6) y = std::max(y, goalBox.w + 8); /* under the goal, not over it */ text(x, y, 17, s.name, starInk(curSys), 1, 1); text(x, y + 20, 13.5f, how, INK, 1); } } }
    bool ground = !inSpace; auto M = marks(); if (ground && (docked() || aboard || daylight() > 0.45f)) return; vec3 cr = normalize(cross(scene.fwd, scene.up)), cu = cross(cr, scene.fwd);
    for (int i = 0; i < (int)stars.size(); i++) {
        if (!starShown(i)) continue; const StarSys& s = stars[(size_t)i]; vec3 d = starDir(i, ground); bool hid = ground ? false : starHidden(d), near = canReach(curSys, i), dark = s.hush >= 1 && !s.lit; float x, y, k = dot(d, scene.fwd); bool on = ren.project(d * 900.0f, W, H, x, y) && x > 30 && x < W - 30 && y > 60 && y < H - 110; vec4 c = starInk(i); float look = sat((k - 0.972f) * 60);
        const Mark* mk = nullptr; std::string why; for (auto& m : M) if (m.at == i) { if (!mk) mk = &m; why += (why.empty() ? "" : ". ") + markText(m); } vec4 mc = mk && !mk->gold ? CYA : AMB;
        if (ground && (!on || (look < 0.5f && !mk) || world.raycast(scene.cam, d, 90, false).hit)) continue; std::string name = s.known || s.lit || s.core ? s.name : "Unnamed star";
        if (mk && on && !hid) { float r = (ground ? 21 : 24) + 3 * sinf(time * 4); ringAround(x, y, r, al(mc, ground ? 0.75f : 0.95f), ground ? 1.6f : 2.2f, time * 0.6f, 0.80f); }
        float a = mk || i == aimStar ? 1.0f : near ? std::max(0.55f, look) : look * 0.8f; if (on && !hid && a > 0.03f) { float ty = y + (mk ? 32 : 18), half = textW(name, 17) / 2 + 4; if (x - half < goalBox.z && ty < goalBox.w) { if (!mk) continue; x = goalBox.z + half; } /* the goal is written there */ text(x, ty, mk || i == aimStar ? 17 : 14.5f, name, al(c, a), 1, mk != nullptr); std::string sub = mk ? why : look > 0.35f ? (s.lit ? act2() && !s.core ? holderOf(i) < 0 ? "free" : holderOf(i) ? hbrief(holderOf(i)) : "yours" : "lit" : dark ? "dark" : "not lit") + std::string(near ? "" : ", out of range") : ""; if (!sub.empty()) text(x, ty + (mk ? 20 : 17), 13, sub, al(INK, 0.85f * a), 1); }
        if (mk && !ground && (!on || hid)) { float r = dot(d, cr), u = dot(d, cu), n = std::max(0.001f, hypotf(r, u)), dx = r / n, dy = -u / n, R = std::min(W, H) * 0.43f, X = W / 2 + dx * R, Y = clampf(H / 2 + dy * R, 130, H - 150); if (hid && on) { text(x, y + 14, 14, name + ", behind this", al(mc, 0.9f), 1); continue; } bool hs = hudShadow; hudShadow = false; tri(X + dx * 20, Y + dy * 20, X - dy * 12, Y + dx * 12, X + dy * 12, Y - dx * 12, mc); hudShadow = hs; int side = dx < -0.35f ? 0 : dx > 0.35f ? 2 : 1; float tx = X - (side == 1 ? 0 : dx * 26), ty = Y - (side == 1 ? dy * 34 : 0); text(tx, ty - 17, 15, name, mc, side, 1); text(tx, ty + 1, 13, why, INK, side); }
    }
    if (ground || aimStar < 0) return; const StarSys& s = stars[(size_t)aimStar]; bool near = canReach(curSys, aimStar), open = freeWarp(), cell = open || have(I_WARP) > 0; if (dockable() >= 0) return; if (targetPlanet() < 0 && wraiths.empty()) { text(W / 2, 74, 22, s.known || s.lit || s.core ? s.name : "Unnamed star", starInk(aimStar), 1, 1); text(W / 2, 102, 15, starState(aimStar), INK, 1); }
    if (warpT > 0) { ringAround(W / 2, H / 2, 34, {0, 0, 0, 0.5f}, 7, 0, 1); ringAround(W / 2, H / 2, 34, CYA, 5, -PI / 2, sat(warpT / 1.1f)); } if (near && cell) prompt("Hold E", "Warp to " + (s.known ? s.name : std::string("this star")) + (open ? std::string() : fmt(": 1 of %d Warp Cells", have(I_WARP))), H * 0.70f); else prompt("!", !near ? "Out of range. Warp to a nearer star first" : "You need a Warp Cell to go there", H * 0.70f);
}
