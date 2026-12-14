#include "audio.h"
#include <SDL3/SDL.h>
#include <dolphin/ai.h>
#include <musyx/synthdata.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static s16 out[PC_AUDIO_FRAMES * 2];
static s16 movie[240 * 2];
static unsigned movieFrames, cursor;

static void refill(void) {
  for (unsigned i = 0; i < movieFrames; ++i, ++cursor) {
    movie[2 * i] = (s16)cursor;
    movie[2 * i + 1] = (s16)-cursor;
  }
  AIInitDMA((uintptr_t)movie, movieFrames * 4);
}

static bool verifyDma(unsigned size) {
  movieFrames = size;
  cursor = 0;
  AIDCallback old = AIRegisterDMACallback(refill);
  refill();
  AIStartDMA();
  bool ok = pcAudioDmaBuffer() == movie;
  for (int i = 0; i < 9; ++i) {
    pcAudioTick(out);
    for (int j = 0; j < PC_AUDIO_FRAMES; ++j) {
      int expected = i * PC_AUDIO_FRAMES + j;
      if (out[j * 2] != -expected || out[j * 2 + 1] != expected)
        ok = false;
    }
  }
  AIStopDMA();
  AIRegisterDMACallback(old);
  printf("AI %u frames: %s\n", size, ok ? "OK" : "failed");
  return ok;
}

static u32 updates;
static u32 streamUpdate(void* a, u32 n, void* b, u32 m, u32 user) {
  updates += n + m;
  return n + m;
}

static bool verifyPcm(void) {
  s16 pcm[320];
  for (int i = 0; i < 320; ++i)
    pcm[i] = (i % 32 < 16) ? 4096 : -4096;
  u32 id = sndStreamAllocEx(255, pcm, 320, 16000, 127, 127, 0, 0, 0, 0,
                            SND_STREAM_DEFAULT, streamUpdate, 0, NULL);
  if (id == SND_ID_ERROR)
    return false;
  for (int i = 0; i < 10; ++i)
    pcAudioTick(out);
  int changes = 0;
  bool ok = true;
  for (int i = 0; i < PC_AUDIO_FRAMES; ++i) {
    if (out[2 * i] != 0 || abs(out[2 * i + 1]) > 5000)
      ok = false;
    if (i && (out[2 * i - 1] < 0) != (out[2 * i + 1] < 0))
      ++changes;
  }
  sndStreamFree(id);
  for (int i = 0; i < 4; ++i)
    pcAudioTick(out);
  ok = ok && changes == 5;
  printf("16 kHz PCM stream: %s (%d sign changes)\n", ok ? "OK" : "failed", changes);
  return ok;
}

static void aux(u8 reason, SND_AUX_INFO* info, void* target) {
  if (reason == SND_AUX_REASON_BUFFERUPDATE) {
    for (int i = 0; i < SND_AUX_BLOCKSIZE; ++i) {
      if (info->data.bufferUpdate.left[i])
        *(bool*)target = true;
    }
  }
}

static bool verifyStream(const char* root) {
  char path[2048];
  snprintf(path, sizeof(path), "%s/bgm/bg2011l.dsp", root);
  size_t size;
  u8* data = SDL_LoadFile(path, &size);
  if (!data || size < 96 + 16384) {
    SDL_free(data);
    return false;
  }
  SND_ADPCMSTREAM_INFO info;
  u32 rate;
  pcReadDspHeader(data, &rate, info.coefTab);
  u32 flags = SND_STREAM_ADPCM | SND_STREAM_INACTIVE | SND_STREAM_MANUALARAMUPD;
  u32 length = 16384 / 8 * 14;
  u32 id = sndStreamAllocEx(255, data + 96, length, rate, 127, 0, 0, 127, 127, 0, flags,
                            streamUpdate, 0, &info);
  if (id == SND_ID_ERROR) {
    SDL_free(data);
    return false;
  }
  bool a = false, b = false;
  sndSetAuxProcessingCallbacks(0, aux, &a, 255, SND_ID_ERROR, aux, &b, 255, SND_ID_ERROR);
  sndStreamARAMUpdate(id, 0, length, 0, 0);
  bool ok = sndStreamActivate(id);
  updates = 0;
  unsigned peak = 0;
  for (int i = 0; i < 400; ++i) {
    pcAudioTick(out);
    for (int j = 0; j < PC_AUDIO_FRAMES; ++j) {
      unsigned level = abs(out[2 * j]);
      if (level > peak)
        peak = level;
      if (out[2 * j + 1])
        ok = false;
    }
  }
  sndStreamFree(id);
  sndSetAuxProcessingCallbacks(0, NULL, NULL, 255, SND_ID_ERROR, NULL, NULL, 255, SND_ID_ERROR);
  SDL_free(data);
  ok = ok && peak && a && b && updates > length * 2;
  printf("ADPCM stream, pan, aux A/B: %s (%u samples consumed)\n", ok ? "OK" : "failed", updates);
  return ok;
}

bool verifyAudio(const char* root) {
  if (!verifyDma(160) || !verifyDma(240) || !verifyPcm() || !verifyStream(root))
    return false;
  unsigned count = 0;
  for (int id = 0; id <= 223; ++id) {
    if (!dataGetFX(id))
      continue;
    for (int i = 0; i < 5; ++i)
      pcAudioTick(out);
    u32 voice = sndFXStartEx(id, 127, 64, 0);
    bool sound = false;
    for (int i = 0; i < 100; ++i) {
      pcAudioTick(out);
      for (int j = 0; j < PC_AUDIO_FRAMES * 2; ++j)
        sound |= out[j] != 0;
    }
    if (voice == SND_ID_ERROR || !sound) {
      fprintf(stderr, "Silent or invalid effect %d\n", id);
      return false;
    }
    ++count;
    sndSilence();
  }
  printf("Audible effects: %u\n", count);
  return count == 217;
}
