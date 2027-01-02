// Running costs, for whoever wants them: wages for captains and upkeep for what you own, once a minute, and the screen that lists every one of them.
// Off unless you ask for it. You never owe anything: whoever cannot be paid stops working until you can, and nothing is taken away.
#include <algorithm>
#include "game.h"
#include "uikit.h"

// ---- what each costs in a minute -------------------------------------------------------------------------------------------------------
static constexpr int WORK_UPKEEP[WORK_N] = {2, 2, 2, 3, 4, 6}; // in the order of WORKS. A great hall on the smallest place with a charter still brings in more than it takes
int Game::wageOf(int rank) const { return act2() ? 8 + 3 * rank : 1; } // before the Heart is lit a star brings two Lumen a minute, so everything is cheap
int Game::upkeepOf(int work) const { return WORK_UPKEEP[work]; }
int Game::upkeepPost(const Outpost& o) const { return ((int)o.m.size() + 4) / 5; } // one for every five machines, or part of five
int Game::upkeepBase() const { return act2() ? 3 : 1; }
std::vector<Game::Cost> Game::costList() const { // in the order they are paid
    std::vector<Cost> v; for (size_t i = 0; i < caps.size(); i++) { const Captain& c = caps[i]; v.push_back({BK_WAGES, (int)i, 0, c.name, (c.rank ? fmt("Captain, rank %d. ", c.rank) : std::string("Captain, new. ")) + capStatus(c), wageOf(c.rank), c.leave, c.unpaid}); }
    if (act2()) for (int s = 1; s < (int)stars.size(); s++) { const Market& m = markets[(size_t)s]; if (!m.holder) for (int k = 0; k < WORK_N; k++) if (m.works >> k & 1) v.push_back({BK_WORKS, s, k, std::string(WORKS[k].name) + " at " + stars[(size_t)s].name, WORKS[k].text, upkeepOf(k), (m.shut >> k & 1) != 0, (m.unpaid >> k & 1) != 0}); }
    for (size_t i = 0; i < posts.size(); i++) if (const Outpost& o = posts[i]; o.kindled && !o.m.empty()) v.push_back({BK_POSTS, (int)i, 0, o.name, fmt("Outpost with %d machine%s. One Lumen for every five", (int)o.m.size(), o.m.size() == 1 ? "" : "s"), upkeepPost(o), false, o.unpaid});
    for (size_t i = 0; i < bases.size(); i++) v.push_back({BK_HOMES, (int)i, 0, bases[i].name, "Your own star base", upkeepBase(), false, bases[i].unpaid});
    for (int s = 0; s < (int)stars.size(); s++) for (int p = 0; p < stars[(size_t)s].nPlanets; p++) if (const Place* q = placeOn(s, p); q && q->own >= 0) v.push_back({BK_HOMES, s, p + 1, "Your house in " + townName(stars[(size_t)s].pseed[p], (Biome)stars[(size_t)s].pbiome[p]), "It stays yours, paid or not", 1, false, q->unpaid});
    return v;
}
int Game::costAll() const { int n = 0; for (auto& c : costList()) if (!c.off) n += c.each; return n; }
void Game::setUnpaid(const Cost& c, bool no) {
    const size_t i = (size_t)c.id; if (c.kind == BK_WAGES) caps[i].unpaid = no; else if (c.kind == BK_WORKS) markets[i].unpaid = no ? markets[i].unpaid | 1 << c.sub : markets[i].unpaid & ~(1 << c.sub); else if (c.kind == BK_POSTS) posts[i].unpaid = no; else if (!c.sub) bases[i].unpaid = no; else if (Place* q = placeOn(c.id, c.sub - 1)) q->unpaid = no;
}

