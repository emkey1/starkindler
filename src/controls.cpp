// Keys the player has changed, and game controllers. Both end up as the keys and mouse the rest of the game already knows, so nothing
// else has to ask where a press came from. said() does the same for words: "Press E" names the key or button that really does it.
#include "game.h"
#include "uikit.h"

struct Act { int key; const char* what; }; // key: what the game listens for, and the key it is on to begin with. The order is the one in settings.txt: new ones go at the end
static const Act ACTS[KEY_N] = {{'W', "Forward, faster"}, {'S', "Back, slower"}, {'A', "Left"}, {'D', "Right"}, {K_SPACE, "Jump, jetpack, rise"}, {K_SHIFT, "Sprint, boost"}, {'E', "Use, talk, land, dock"}, {'F', "Scan"}, {'H', "Use a Medgel"}, {'L', "Helmet lamp"},
    {'C', "Research, sink"}, {K_TAB, "Backpack, crafting"}, {'M', "Star map"}, {'N', "Planet map"}, {'T', "Houses and trade"}, {'O', "Your places"}, {'J', "Codex"}, {'K', "Log"}, {'V', "Cockpit view"}, {'B', "Unfold a base"}, {'P', "Circuits: pause, run"}, {'G', "Circuits: one step"}, {'R', "Circuits: slow"}};
static int actOf(int key) { for (int i = 0; i < KEY_N; i++) if (ACTS[i].key == key) return i; return -1; }
static bool mayBe(int k) { return (k >= 'A' && k <= 'Z') || k == K_SPACE || k == K_SHIFT || k == K_TAB || (k >= K_LEFT && k <= K_DOWN) || (k > 32 && k < 127 && strchr(";',./[]\\`-=", k)); } // numbers, Esc, Enter, Ctrl, Cmd and the F keys stay as they are: a browser has its own plans for some of them
static std::string keyName(int k) { switch (k) { case K_SPACE: return "Space"; case K_SHIFT: return "Shift"; case K_TAB: return "Tab"; case K_LEFT: return "Left arrow"; case K_RIGHT: return "Right arrow"; case K_UP: return "Up arrow"; case K_DOWN: return "Down arrow"; } return std::string(1, (char)k); }

void Game::keysBack() { for (int i = 0; i < KEY_N; i++) keyFor[i] = ACTS[i].key; keysOwn = false; }
void Game::setKey(int act, int key) { // if the key already does something, the two change places, so that nothing is ever left without one
    if (act < 0 || act >= KEY_N || !mayBe(key)) return; for (int i = 0; i < KEY_N; i++) if (i != act && keyFor[i] == key) keyFor[i] = keyFor[act];
    keyFor[act] = key; keysOwn = false; for (int i = 0; i < KEY_N; i++) keysOwn |= keyFor[i] != ACTS[i].key;
}
std::string Game::keysText() const { std::string s; for (int k : keyFor) s += fmt("%02x", k); return s; }
void Game::keysFrom(const char* t) { // a file that makes no sense leaves the keys as they were made
    keysBack(); int v[KEY_N], n = 0; for (; n < KEY_N && t[n * 2] && t[n * 2 + 1]; n++) { unsigned k = 0; if (sscanf(t + n * 2, "%2x", &k) != 1) return; v[n] = (int)k; }
    for (int i = n; i < KEY_N; i++) { auto used = [&](int k) { for (int j = 0; j < i; j++) if (v[j] == k) return true; return false; }; v[i] = ACTS[i].key; if (used(v[i])) for (int k : std::string("PGRXZYUQ,.;'[]-=/")) if (!used(k) && actOf(k) < 0) { v[i] = k; break; } for (int k = 'A'; k <= 'Z' && used(v[i]); k++) v[i] = k; } /* an older file knows fewer keys, and may have given one of the new ones away */ for (int i = 0; i < KEY_N; i++) { if (!mayBe(v[i])) return; for (int j = 0; j < i; j++) if (v[j] == v[i]) return; }
    for (int i = 0; i < KEY_N; i++) { keyFor[i] = v[i]; keysOwn |= v[i] != ACTS[i].key; }
}

