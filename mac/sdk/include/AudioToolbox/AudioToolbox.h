#pragma once
#include <stdint.h>
typedef struct { double mSampleRate; uint32_t mFormatID, mFormatFlags, mBytesPerPacket, mFramesPerPacket, mBytesPerFrame, mChannelsPerFrame, mBitsPerChannel, mReserved; } AudioStreamBasicDescription;
typedef struct OpaqueAudioQueue* AudioQueueRef;
typedef struct AudioQueueBuffer { const uint32_t mAudioDataBytesCapacity; void* const mAudioData; uint32_t mAudioDataByteSize; void* mUserData; const uint32_t mPacketDescriptionCapacity; void* const mPacketDescriptions; uint32_t mPacketDescriptionCount; } AudioQueueBuffer;
typedef AudioQueueBuffer* AudioQueueBufferRef;
typedef void (*AudioQueueOutputCallback)(void* user, AudioQueueRef q, AudioQueueBufferRef b);
enum { kAudioFormatLinearPCM = 0x6C70636D, kAudioFormatFlagIsFloat = 1, kAudioFormatFlagIsPacked = 8 };
extern "C" int32_t AudioQueueNewOutput(const AudioStreamBasicDescription* f, AudioQueueOutputCallback cb, void* user, void* runloop, const void* mode, uint32_t flags, AudioQueueRef* out);
extern "C" int32_t AudioQueueAllocateBuffer(AudioQueueRef q, uint32_t n, AudioQueueBufferRef* out);
extern "C" int32_t AudioQueueEnqueueBuffer(AudioQueueRef q, AudioQueueBufferRef b, uint32_t n, const void* d);
extern "C" int32_t AudioQueueStart(AudioQueueRef q, const void* t);
extern "C" int32_t AudioQueueStop(AudioQueueRef q, unsigned char immediate);
