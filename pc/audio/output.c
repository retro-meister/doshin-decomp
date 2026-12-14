#include "audio.h"
#include "wav.h"
#include <stdlib.h>
#include <SDL3/SDL.h>
#include <dolphin/ai.h>
#include <musyx/sal.h>
#include <string.h>

static SDL_AudioStream* stream;
static SDL_Mutex* mutex;
static FILE* dump;
static u32 dumpBytes;
static SDL_Thread* silentThread;
static SDL_AtomicInt silentRunning;
static SND_SOME_CALLBACK synth;
static bool offline;
static s16 music[PC_AUDIO_FRAMES * 2];
static struct {
  AIDCallback callback;
  s16* data;
  u32 frames;
  u32 pos;
  bool playing;
} dma;

void pcAudioOffline(bool value) { offline = value; }
bool pcAudioPlaying(void) { return stream != NULL; }

void AIInit(u8* stack) {
  if (!mutex) {
    mutex = SDL_CreateMutex();
    const char* path = getenv("DOSHIN_WAV");
    if (path) {
      dump = fopen(path, "wb");
      if (dump) {
        dumpBytes = 0;
        wavHeader(dump, 0);
      } else {
        perror(path);
      }
    }
  }
}

void hwDisableIrq(void) { SDL_LockMutex(mutex); }
void hwEnableIrq(void) { SDL_UnlockMutex(mutex); }
void pcAudioLock(void) { hwDisableIrq(); }
void pcAudioUnlock(void) { hwEnableIrq(); }
void hwIRQEnterCritical(void) { hwDisableIrq(); }
void hwIRQLeaveCritical(void) { hwEnableIrq(); }

void hwInitIrq(void) {
  AIInit(NULL);
  hwDisableIrq();
}

void hwExitIrq(void) {
  if (silentThread) {
    SDL_SetAtomicInt(&silentRunning, 0);
    SDL_WaitThread(silentThread, NULL);
    silentThread = NULL;
  }
  if (stream) {
    SDL_DestroyAudioStream(stream);
    stream = NULL;
    SDL_QuitSubSystem(SDL_INIT_AUDIO);
  }
  if (dump) {
    rewind(dump);
    wavHeader(dump, dumpBytes);
    fclose(dump);
    dump = NULL;
  }
  SDL_DestroyMutex(mutex);
  mutex = NULL;
}

AIDCallback AIRegisterDMACallback(AIDCallback callback) {
  hwDisableIrq();
  AIDCallback old = dma.callback;
  dma.callback = callback;
  hwEnableIrq();
  return old;
}

void AIInitDMA(uintptr_t address, u32 length) {
  hwDisableIrq();
  dma.data = (s16*)address;
  dma.frames = length / 4;
  dma.pos = 0;
  hwEnableIrq();
}

void AIStopDMA(void) {
  hwDisableIrq();
  dma.playing = false;
  hwEnableIrq();
}

s16* pcAudioDmaBuffer(void) { return dma.data; }

void* pcAudioDmaState(size_t* size) {
  *size = sizeof(dma);
  return &dma;
}
u32 AIGetDMALength(void) { return dma.frames * 4; }
u32 AIGetDMABytesLeft(void) { return (dma.frames - dma.pos) * 4; }
BOOL AIGetDMAEnableFlag(void) { return dma.playing; }

void pcAudioTick(s16* stereo) {
  hwDisableIrq();
  if (synth)
    synth();
  else
    memset(music, 0, sizeof(music));
  memcpy(stereo, music, sizeof(music));
  for (int i = 0; i < PC_AUDIO_FRAMES && dma.playing; ++i) {
    if (dma.pos == dma.frames) {
      dma.pos = 0;
      if (dma.callback)
        dma.callback();
    }
    if (!dma.playing || !dma.data || !dma.frames)
      break;
    for (int c = 0; c < 2; ++c) {
      int index = i * 2 + c;
      int sum = stereo[index] + dma.data[dma.pos * 2 + (1 - c)];
      stereo[index] = (s16)CLAMP(sum, -32768, 32767);
    }
    ++dma.pos;
  }
  if (dump && dumpBytes <= UINT32_MAX - 36 - sizeof(music))
    dumpBytes += (u32)fwrite(stereo, 1, sizeof(music), dump);
  hwEnableIrq();
}

static void SDLCALL feed(void* user, SDL_AudioStream* output, int needed, int total) {
  s16 stereo[PC_AUDIO_FRAMES * 2];
  for (; needed > 0; needed -= (int)sizeof(stereo)) {
    pcAudioTick(stereo);
    if (!SDL_PutAudioStreamData(output, stereo, sizeof(stereo)))
      break;
  }
}

static int SDLCALL silentClock(void* user) {
  s16 stereo[PC_AUDIO_FRAMES * 2];
  Uint64 next = SDL_GetTicks();
  while (SDL_GetAtomicInt(&silentRunning)) {
    pcAudioTick(stereo);
    next += 5;
    Uint64 now = SDL_GetTicks();
    if (next > now)
      SDL_Delay((Uint32)(next - now));
    else if (now - next > 50)
      next = now;
  }
  return 0;
}

static bool startDevice(void) {
  if (offline || stream || silentThread)
    return true;
  SDL_AudioSpec spec = {SDL_AUDIO_S16, 2, PC_AUDIO_RATE};
  if (SDL_InitSubSystem(SDL_INIT_AUDIO)) {
    stream = SDL_OpenAudioDeviceStream(SDL_AUDIO_DEVICE_DEFAULT_PLAYBACK, &spec, feed, NULL);
    if (stream && SDL_ResumeAudioStreamDevice(stream))
      return true;
    if (stream)
      SDL_DestroyAudioStream(stream);
    stream = NULL;
    SDL_QuitSubSystem(SDL_INIT_AUDIO);
  }
  SDL_Log("Audio unavailable: %s", SDL_GetError());
  SDL_SetAtomicInt(&silentRunning, 1);
  silentThread = SDL_CreateThread(silentClock, "MusyX", NULL);
  return silentThread != NULL;
}

void AIStartDMA(void) {
  hwDisableIrq();
  dma.playing = true;
  hwEnableIrq();
  startDevice();
}

bool salInitAi(SND_SOME_CALLBACK callback, u32 flags, u32* rate) {
  synth = callback;
  synthInfo.numSamples = PC_AUDIO_FRAMES / 5;
  *rate = PC_AUDIO_RATE;
  return true;
}

bool salStartAi(void) { return startDevice(); }
void* salAiGetDest(void) { return music; }

bool salExitAi(void) {
  synth = NULL;
  memset(&dma, 0, sizeof(dma));
  return true;
}
