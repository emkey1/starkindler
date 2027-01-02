// Where the money comes from and where it goes: a book that always adds up to what you have, and the screen that shows it.
#include <algorithm>
#include "game.h"
#include "uikit.h"

// ---- the book ------------------------------------------------------------------------------------------------------------------------
// What you own is your Lumen and what the crates aboard cost you, so buying crates is no loss and selling them is a profit or a loss at once.
// Every change goes under a heading: whoever knows better says which, and all the rest counts as a reward or as spending.
static constexpr float PAY_STEP = 300; // five minutes to a part, twelve parts to the hour
int64_t Game::worth() const { int64_t n = lumen; for (int v : paidFor) n += v; return n; }
void Game::book(int kind) {
    const int64_t now = worth(), d = now - bookAt; bookAt = now; if (!bookOn) { bookOn = true; return; } if (!d) return; const size_t k = (size_t)(kind >= 0 ? kind : d > 0 ? BK_REWARD : BK_SPENT); bookAll[k] += d; bookHour[k][0] += d;
}
void Game::gain(int kind, int n) { book(); lumen += n; book(kind); }
void Game::bookFresh() { bookOn = false; bookAt = 0; bookAll = {}; bookHour = {}; bookT = bookSeen = 0; starPaid.clear(); }
void Game::stepBook(float dt) { book(); bookSeen += dt; bookT += dt; while (bookT >= PAY_STEP) { bookT -= PAY_STEP; for (auto& q : bookHour) { for (size_t k = PAY_N; k-- > 1;) q[k] = q[k - 1]; q[0] = 0; } } }
int64_t Game::lastHour(int kind) const { int64_t n = 0; for (int64_t v : bookHour[(size_t)kind]) n += v; return n; }
void Game::payCharters() { book(); lumen = std::min(lumen, 1900000000) + payAll(); book(BK_CHARTER); starPaid.resize(stars.size()); for (int s = 1; s < (int)stars.size(); s++) starPaid[(size_t)s] += payOf(s); }