// ---- paying ------------------------------------------------------------------------------------------------------------------------------
void Game::payCosts(bool late) { // once a minute; late: only those still waiting, because you say so
    if (!charged()) return; int waited = 0, waiting = 0, sum = 0; std::string first; for (auto& c : costList()) { if (c.off) { if (c.unpaid) setUnpaid(c, false); continue; } sum += c.each; waited += c.unpaid; if (late && !c.unpaid) continue; const bool can = lumen >= c.each; if (can) gain(c.kind, -c.each); else if (!waiting++) first = c.name; if (c.unpaid == can) setUnpaid(c, !can); }
    if (waiting && !waited) { record("Not enough Lumen for your running costs. " + first + (waiting > 1 ? fmt(" and %d more wait for their pay", waiting - 1) : std::string(" waits for pay")) + ", and work again when you can pay.", {1, 0.5f, 0.4f}); sfx(S_ALARM, 0.35f, 1.2f); } else if (!waiting && waited) { record("Everybody is paid, and back at work.", {0.62f, 1, 0.72f}); sfx(S_KINDLE, 0.4f); }
    if (late || waiting) return; const int lasts = costLasts(); if (lasts < 0 || lasts >= 10) costTold = false; else if (lasts < 5 && !costTold) { costTold = true; record(fmt("Your running costs are %d Lumen a minute. What you have lasts about %d more minute%s. Sell something, or close what you can spare.", sum, std::max(1, lasts), lasts > 1 ? "s" : ""), {1, 0.85f, 0.5f}); sfx(S_SCAN, 0.4f, 0.8f); }
}
int Game::steadyPay() const { return act2() ? payAll() : 2 * litCount(); } // what comes in by itself every minute, captains not counted: what they bring depends on prices
int Game::costLasts() const { const int lose = costAll() - steadyPay(); return lose > 0 ? lumen / lose : -1; } // minutes until your Lumen is gone if nothing else comes in, or -1 when it does not shrink
void Game::setCosts(bool on) {
    if (creative) return; costs = on; costTold = false; if (!on) for (auto& c : costList()) if (c.unpaid) setUnpaid(c, false); record(on ? fmt("Running costs are on: %d Lumen a minute as things stand.", costAll()) : std::string("Running costs are off. Nothing you own costs anything."), {0.6f, 0.9f, 1}); sfx(S_CLICK);
}
void Game::setLeave(int i, bool on) { if (i < 0 || i >= (int)caps.size()) return; Captain& c = caps[(size_t)i]; if (on && c.state != CA_IDLE) return; c.leave = on; c.unpaid = false; sfx(S_CLICK); }
void Game::setShut(int s, int work, bool on) { Market& m = markets[(size_t)s]; m.shut = on ? m.shut | 1 << work : m.shut & ~(1 << work); m.unpaid &= ~(1 << work); if (act2()) refreshAdvice(); sfx(S_CLICK); }

