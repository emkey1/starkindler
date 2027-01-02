// What your captains bring in: counting it as it comes, and the screen that puts all of them side by side.
#include <algorithm>
#include "game.h"
#include "uikit.h"

// ---- counting ----------------------------------------------------------------------------------------------------------------------
static constexpr float PAY_STEP = 300, ENOUGH = 600; // five minutes to a part, twelve parts to the hour; and how long a route is flown before its rate says anything
void Game::capEarns(Captain& c, int n) { c.earned = std::min(c.earned, 1000000000) + n; capPaid[0] += n; }
void Game::stepPay(float dt) {
    if (caps.empty()) return; capSeen = std::min(capSeen + dt, 3600.0f); capPayT += dt; while (capPayT >= PAY_STEP) { capPayT -= PAY_STEP; for (size_t k = PAY_N; k-- > 1;) capPaid[k] = capPaid[k - 1]; capPaid[0] = 0; }
    for (auto& c : caps) if (c.order == OR_TRADE) c.since += dt;
}
int Game::capHour() const { int n = 0; for (int v : capPaid) n += v; return n; }
int Game::capRate(const Captain& c) const { return c.order == OR_TRADE && c.since >= ENOUGH ? (int)((float)c.route / c.since * 3600) : -1; } // Lumen an hour on the route they fly now, or -1 while it is too soon to say
bool Game::capPoor(const Captain& c) const { // far behind the others: less than half of what the one in the middle makes
    int mine = capRate(c); if (mine < 0) return false; std::vector<int> v; for (auto& q : caps) if (int r = capRate(q); r >= 0) v.push_back(r); if (!mine) return true; if (v.size() < 3) return false; std::sort(v.begin(), v.end()); return mine * 2 < v[v.size() / 2];
}