// ---- the controller -----------------------------------------------------------------------------------------------
enum { A_, B_, X_, Y_, LB_, RB_, VIEW_, MENU_, L3_, R3_, UP_, DOWN_, LEFT_, RIGHT_, LT_, RT_ };
static const char* padName(int b) { static const char* const N[2][16] = {{"A", "B", "X", "Y", "LB", "RB", "View", "Menu", "L3", "R3", "D-pad up", "D-pad down", "D-pad left", "D-pad right", "LT", "RT"}, {"Cross", "Circle", "Square", "Triangle", "L1", "R1", "Create", "Options", "L3", "R3", "D-pad up", "D-pad down", "D-pad left", "D-pad right", "L2", "R2"}}; return N[gPlat.pad.kind == 1][b]; }
static std::string padKey(int key) {
    switch (key) { case 'W': case 'S': case 'A': case 'D': return "Left stick"; case K_SPACE: return padName(A_); case K_SHIFT: return padName(L3_); case 'E': return padName(X_); case 'C': return padName(B_); case K_TAB: case 'I': return padName(Y_); case 'F': return padName(UP_); case 'H': return padName(DOWN_); case 'N': return padName(LEFT_); case 'M': return padName(RIGHT_); case 'T': return padName(VIEW_); case 'L': case 'V': return padName(R3_); case K_ESC: return padName(MENU_); case '2': return padName(RB_); }
    if (key == 'P' || key == 'G' || key == 'R') return std::string(padName(VIEW_)) + " + " + padName(key == 'P' ? Y_ : key == 'G' ? X_ : B_); const std::string v = std::string(padName(VIEW_)) + " + D-pad "; switch (key) { case 'J': return v + "up"; case 'K': return v + "down"; case 'O': return v + "left"; case 'B': return v + "right"; } return keyName(key);
}
static float bent(float v) { float a = fabsf(v); if (a < 0.16f) return 0; a = std::min(1.0f, (a - 0.16f) / 0.80f); return (v < 0 ? -1.0f : 1.0f) * a * (0.25f + 0.75f * a); } // nothing in the middle, fine near it, fast at the edge

