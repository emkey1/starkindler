// Things in the distance must not pop in.  ./build/lin/sk <seed> farwalk [kind of world] [steps]: walks ahead and measures how much of the picture jumps in the steps of 2 cm that bring new land into reach
static int farwalk(int c, char** v) {
    wipe(); gPlat.pxW = 960; gPlat.pxH = 540; g = new Game; Game& G = *g; G.skipIntro = true; G.foes = 0; G.viewDist = getenv("VIEW") ? atoi(getenv("VIEW")) : 10; frames(2); const uint32_t seed = (uint32_t)atoi(v[1]); const int b = c > 3 ? atoi(v[3]) : 0, steps = c > 4 ? atoi(v[4]) : 9;
    G.newGame(seed); G.tut = Game::TUT_N; G.tips = ~0u; G.muteHints = true; G.stars[1].pbiome[1] = b; G.stars[1].pseed[1] = seed * 7 + (uint32_t)b * 13; G.enterPlanet(1, 1, {512, 120, 512}, false); G.mobs.clear();
    vec3 at(512, 0, 512); float best = -1; for (int i = 0; i < 400; i++) { const float x = h01(hash2(i, 1, seed)) * 1024, z = h01(hash2(i, 2, seed)) * 1024, h = G.planet.hmAt(x, z); if (b != BARREN && h < SEA + 2) continue; if (h > best) { best = h; at = {x, h, z}; } } // the best view there is
    float a0 = 0, low = 1e9f; for (int k = 0; k < 16; k++) { const float a = (float)k * TAU / 16; float s = 0; for (int d = 10; d < 260; d += 10) s += std::max(0.0f, G.planet.hmAt(at.x + sinf(a) * (float)d, at.z - cosf(a) * (float)d) - (best - (float)d * 0.05f)); if (s < low) { low = s; a0 = a; } }
    G.pl.yaw = a0; G.pl.pitch = -0.10f; G.pl.pos = at; G.pl.pos.y = best + 6; std::vector<uint8_t> was, now, then; long jumps = 0; double worst = 0, sum = 0;
    std::vector<float> stops; auto cell = [&](float d) { return (int)floorf((at.x + sinf(a0) * d) / CS) * 1000 + (int)floorf((at.z - cosf(a0) * d) / CS); }; for (float d = 0.5f; (int)stops.size() < steps; d += 0.02f) if (cell(d) != cell(d + 0.02f)) stops.push_back(d);
    for (int i = 0; i < steps * 3; i++) { const float d = stops[(size_t)i / 3] + 0.02f * (float)(i % 3); G.pl.pos.x = wrapf(at.x + sinf(a0) * d); G.pl.pos.z = wrapf(at.z - cosf(a0) * d); G.pl.vel = {}; G.tod = 0.12f; G.time = 5; G.mobs.clear(); G.toasts.clear(); G.tipQ.clear(); G.cardT = 99;
#ifndef OLD_FAR
        if (!i) { auto t0 = std::chrono::steady_clock::now(); G.world.finishFar(G.pl.pos, G.viewDist); printf("far: %.0f ms, %.0f MB, %zu pieces\n", std::chrono::duration<double, std::milli>(std::chrono::steady_clock::now() - t0).count(), (double)G.world.farQuads * 64 / 1048576, G.world.farQuads); }
#endif
        G.world.finishAll(G.pl.pos, G.viewDist); G.scene = Scene(); G.buildScene(G.scene); G.scene.time = 5 + (float)i / 30; if (i < 1) G.ren.draw(G.scene, {}); G.scene.time += 0; G.ren.draw(G.scene, {}); glReadBack(now); if (!i) shot("farwalk" + std::to_string(b));
        if (i % 3 == 2) { for (int y = 0; y + 12 <= 540; y += 12) for (int x = 0; x + 12 <= 960; x += 12) { int p[3] = {}, q[3] = {}, o[3] = {}; for (int yy = y; yy < y + 12; yy++) for (int xx = x; xx < x + 12; xx++) for (int k = 0; k < 3; k++) { o[k] += then[(size_t)((yy * 960 + xx) * 4 + k)]; p[k] += was[(size_t)((yy * 960 + xx) * 4 + k)]; q[k] += now[(size_t)((yy * 960 + xx) * 4 + k)]; } const double own = (abs(p[0] - q[0]) + abs(p[1] - q[1]) + abs(p[2] - q[2])) / 432.0, d = (abs(p[0] - o[0]) + abs(p[1] - o[1]) + abs(p[2] - o[2])) / 432.0 - own; /* more than the next step, with nothing new in it, changes there */ worst = std::max(worst, d); sum += std::max(0.0, d); jumps += d > 6; if (d > 6 && getenv("SEE")) printf("jump at %d: %d %d by %.0f\n", i, x, y, d); } } if (i % 3 && getenv("SEE")) shot("see" + std::to_string(i)); then = was; was = now; }
#ifndef OLD_FAR
    printf("far: drawn %d, %.0f MB\n", G.ren.farDrawn, (double)G.world.farQuads * 64 / 1048576);
#endif
    printf("world %d: %ld places jumped in %d steps, the worst by %.0f of 255, %.3f on average\n", b, jumps, steps, worst, sum / (80 * 45) / steps); return 0;
}