// ---- the screen ----------------------------------------------------------------------------------------------------------------------------
void Game::uiCosts() {
    if (creative) { screen = UI_NONE; return; } rect(0, 0, W, H, {0, 0, 0, 0.5f}); const float w = std::min(900.0f, W - 40), h = std::min(660.0f, H - 32), x = W / 2 - w / 2, y = H / 2 - h / 2, rx = x + 20, rw = w - 40, low = y + h - 86; panel(x, y, w, h, "Running costs"); const auto v = costList(); const int n = (int)v.size(), all = costAll(), pay = steadyPay(), lasts = costLasts(); int owed = 0, waiting = 0; for (auto& c : v) if (c.unpaid) owed += c.each, waiting++;
    text(x + w - 24, y + 20, 18, moneyText(lumen) + " Lumen", CYA, 2);
    { const float bw = (rw - 20) / 3; auto tile = [&](int k, const std::string& head, const std::string& t, vec4 c) { float X = rx + (float)k * (bw + 10); rect(X, y + 58, bw, 62, {1, 1, 1, 0.05f}); text(X + 14, y + 65, 14, head, DIM); text(X + 14, y + 84, std::min(25.0f, 25 * (bw - 28) / std::max(1.0f, textW(t, 25))), t, c, 0, 1); };
      tile(0, costs ? "It costs you" : "It would cost you", moneyText(all) + " a minute", costs && all ? AMB : INK); tile(1, act2() ? "Charters pay you" : "Lit stars pay you", moneyText(pay) + " a minute", pay ? GRN : DIM); tile(2, "Without other income you", lasts < 0 ? std::string(pay > all ? fmt("gain %d a minute", pay - all) : "break even") : lasts < 1 ? "run out now" : lasts < 120 ? fmt("last %d min", lasts) : fmt("last %d hours", lasts / 60), lasts < 0 ? GRN : lasts < 10 ? RED : AMB); }
    float yy = wrap(rx + 4, y + 130, rw - 8, 14.5f, costs ? "Paid once a minute, from the top down. Whoever you cannot pay stops working until you can. You never owe anything, and nothing is taken away." : "This is off, so nothing below costs you anything. Turn it on and captains, buildings, outposts and homes are paid once a minute. You can turn it off again at any time.", INK) + 8;
    if (!n) wrap(rx + 4, yy + 8, rw - 8, 16, "You employ nobody and own nothing that needs looking after yet. Captains, buildings at your stars, outposts with machines, star bases and houses will be listed here.", DIM);
    else {
        const float rh = 42, cCost = rx + rw - 222, bx = rx + rw - 116; text(rx + 14, yy, 13, "Who and what", DIM); text(cCost, yy, 13, "A minute", DIM, 2); yy += 20; const int vis = std::min(n, std::max(1, (int)((low - yy + 0.5f) / rh))); costScr = clampf(costScr - in->wheel, 0, (float)(n - vis)); const int from = (int)costScr; auto fit = [&](float X, float Y, float s, const std::string& t, vec4 c, float most) { text(X, Y, std::min(s, s * most / std::max(1.0f, textW(t, s))), t, c); };
        for (int k = from; k < from + vis; k++, yy += rh) { const Cost& c = v[(size_t)k]; const vec4 col = c.off ? DIM : c.unpaid ? RED : costs ? GRN : INK; rect(rx, yy, rw, rh - 4, {1, 1, 1, 0.045f}); rect(rx, yy, 4, rh - 4, col); const float room = cCost - 70 - rx - 14; fit(rx + 14, yy + 2, 15.5f, c.name, c.off ? DIM : INK, room); fit(rx + 14, yy + 21, 12.5f, c.what, DIM, room); text(cCost, yy + 9, 16, c.off ? "0" : std::to_string(c.each), col, 2);
            if (costs) text(cCost + 46, yy + 10, 13, c.off ? c.kind == BK_WAGES ? "On leave" : "Closed" : c.unpaid ? "Not paid" : "Paid", col, 1);
            if (!costs) continue; if (c.kind == BK_WAGES) { const Captain& q = caps[(size_t)c.id]; const bool idle = q.state == CA_IDLE, call = (q.order == OR_TRADE && !q.failed && q.state != CA_ADRIFT) || q.state == CA_GUARD; if (button(bx, yy + 4, 108, 30, c.off ? fmt("Back: %d", c.each) : idle ? "Give leave" : call ? "Call home" : "Busy", idle || call, c.off, 14)) { if (idle) setLeave(c.id, !c.off); else recallCaptain(c.id); return; } }
            else if (c.kind == BK_WORKS && button(bx, yy + 4, 108, 30, c.off ? fmt("Open: %d", c.each) : "Close", true, c.off, 14)) { setShut(c.id, c.sub, !c.off); return; } }
        if (vis < n) { const int more = n - from - vis; text(rx + rw / 2, low + 2, 12.5f, more > 0 ? fmt("Scroll for %d more", more) : std::string("Scroll up for the others"), CYA, 1); }
    }
    { int64_t sum = 0; for (int k = BK_WAGES; k <= BK_HOMES; k++) sum -= bookAll[(size_t)k]; auto part = [&](int k) { return moneyText((int)std::min<int64_t>(-bookAll[(size_t)k], 2000000000)); }; text(rx + 4, low + 17, 13, sum ? "Paid so far: wages " + part(BK_WAGES) + ", buildings " + part(BK_WORKS) + ", outposts " + part(BK_POSTS) + ", homes " + part(BK_HOMES) + "." : std::string("Nothing paid so far."), DIM); }
    const float by = y + h - 50; if (button(x + 24, by, 150, 36, costs ? "Turn off" : "Turn on", true, !costs)) { setCosts(!costs); return; } if (waiting && button(x + 182, by, 210, 36, "Pay now: " + moneyText(owed) + " Lumen", lumen >= owed, lumen >= owed)) { payCosts(true); return; }
    if (button(x + w - 134, by, 110, 36, "Close")) screen = UI_NONE; if (button(x + w - 264, by, 122, 36, "Profits")) { profScr = 0; screen = UI_PROFITS; }
}