Input& Game::controls(float dt, Input& from) {
    if (screen != UI_KEYS) askKey = -1; const Gamepad& p = gPlat.pad; const bool here = p.on && gPlat.focused;
    uint32_t now = here ? p.buttons : 0; if (here && p.lt > (padWas >> LT_ & 1 ? 0.25f : 0.45f)) now |= 1u << LT_; if (here && p.rt > (padWas >> RT_ & 1 ? 0.25f : 0.45f)) now |= 1u << RT_;
    const uint32_t hit = now & ~padWas, up = padWas & ~now; padWas = now; const float lx = here ? p.lx : 0, ly = here ? p.ly : 0, rx = bent(here ? p.rx : 0), ry = bent(here ? p.ry : 0);
    bool hand = fabsf(from.mx - handX) + fabsf(from.my - handY) > 3 || fabsf(from.dx) + fabsf(from.dy) > 3 || from.mpressed[0] || from.mpressed[1]; for (bool b : from.pressed) hand |= b; handX = from.mx; handY = from.my;
    if (hit || fabsf(lx) > 0.4f || fabsf(ly) > 0.4f || rx != 0 || ry != 0) { if (!padUsed) { curX = from.mx; curY = from.my; if (curX < 8 || curY < 8 || curX > gPlat.w() - 8 || curY > gPlat.h() - 8) { curX = gPlat.w() / 2; curY = gPlat.h() / 2; } } padUsed = true; } else if (hand || !p.on) padUsed = false;
    if (askKey >= 0) { // waiting for the key that somebody wants
        int k = 0; for (int i = 0; i < K_COUNT && !k; i++) if (from.pressed[i]) k = i; mixed = from; for (bool& b : mixed.pressed) b = false; for (bool& b : mixed.down) b = false; mixed.text.clear();
        if (k == K_ESC || (hit >> B_ & 1)) askKey = -1; else if (k && mayBe(k)) { setKey(askKey, k); askKey = -1; prefs(true); sfx(S_CLICK); } else if (k) { sfx(S_DENY); keySays = "That one stays as it is. Letters, Space, Shift, Tab, arrows and signs can move."; } if (!(hit & (1u << A_))) return mixed;
    } else { if (!keysOwn && !padUsed && !up) return from; mixed = from; }
    if (keysOwn && askKey < 0) { for (int i = 0; i < K_COUNT; i++) if (mayBe(i) && (i != 'I' || !keyFree('I'))) mixed.down[i] = mixed.pressed[i] = false; for (int i = 0; i < KEY_N; i++) { mixed.down[ACTS[i].key] = from.down[keyFor[i]]; mixed.pressed[ACTS[i].key] = from.pressed[keyFor[i]]; } }
    Input& m = mixed; if (!padUsed && !up) return m; auto held = [&](int b) { return (now >> b & 1) != 0; }; auto went = [&](int b) { return (hit >> b & 1) != 0; }; auto key = [&](int b, int k) { m.down[k] |= held(b); m.pressed[k] |= went(b); }; auto mouse = [&](int b, int k) { m.mdown[k] |= held(b); m.mpressed[k] |= went(b); m.mreleased[k] |= (up >> b & 1) != 0; };
    if (captureWanted()) {
        const float far2 = lx * lx + ly * ly; if (far2 > 0.09f) { const float a = sqrtf(far2) * 0.38f; m.down['W'] |= ly > a; m.down['S'] |= ly < -a; m.down['D'] |= lx > a; m.down['A'] |= lx < -a; }
        if (went(L3_)) padRun = !padRun; else if (far2 < 0.04f && !aboard && !inSpace) padRun = false; m.down[K_SHIFT] |= padRun || held(L3_); m.pressed[K_SHIFT] |= went(L3_); // press the stick once and you run until you stop
        m.dx += rx * 1080 * dt; m.dy -= ry * 820 * dt; key(A_, K_SPACE); if (held(VIEW_) && circuitsHere()) { key(Y_, 'P'); key(X_, 'G'); key(B_, 'R'); } else { key(B_, 'C'); key(X_, 'E'); key(Y_, K_TAB); } key(R3_, aboard || inSpace ? 'V' : 'L'); key(MENU_, K_ESC); mouse(RT_, 0); mouse(LT_, 1); if (went(LB_)) m.wheel += 1; if (went(RB_)) m.wheel -= 1;
        if (held(VIEW_)) { if (went(VIEW_)) padMix = false; padMix |= went(X_) || went(Y_) || went(B_) || went(UP_) || went(DOWN_) || went(LEFT_) || went(RIGHT_); m.pressed['J'] |= went(UP_); m.pressed['K'] |= went(DOWN_); m.pressed['O'] |= went(LEFT_); key(RIGHT_, 'B'); } else { key(UP_, 'F'); key(DOWN_, 'H'); key(LEFT_, 'N'); key(RIGHT_, 'M'); if ((up >> VIEW_ & 1) && !padMix) m.pressed['T'] = true; }
    } else { // a menu: the left stick moves the pointer, and the right one scrolls
        padRun = false; const float w = gPlat.w(), h = gPlat.h(), sx = bent(lx) * 1050 * dt, sy = -bent(ly) * 1050 * dt; curX = clampf(curX + sx, 2, w - 2); curY = clampf(curY + sy, 2, h - 2); m.mx = curX; m.my = curY; m.dx += sx; m.dy += sy; mouse(A_, 0); mouse(RT_, 0); mouse(X_, 1); mouse(LT_, 1); if (went(Y_) || held(Y_)) { mouse(Y_, 0); m.down[K_SHIFT] = true; }
        padRoll += ry * 14 * dt; if (went(UP_)) padRoll += 1; if (went(DOWN_)) padRoll -= 1; m.wheel += padRoll; padRoll = 0; m.pressed[K_ESC] |= went(B_) || went(MENU_); padMix = true;
    }
    return m;
}
bool Game::keyFree(int k) const { for (int v : keyFor) if (v == k) return false; return true; } // I opens the backpack as Tab does, until it is given something else to do
void Game::pointer() { if (!padUsed || captureWanted()) return; const float x = curX, y = curY; tri(x - 1, y - 3, x - 1, y + 25, x + 20, y + 18, {0, 0, 0, 0.9f}); tri(x + 1, y + 1, x + 1, y + 20, x + 15, y + 15, {1, 0.86f, 0.55f, 1}); }

