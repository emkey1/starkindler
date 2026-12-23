#include <sys/stat.h>
#include <algorithm>
#include <cstdint>
#include <cstdio>
#include <ctime>
#include <vector>
#include "devlog.h"
static std::string gDir; static FILE* gLog;
void devLogInit(const std::string& dir) { struct stat st; if (stat(dir.c_str(), &st) != 0) return; gDir = dir; gLog = fopen((dir + "/log.txt").c_str(), "a"); devLog("---- start ----"); }
bool devLogOn() { return gLog != nullptr; }
void devLog(const std::string& s) { if (!gLog) return; time_t t = time(nullptr); char b[32]; strftime(b, 32, "%H:%M:%S", localtime(&t)); fprintf(gLog, "%s %s\n", b, s.c_str()); fflush(gLog); }
bool writePng(const std::string& path, int w, int h, const uint8_t* rgb) { // stored (uncompressed) deflate blocks
    FILE* f = fopen(path.c_str(), "wb"); if (!f) return false; static uint32_t T[256]; if (!T[1]) for (uint32_t i = 0; i < 256; i++) { uint32_t c = i; for (int k = 0; k < 8; k++) c = c & 1 ? 0xEDB88320u ^ (c >> 1) : c >> 1; T[i] = c; }
    auto be = [](std::vector<uint8_t>& v, uint32_t x) { for (int i = 3; i >= 0; i--) v.push_back((uint8_t)(x >> (i * 8))); };
    auto chunk = [&](const char* t, const std::vector<uint8_t>& d) { std::vector<uint8_t> o; be(o, (uint32_t)d.size()); o.insert(o.end(), t, t + 4); o.insert(o.end(), d.begin(), d.end()); uint32_t c = ~0u; for (size_t i = 4; i < o.size(); i++) c = T[(c ^ o[i]) & 255] ^ (c >> 8); be(o, ~c); fwrite(o.data(), 1, o.size(), f); };
    fwrite("\x89PNG\r\n\x1a\n", 1, 8, f); std::vector<uint8_t> ih; be(ih, (uint32_t)w); be(ih, (uint32_t)h); for (uint8_t c : {8, 2, 0, 0, 0}) ih.push_back(c); chunk("IHDR", ih);
    std::vector<uint8_t> raw; raw.reserve((size_t)(w * 3 + 1) * h); for (int y = 0; y < h; y++) { raw.push_back(0); raw.insert(raw.end(), rgb + (size_t)y * w * 3, rgb + (size_t)(y + 1) * w * 3); }
    std::vector<uint8_t> z = {0x78, 1}; uint32_t a = 1, b = 0; for (uint8_t c : raw) { a = (a + c) % 65521; b = (b + a) % 65521; } for (size_t i = 0; i < raw.size(); i += 65535) { size_t n = std::min<size_t>(65535, raw.size() - i); z.push_back(i + n == raw.size()); z.push_back((uint8_t)n); z.push_back((uint8_t)(n >> 8)); z.push_back((uint8_t)~n); z.push_back((uint8_t)(~n >> 8)); z.insert(z.end(), raw.begin() + (long)i, raw.begin() + (long)(i + n)); } be(z, b << 16 | a); chunk("IDAT", z); chunk("IEND", {}); fclose(f); return true;
}
void devImage(const char* name, int w, int h, const uint8_t* p) {
    if (!gLog) return; int W = w / 2, H = h / 2; std::vector<uint8_t> o((size_t)W * H * 3); for (int y = 0; y < H; y++) for (int x = 0; x < W; x++) for (int c = 0; c < 3; c++) o[((size_t)y * W + x) * 3 + c] = (uint8_t)((p[((size_t)y * 2 * w + x * 2) * 4 + c] + p[((size_t)y * 2 * w + x * 2 + 1) * 4 + c] + p[((size_t)(y * 2 + 1) * w + x * 2) * 4 + c] + p[((size_t)(y * 2 + 1) * w + x * 2 + 1) * 4 + c]) / 4); writePng(gDir + "/" + name, W, H, o.data());
}
