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

// A game controller. Sticks go from -1 to 1, up and right are more; triggers from 0 to 1.
// Buttons by bit: A B X Y, left and right shoulder, View, Menu, left and right stick pressed in, D-pad up, down, left, right.
struct Gamepad { bool on = false; int kind = 0; float lx = 0, ly = 0, rx = 0, ry = 0, lt = 0, rt = 0; uint32_t buttons = 0; }; // kind 1: PlayStation, whose buttons have other names

struct Platform {
    int pxW = 1280, pxH = 800;  // drawable size in pixels
    float scale = 1;            // pixels per point
    float renderScale = 1;      // 1 = native resolution
    bool smooth = true;         // smooth the edges of blocks once the picture is finished
    bool rays = true;           // rays of the sun past whatever stands in front of it
    bool fineShadows = true;    // a second, sharper shadow picture of the ground close by, and a wider first one
    bool softShadows = false;   // shadows get softer the further they fall
    bool grade = true;          // each kind of world and time of day has colours of its own
    bool leafLight = true;      // the sun shines through leaves and plants
    bool shine = true;          // ice, metal and polished stone catch the light
    bool waterSky = true;       // clouds, planets and stars in the water
    bool relief = false;        // the pictures on blocks stand out a little
    int trace = 0;              // ray tracing: 0 off, 1 shadows, 2 mirrors as well, 3 bounced light as well
    bool nearShadows() const { return fineShadows || trace; } // whether there is a second shadow picture of what is close by
    bool calm = false;          // no shaking or swaying camera, and only faint flashes
    Gamepad pad;
    bool captured = false, focused = true, quit = false;
    bool web = false;           // running in a browser page, which nobody quits from the inside
#ifdef STARKINDLER_DEV
    bool dev = true;            // Starkindler Dev, built with DEV=1: it has ways to try things out that a release does not have
#else
    bool dev = false;
#endif
    std::string saveDir = ".";
    float w() const { return pxW / scale; }
    float h() const { return pxH / scale; }
};
extern Platform gPlat;

void platCapture(bool on);
void platToggleFullscreen();
void platQuit();
void platSaves(const std::string& file, const std::string& name); // let the person have this journey as a file: shown in Finder, or handed out by the page
void platOpenSave();          // let them pick a save file to go on from; it comes back through appOpenSave, or the page's bring()

// Updates. The Mac app gets them from GitHub (mac/update.cpp). A browser always opens the newest version, so there it is NEVER.
struct Update { enum State { NEVER, IDLE, LOOKING, LATEST, NEWER, FAILED, FETCHING, CHECKING, INSTALLING, DONE } state = NEVER; std::string version, notes, error; float part = 0; bool automatic = true, offer = false; };
enum UpdateAct { UP_LOOK, UP_INSTALL, UP_CANCEL, UP_SKIP, UP_AUTO };
Update platUpdate();
void platUpdateDo(UpdateAct a);

// Implemented by the game, called by the platform layer.
void appInit();
void appFrame(double dt, Input& in);
void appAudio(float* stereo, int frames, int rate); // called on the audio thread
void appOpenSave(const char* path); // the person picked a save file to go on from
int appBring(const uint8_t* d, size_t n); // the same, with what is in the file: 1 opened, 0 not a save, 2 no room for it
void appUpdates();                  // the menu asked for them
std::string appSaveFile();          // the file of the journey under way, saved just now, or of the last one played
void appShutdown();
