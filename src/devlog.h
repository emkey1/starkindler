// Optional play-test log. It is only written when the given folder already exists, so a
// normal install never creates it. Holds timing, errors and a few captured frames.
#pragma once
#include <cstdint>
#include <string>
void devLogInit(const std::string& dir);
bool devLogOn();
void devLog(const std::string& line);
void devImage(const char* name, int w, int h, const uint8_t* rgba); // half-size PNG
bool writePng(const std::string& path, int w, int h, const uint8_t* rgb);