// ---- the screen ----------------------------------------------------------------------------------------------------------------------
void Game::uiCaptains() {
    rect(0, 0, W, H, {0, 0, 0, 0.5f}); const float w = std::min(960.0f, W - 40), h = std::min(660.0f, H - 32), x = W / 2 - w / 2, y = H / 2 - h / 2, rx = x + 20, rw = w - 40, low = y + h - 62; panel(x, y, w, h, "Captains"); const bool war = act2(); const int n = (int)caps.size();
    text(x + w - 24, y + 22, 15, fmt("You lead %d of %d. ", n, capMax()) + (war ? capMax() < CAP_MOST ? fmt("Your house brings one more at rank %d", capNext()) : std::string("That is the most there is") : capMax() < 6 ? std::string("Every star you light adds one") : std::string("The Heart comes first")), CYA, 2);
    int all = 0, busy = 0, lost = 0, idle = 0, poor = 0; for (auto& c : caps) { all += c.earned; busy += c.state != CA_IDLE && c.state != CA_ADRIFT; lost += c.state == CA_ADRIFT; idle += c.state == CA_IDLE; poor += capPoor(c); }
    { const float bw = (rw - 20) / 3; auto tile = [&](int k, const char* head, const std::string& v, vec4 c) { float X = rx + (float)k * (bw + 10); rect(X, y + 58, bw, 62, {1, 1, 1, 0.05f}); text(X + 14, y + 65, 14, head, DIM); text(X + 14, y + 84, 25, v, c, 0, 1); }; const int m = (int)(capSeen / 60);
      tile(0, "Earned for you in all", moneyText(all) + " Lumen", AMB); tile(1, capSeen >= 3600 ? "In the last hour" : m < 2 ? "Counting from now on" : "", moneyText(capHour()) + " Lumen", GRN); if (capSeen < 3600 && m >= 2) text(rx + bw + 24, y + 65, 14, fmt("In the last %d minutes", m), DIM); tile(2, "At work", fmt("%d of %d", busy, n), busy < n ? AMB : INK); }
    float yy = y + 130; const float cRoute = rx + rw * 0.25f, cLast = rx + rw * 0.66f, cRate = rx + rw * 0.765f, cAll = rx + rw * 0.87f, bx = rx + rw - 88;
    if (!n) wrap(rx + 4, yy + 8, rw - 8, 16, war ? "Nobody flies for you yet. A pilot looks for work past the arch at any trading base: hire one, then give them a trade route on the star map. What they earn shows up here." : "Nobody flies for you yet. A pilot looks for work past the arch at any trading base. They light stars, haul ore and survey, and once the Heart is lit they trade for you.", INK);
    else {
        text(rx + 14, yy, 13, "Captain", DIM); text(cRoute, yy, 13, "What they do", DIM); text(cLast, yy, 13, "Last sale", DIM, 2); text(cRate, yy, 13, "An hour", DIM, 2); text(cAll, yy, 13, "In all", DIM, 2); yy += 20;
        std::vector<int> o; for (int i = 0; i < n; i++) o.push_back(i); auto rank = [&](int i) { const Captain& c = caps[(size_t)i]; return c.state == CA_ADRIFT ? 0 : c.state == CA_IDLE ? 1 : capPoor(c) ? 2 : 3; }; std::stable_sort(o.begin(), o.end(), [&](int a, int b) { return rank(a) < rank(b); }); // whoever needs you comes first
        const float rh = clampf((low - yy) / (float)n, 44, 54); const int vis = std::min(n, std::max(1, (int)((low - yy + 0.5f) / rh))); crewScr = clampf(crewScr - in->wheel, 0, (float)(n - vis)); const int from = (int)crewScr; auto fit = [&](float X, float Y, float s, const std::string& t, vec4 c, float most) { text(X, Y, std::min(s, s * most / std::max(1.0f, textW(t, s))), t, c); };
        for (int k = from; k < from + vis; k++, yy += rh) { const int i = o[(size_t)k]; const Captain& c = caps[(size_t)i]; const int q = rank(i), rate = capRate(c); const bool trade = c.order == OR_TRADE; const vec4 col = q == 0 ? RED : q < 3 ? AMB : GRN; const float a = yy + 5, b = yy + rh - 24;
            rect(rx, yy, rw, rh - 4, {1, 1, 1, 0.045f}); rect(rx, yy, 4, rh - 4, col); fit(rx + 14, a, 16, c.name, INK, cRoute - rx - 24); fit(rx + 14, b, 12.5f, std::string(TRAIT_NAME[c.trait]) + (c.rank ? fmt(", rank %d", c.rank) : std::string(", new")), DIM, cRoute - rx - 24);
            const float room = cLast - 66 - cRoute; const std::string home = stars[(size_t)c.home].name, at = c.target >= 0 ? stars[(size_t)c.target].name : home; fit(cRoute, a, 15, q == 0 ? "Adrift at " + at : q == 1 ? std::string("No work") : trade ? home + " and " + at : capStatus(c), q < 2 ? col : INK, room);
            fit(cRoute, b, 12.5f, q == 0 ? std::string("Fly there and help, or send a tug for 40 Lumen") : q == 1 ? "Waiting at " + home + " for orders" : q == 2 ? std::string("Earns little here. Another star may pay more") : trade ? capStatus(c) : c.state == CA_GUARD ? std::string("Guards earn nothing, and keep raiders away") : std::string("Not a trade route"), q == 2 ? AMB : DIM, room);
            const float mid = yy + rh / 2 - 12; if (trade && c.last == LAST_ROBBED) text(cLast, mid + 1, 14, "Robbed", RED, 2); else text(cLast, mid, 15.5f, trade && c.last >= 0 ? (c.last ? "+" : "") + moneyText(c.last) : "-", trade && c.last > 0 ? INK : DIM, 2); text(cRate, mid, 15.5f, rate >= 0 ? moneyText(rate) : trade ? "Too soon" : "-", rate >= 0 ? q == 2 ? AMB : GRN : DIM, 2); text(cAll, mid, 15.5f, moneyText(c.earned), c.earned ? INK : DIM, 2);
            if (button(bx, yy + (rh - 4) / 2 - 15, 80, 30, q == 3 ? "Show" : q == 0 ? "Help" : "Orders", true, q < 3, 15)) { capSel = i; capScr = (float)i; browse = -1; mapSel = c.target >= 0 ? c.target : c.home; screen = UI_MAP; sfx(S_CLICK); return; } }
        if (vis < n) text(rx + rw / 2, low + 2, 12.5f, from + vis < n ? fmt("Scroll for %d more", n - from - vis) : std::string("Scroll up for the others"), CYA, 1);
    }
    { std::string t = lost ? lost == 1 ? "One is adrift and needs help." : fmt("%d are adrift and need help.", lost) : idle ? (idle == 1 ? std::string("One has no work.") : fmt("%d have no work.", idle)) + " Press Orders, then pick a star." : poor ? std::string("Press Orders to call one home who earns little.") : n ? std::string("After their own fifth. Hiring and tugs are not taken off.") : std::string(); text(x + 24, y + h - 38, 13.5f, t, lost ? RED : idle || poor ? AMB : DIM); }
    if (button(x + w - 134, y + h - 50, 110, 36, "Close")) screen = UI_NONE; if (button(x + w - 264, y + h - 50, 122, 36, "Star map (M)")) { mapSel = -1; screen = UI_MAP; }
}
