#ifndef DOSHIN_PC_AUDIO_H
#define DOSHIN_PC_AUDIO_H

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

enum { PC_AUDIO_RATE = 32000, PC_AUDIO_FRAMES = 160 };

bool pcPushGroup(uint16_t id, const void* project, size_t projectSize,
                 const void* pool, size_t poolSize, const void* dir, size_t dirSize,
                 const void* samples, size_t sampleSize);
void pcFreeGroups(void);
uint32_t pcReadAudioWord(const void* data);
void pcReadDspHeader(const void* data, uint32_t* rate, int16_t coef[8][2]);
void pcAudioLock(void);
void pcAudioUnlock(void);
void pcAudioOffline(bool offline);
bool pcAudioPlaying(void);
int16_t* pcAudioDmaBuffer(void);
void pcAudioTick(int16_t* stereo);

typedef struct {
  uint32_t offset;
  uint32_t size;
} PcAramRegion;

uint8_t* pcAramMemory(size_t* size);
uint32_t pcAramSamples(void);
size_t pcAramStreams(PcAramRegion* regions, size_t max);
void* pcAudioDmaState(size_t* size);
void pcAudioSetAllocator(void* (*allocate)(size_t), void (*release)(void*));

#ifdef __cplusplus
}
#endif
#endif