// ---- the screen ----------------------------------------------------------------------------------------------------------------------
void Game::uiProfits() {
    book(); rect(0, 0, W, H, {0, 0, 0, 0.5f}); const float w = std::min(960.0f, W - 40), h = std::min(660.0f, H - 32), x = W / 2 - w / 2, y = H / 2 - h / 2, lx = x + 20, lw = w * 0.535f, rx = lx + lw + 20, rw = x + w - 20 - rx, low = y + h - 62; panel(x, y, w, h, "Profits"); const bool war = act2(); const int m = (int)(bookSeen / 60);
    auto money = [&](int64_t v) { return (v < 0 ? "-" : "") + moneyText((int)std::min<int64_t>(v < 0 ? -v : v, 2000000000)); }; auto col = [&](int64_t v) { return v > 0 ? GRN : v < 0 ? RED : DIM; }; auto fit = [&](float X, float Y, float s, const std::string& t, vec4 c, float most) { text(X, Y, std::min(s, s * most / std::max(1.0f, textW(t, s))), t, c); };
    const std::string span = bookSeen >= 3600 ? std::string("In the last hour") : m < 2 ? std::string("Counting from now on") : fmt("In the last %d minutes", m); int64_t hour = 0, all = 0; for (int k = 0; k < BK_N; k++) { hour += lastHour(k); all += bookAll[(size_t)k]; } const int pay = war ? payAll() : 2 * litCount();
    { const float bw = (w - 60) / 3; auto tile = [&](int k, const std::string& head, const std::string& v, vec4 c) { float X = lx + (float)k * (bw + 10); rect(X, y + 58, bw, 62, {1, 1, 1, 0.05f}); text(X + 14, y + 65, 14, head, DIM); text(X + 14, y + 84, 25, v, c, 0, 1); };
      tile(0, "You have", moneyText(lumen) + " Lumen", AMB); tile(1, span, (hour > 0 ? "+" : "") + money(hour) + " Lumen", hour ? col(hour) : INK); tile(2, war ? "Charters pay you" : "Lit stars pay you", moneyText(pay) + " a minute", pay ? GRN : DIM); }
    // where it comes from, and where it goes
    static const char* const NAME[BK_N] = {"Charters", "Captains", "Your own trading", "Lit stars", "Rewards and finds", "Building at your stars", "Everything else you bought", "Wages", "Upkeep of buildings", "Upkeep of outposts", "Upkeep of homes"};
    static const char* const WHAT[BK_N] = {"Paid once a minute, star by star", "After their own fifth", "Sales, less what you paid and your tools' share", "2 Lumen a minute each, until the Heart is lit", "Errands, seasons, fights, and things you sold", "Buildings, orders and gifts to the docks", "Ships, hiring, research, gear and repairs", "Captains, once a minute", "What you built at your stars", "One Lumen for every five machines", "Star bases and houses"};
    float yy = y + 132; const float c1 = lx + lw * 0.755f, c2 = lx + lw - 10; text(lx + 12, yy, 13, "What earns and what costs", DIM); text(c1, yy, 13, bookSeen >= 3600 || m < 2 ? std::string("Last hour") : fmt("Last %d min", m), DIM, 2); text(c2, yy, 13, "Since counting", DIM, 2); yy += 20;
    std::vector<int> o; for (int k = 0; k < BK_N; k++) if (k == BK_LIGHT ? !war || bookAll[BK_LIGHT] : k == BK_CHARTER || k == BK_TRADE || k == BK_BUILD ? war || bookAll[(size_t)k] : k <= BK_SPENT || bookAll[(size_t)k]) o.push_back(k); int64_t most = 1; for (int k : o) most = std::max(most, std::abs(lastHour(k)));
    const float rh = clampf((low - 74 - yy) / (float)o.size(), 22, 48); const bool tight = rh < 36; for (int k : o) { const int64_t a = lastHour(k), b = bookAll[(size_t)k]; const float mid = yy + rh / 2 - 11; rect(lx, yy, lw, rh - 4, {1, 1, 1, 0.045f}); rect(lx, yy, 4, rh - 4, col(a ? a : b)); if (a) { vec4 q = col(a); q.w = 0.16f; rect(lx + 4, yy, std::max(2.0f, (lw - 4) * (float)((double)std::abs(a) / (double)most)), rh - 4, q); }
        const float room = lw * 0.56f; fit(lx + 14, tight ? mid : yy + 3, 15.5f, NAME[k], INK, room); if (!tight) fit(lx + 14, yy + rh - 21, 12, WHAT[k], DIM, room); text(c1, mid, 15.5f, (a > 0 ? "+" : "") + money(a), col(a), 2); text(c2, mid, 15.5f, (b > 0 ? "+" : "") + money(b), b < 0 ? RED : b ? INK : DIM, 2); yy += rh; }
    rect(lx, yy + 1, lw, 1, {1, 1, 1, 0.25f}); text(lx + 14, yy + 9, 16, "Profit", INK); text(c1, yy + 8, 17, (hour > 0 ? "+" : "") + money(hour), col(hour), 2); text(c2, yy + 8, 17, (all > 0 ? "+" : "") + money(all), all ? col(all) : DIM, 2); yy += 34;
    { const int64_t in = worth() - lumen; const int hrs = (int)(bookSeen / 3600), left = (int)(bookSeen / 60) % 60; std::string t = left + hrs == 0 ? std::string("Counting begins now.") : "Counting began " + (hrs ? fmt("%d h %d min", hrs, left) : fmt("%d min", left)) + " of play ago."; if (in > 0) t += " The crates aboard cost you " + money(in) + " Lumen. They count once you sell them."; wrap(lx + 2, yy, lw - 4, 12.5f, t, DIM, 1.2f); }
    // the charters, star by star
    yy = y + 132; std::vector<int> v; int64_t gone = 0; for (int s = 1; war && s < (int)stars.size(); s++) { if (!markets[(size_t)s].holder) v.push_back(s); else if (s < (int)starPaid.size()) gone += starPaid[(size_t)s]; } std::stable_sort(v.begin(), v.end(), [&](int a, int b) { return payOf(a) > payOf(b); }); const int n = (int)v.size(); auto paid = [&](int s) { return s < (int)starPaid.size() ? starPaid[(size_t)s] : 0; };
    const float d1 = rx + rw * 0.645f, d2 = rx + rw - 66; text(rx + 12, yy, 13, n ? fmt("Your %d charter%s", n, n == 1 ? "" : "s") : std::string("Your charters"), DIM); if (n) { text(d1, yy, 13, "A minute", DIM, 2); text(d2, yy, 13, "So far", DIM, 2); } yy += 20;
    if (!n) wrap(rx + 4, yy + 6, rw - 8, 15, war ? "You hold no charter yet. Sell goods at a star until more than half of its trade is yours. It then pays you Lumen every minute." : "Charters come once the Heart is lit. A star whose trade is mostly yours then pays you Lumen every minute.", INK);
    else {
        const float end = low - 42 - (gone ? 20.0f : 0.0f), sh = 42; const int vis = std::min(n, std::max(1, (int)((end - yy + 0.5f) / sh))); profScr = clampf(profScr - in->wheel, 0, (float)(n - vis)); const int from = (int)profScr;
        for (int k = from; k < from + vis; k++, yy += sh) { const int s = v[(size_t)k], p = payOf(s); const Market& q = markets[(size_t)s]; rect(rx, yy, rw, sh - 4, {1, 1, 1, 0.045f}); rect(rx, yy, 4, sh - 4, {houseCol(0), 1}); const float room = rw * 0.645f - 72; fit(rx + 14, yy + 2, 15, stars[(size_t)s].name, INK, room); fit(rx + 14, yy + 20, 12, std::string(GRADE_NAME[q.grade]) + (standing(s, WK_HALL) ? ", great hall" : ""), DIM, room); text(d1, yy + 9, 15.5f, moneyText(p), p ? GRN : DIM, 2); text(d2, yy + 9, 15.5f, money(paid(s)), paid(s) ? INK : DIM, 2);
            if (button(rx + rw - 58, yy + 5, 52, 28, "Show", true, false, 13.5f)) { mapSel = s; capSel = browse = -1; screen = UI_MAP; sfx(S_CLICK); return; } }
        if (gone) { text(rx + 14, end + 2, 13, "Charters you no longer hold", DIM); text(d2, end + 2, 13, money(gone), DIM, 2); }
        const int more = n - from - vis; if (vis < n) text(rx + rw / 2, low - 38, 12.5f, more > 0 ? fmt("Scroll for %d more", more) : std::string("Scroll up for the others"), CYA, 1); wrap(rx + 2, low - 20, rw - 4, 12.5f, "Growing a place raises its pay. A great hall triples it.", DIM);
    }
    if (!creative && button(x + 24, y + h - 50, 220, 36, costs ? fmt("Running costs: %d a minute", costAll()) : "Running costs: off", true, false, 15)) { costScr = 0; screen = UI_COSTS; return; }
    if (button(x + w - 134, y + h - 50, 110, 36, "Close")) screen = UI_NONE; if (button(x + w - 264, y + h - 50, 122, 36, "Star map (M)")) { mapSel = -1; screen = UI_MAP; } if (button(x + w - 394, y + h - 50, 122, 36, "Captains")) { crewScr = 0; screen = UI_CAPTAINS; }
}
