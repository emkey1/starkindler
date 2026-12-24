// Platform interface: everything the game needs from the operating system.
#pragma once
#include <cstdint>
#include <string>

enum Key {
    K_BACKSPACE = 8, K_TAB = 9, K_ENTER = 13, K_ESC = 27, K_SPACE = 32,
    // letters and digits use their upper-case ASCII code
    K_SHIFT = 128, K_CTRL, K_ALT, K_CMD, K_LEFT, K_RIGHT, K_UP, K_DOWN,
    K_F1, K_F2, K_F3, K_F4, K_F5, K_F6, K_F7, K_F8, K_F9, K_F10, K_F11, K_F12,
    K_COUNT = 256
};

struct Input {
    bool down[K_COUNT] = {}, pressed[K_COUNT] = {};
    bool mdown[3] = {}, mpressed[3] = {}, mreleased[3] = {}; // left, right, middle
    float dx = 0, dy = 0, wheel = 0;                         // since last frame
    float mx = 0, my = 0;                                    // points, origin top-left
    std::string text;
    void endFrame() {
        for (bool& b : pressed) b = false;
        for (int i = 0; i < 3; i++) mpressed[i] = mreleased[i] = false;
        dx = dy = wheel = 0; text.clear();
    }
    void releaseAll() { for (bool& b : down) b = false; for (bool& b : mdown) b = false; }
};

struct Platform {
    int pxW = 1280, pxH = 800;  // drawable size in pixels
    float scale = 1;            // pixels per point
    float renderScale = 1;      // 1 = native resolution
    bool captured = false, focused = true, quit = false;
    bool web = false;           // running in a browser page, which nobody quits from the inside
    std::string saveDir = ".";
    float w() const { return pxW / scale; }
    float h() const { return pxH / scale; }
};
extern Platform gPlat;

void platCapture(bool on);
void platToggleFullscreen();
void platQuit();
void platSaves();             // show the person where their save is, so they can copy it or bring one in

// Implemented by the game, called by the platform layer.
void appInit();
void appFrame(double dt, Input& in);
void appAudio(float* stereo, int frames, int rate); // called on the audio thread
void appOpenSave(const char* path); // the person picked a save file to go on from
void appShutdown();