// ---- what a key is called ------------------------------------------------------------------------------------------
std::string Game::keyCalled(int key) const { if (padUsed) return padKey(key); int a = actOf(key); return keyName(a >= 0 ? keyFor[a] : key); }
std::string Game::said(const std::string& t) const {
    if ((!keysOwn && !padUsed) || t.empty()) return t; auto letter = [](char c) { return isalnum((unsigned char)c) != 0; }; const size_t n = t.size(); std::string o;
    if (n == 1) return t[0] == 'I' ? padUsed ? padKey('I') : keyFree('I') ? t : keyCalled(K_TAB) : actOf(t[0]) >= 0 ? keyCalled(t[0]) : t;
    const std::string RT = padName(RT_), LT = padName(LT_), A = padName(A_), X = padName(X_), Y = padName(Y_), bumps = std::string(padName(LB_)) + " or " + padName(RB_);
    const std::pair<const char*, std::string> SWAP[] = {{"left mouse button", "right trigger"}, {"left button", "right trigger"}, {"Left mouse", RT}, {"Right mouse", LT}, {"right-click", "use " + LT + " on"}, {"Right-click to unfold", LT + " unfolds"}, {"Right-click splits", X + " splits"}, {"Right-click", "Use " + LT}, {"Shift-click", Y}, {"Click to", "Press " + A + " to"}, {"Click it", "Press " + A + " on it"}, {"Click takes", A + " takes"}, {"Click the", "Press " + A + " on the"}, {"Mouse steer", "Right stick steer"}, {"The mouse steers", "The right stick steers"}, {"Move the mouse", "Move the right stick"}, {"Press 1 to 9 or scroll", "Press " + bumps}, {"Press 2 to hold", std::string("Press ") + padName(RB_) + " to reach"}, {"Scroll", "Use the right stick"}, {"Press ? at any time to see every key. Been here before? Esc lets you skip these steps", std::string(padName(MENU_)) + " has a page with every button, and lets you skip these steps"}, {"Press ?", "Open the guide in the " + std::string(padName(MENU_)) + " menu"}, {"WASD", "Left stick"}, {"W/S", "Left stick"}, {"W sets", "the left stick sets"}};
    if (padUsed) { if (t == "Mouse") return "Right stick"; if (t == "Click") return A; if (t == "Wheel") return bumps; }
    for (size_t i = 0; i < n;) {
        if (i && letter(t[i - 1])) { o += t[i++]; continue; } bool did = false;
        if (padUsed) for (auto& s : SWAP) if (size_t k = strlen(s.first); !t.compare(i, k, s.first) && (i + k >= n || !letter(t[i + k]))) { o += s.second; i += k; if (!strcmp(s.first, "right-click") && !t.compare(i, 4, " the")) {} did = true; break; }
        if (did) continue; if (!isupper((unsigned char)t[i])) { o += t[i++]; continue; }
        size_t e = i; while (e < n && letter(t[e])) e++; const std::string w = t.substr(i, e - i); const char next = e < n ? t[e] : 0;
        if (w == "WASD") { std::string a; bool one = true; for (char c : w) one &= keyCalled(c).size() == 1; for (char c : w) a += (one || a.empty() ? "" : "/") + keyCalled(c); o += a; }
        else if (w == "Space" && t.compare(e, 5, " base")) o += keyCalled(K_SPACE); else if (w == "Shift") o += keyCalled(K_SHIFT); else if (w == "Tab") o += keyCalled(K_TAB); else if (w == "Esc" && padUsed) o += keyCalled(K_ESC);
        else if (w.size() == 1 && w != "A" && w != "I" && next != '\'' && actOf(w[0]) >= 0) { // a letter by itself is a key only where the words around it say so: planets have names like Vessa V
            static const char* const BEFORE[] = {"ress ", "old ", " with ", "    ", "/", " or ", " then ", "up, "}; bool key = !i && (next == '/' || !t.compare(e, 6, " opens")); for (auto b : BEFORE) { size_t k = strlen(b); key |= i >= k && !t.compare(i - k, k, b); } key |= !t.compare(e, 9, " sets the") || !t.compare(e, 5, " goes"); o += key ? keyCalled(w[0]) : w; }
        else o += w;
        i = e;
    }
    return o;
}

