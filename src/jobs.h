// Work done away from the main thread, such as growing and meshing chunks. On the Mac and in the
// tests that means threads. A browser page has Web Workers instead: each is a second copy of the
// game with memory of its own, so a job goes out as bytes and its answer comes back as bytes.
#pragma once
#include <cstdint>
#include <cstring>
#include <type_traits>
#include <vector>
#ifndef __wasm__
#include <condition_variable>
#include <future>
#include <mutex>
#include <thread>
#endif

struct Pack { // plain values written one after another
    std::vector<uint8_t> b;
    void raw(const void* p, size_t n) { b.insert(b.end(), (const uint8_t*)p, (const uint8_t*)p + n); }
    template <class T> void put(const T& v) { static_assert(std::is_trivially_copyable_v<T>); raw(&v, sizeof v); }
};
struct Unpack {
    const uint8_t *p, *e;
    void raw(void* d, size_t n) { if ((size_t)(e - p) < n) { memset(d, 0, n); p = e; return; } memcpy(d, p, n); p += n; }
    template <class T> T get() { static_assert(std::is_trivially_copyable_v<T>); T v; raw(&v, sizeof v); return v; }
};

enum JobKind { JOB_GROW, JOB_MESH, JOB_CAMP, JOB_SITES, JOB_FAR };
#ifdef __wasm__
std::vector<uint8_t> runJob(const uint8_t* job, size_t n);   // what a Web Worker does with one
int platWorkers();                                           // how many there are, 0 when the page may not have any
bool platSend(const std::vector<uint8_t>& job);              // hands one over; false when they all have enough to do
double platSeconds();
std::vector<uint8_t> campJob(Unpack in); void campFound(Unpack in); // captains.cpp
std::vector<uint8_t> sitesJob(Unpack in); void sitesFound(Unpack in); // places.cpp
#endif