// ---- the page where keys are changed -------------------------------------------------------------------------------
void Game::uiKeys() {
    rect(0, 0, W, H, {0, 0, 0, 0.55f}); constexpr int ROWS = (KEY_N + 1) / 2; const float rh = 36, w = 780, h = 62 + ROWS * rh + 104, x = W / 2 - w / 2, y = H / 2 - h / 2, cw = (w - 66) / 2; panel(x, y, w, h, "Change keys"); const int plain = plainWords++;
    for (int i = 0; i < KEY_N; i++) {
        const float X = x + 22 + (float)(i / ROWS) * (cw + 22), Y = y + 62 + (float)(i % ROWS) * rh; const bool ask = askKey == i, own = keyFor[i] != ACTS[i].key; text(X, Y + 9, 15.5f, ACTS[i].what, ask ? AMB : INK);
        if (button(X + cw - 150, Y + 1, 150, 32, ask ? "Press a key" : keyName(keyFor[i]), true, ask)) { askKey = ask ? -1 : i; keySays.clear(); } else if (own && !ask) rect(X + cw - 156, Y + 5, 3, 26, AMB);
    }
    const float fy = y + h - 96; rect(x + 22, fy, w - 44, 1, {1, 0.74f, 0.4f, 0.25f});
    if (askKey >= 0 && !keySays.empty()) text(x + 22, fy + 12, 14, keySays, RED); else text(x + 22, fy + 12, 14, askKey >= 0 ? "If that key already does something, the two change places. Esc leaves it as it was." : "Click a key, then press the one you want. The game's own words change with it.", INK);
    text(x + 22, fy + 34, 14, gPlat.pad.on ? "Controller connected. Its buttons are fixed: Keys and how to play lists them." : "A game controller works too: connect it and press a button.", DIM);
    if (button(x + 22, fy + 56, 150, 32, "Usual keys", keysOwn)) { keysBack(); askKey = -1; prefs(true); } if (button(x + w - 132, fy + 54, 110, 36, "Back", true, true)) { askKey = -1; screen = UI_SETTINGS; } plainWords = plain;
}
// What each button does, in the place of the keys while a controller is in use.
void Game::padGuide(float x, float y, float cw, float gap, float& low) {
    struct Row { std::string cap; const char* what; }; const std::string v = std::string(padName(VIEW_)) + " + "; const int plain = plainWords++;
    const std::vector<Row> COL[3] = {{{"Left stick", "Walk. Press it in to sprint."}, {"Right stick", "Look around"}, {padName(A_), "Jump. Hold it in the air for the jetpack."}, {padName(RT_), "Beam: mine and fight"}, {padName(LT_), "Place the block you hold, or use what you point at"}, {padName(X_), "Talk to people. Use doors, the ship, machines, animals"}, {std::string(padName(LB_)) + " " + padName(RB_), "Pick an item"}, {padName(B_), "Research. Sink, in water"}, {padName(R3_), "Helmet lamp"}},
        {{"Left stick", "Faster, slower, and sideways over a planet"}, {"Right stick", "Steer"}, {padName(L3_), "Boost. In space, the pulse drive. Again to stop"}, {std::string(padName(A_)) + " " + padName(B_), "Rise and sink, over a planet"}, {padName(X_), "Land. In space, dock, or hold it to warp to the star ahead"}, {padName(RT_), "Laser, in space"}, {padName(R3_), "Cockpit view"}, {v + "right", "In space, unfold a base of your own"}},
        {{padName(Y_), "Backpack and crafting"}, {padName(UP_), "Scan"}, {padName(DOWN_), "Use a Medgel"}, {padName(LEFT_), "Planet map"}, {padName(RIGHT_), "Star map"}, {padName(VIEW_), "Trade and houses, or research at first"}, {v + "up", "Codex"}, {v + "down", "Log"}, {v + "left", "Where your places are"}, {padName(MENU_), "Pause and settings"}, {"In menus", ""}}}; 
    for (int c = 0; c < 3; c++) { const float X = x + (float)c * (cw + gap); float Y = y; for (auto& r : COL[c]) { if (r.cap == "In menus") { Y = wrap(X, Y + 3, cw, 13, std::string("In menus: left stick points, right stick scrolls, ") + padName(A_) + " clicks, " + padName(X_) + " right-clicks, " + padName(Y_) + " is five at once, " + padName(B_) + " goes back.", DIM, 1.2f); continue; } keyCap(X, Y, r.cap, 11.5f, {1, 1, 1, 0.94f}); Y = std::max(Y + 21, wrap(X + 106, Y + 2, cw - 106, 14, r.what, INK, 1.18f)) + 4; } low = std::max(low, Y); } plainWords = plain;
}
