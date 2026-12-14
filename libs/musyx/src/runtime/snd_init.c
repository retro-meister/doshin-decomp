#include "musyx/assert.h"
#ifdef TARGET_PC
#include "musyx/sal.h"
#endif
#include "musyx/hardware.h"
#include "musyx/s3d.h"
#include "musyx/seq.h"
#include "musyx/stream.h"
#include "musyx/synth.h"
#include "musyx/synthdata.h"

// #define _DEBUG

// TODO: Platform specific audio memory handling
#if MUSY_VERSION <= MUSY_VERSION_CHECK(2, 0, 0)
static inline void DoInit(u32 mixFrq, u32 aramSize, u32 numVoices, u32 flags)
#else
long DoInit(u32 mixFrq, u32 numVoices, u32 flags, u32 aramBase, u32 aramSize)
#endif
{
  MUSY_DEBUG("\nMusyX software initialization...\nBuild Date: %s %s\n\n", __DATE__, __TIME__);

#if MUSY_VERSION <= MUSY_VERSION_CHECK(2, 0, 0)
  dataInitStack();
#elif MUSY_VERSION == MUSY_VERSION_CHECK(2, 0, 1)
  dataInitStack(aramBase, aramSize);
#else
  dataInitStack(aramBase, aramGetUserBytes(aramSize));
#endif
  dataInit(0, aramSize);

  seqInit();

  synthIdleWaitActive = 0;

  synthInit(mixFrq, numVoices);

  streamInit();

#if MUSY_VERSION >= MUSY_VERSION_CHECK(1, 5, 3)
  vsInit();
#endif

#if MUSY_VERSION >= MUSY_VERSION_CHECK(1, 5, 2)
  s3dInit(flags);
#else
  s3dInit();
#endif

  sndActive = 1;
#ifdef TARGET_PC
  salStartAi();
#endif

  MUSY_DEBUG("MusyX logic is initialized.\n\n");

#if MUSY_VERSION > MUSY_VERSION_CHECK(2, 0, 0)
  return FALSE;
#endif
}

s32 sndInit(u8 voices, u8 music, u8 sfx, u8 studios, u32 flags, u32 aramSize) {
  s32 ret; // r31
  u32 frq;
  u8 padding[12];

  MUSY_DEBUG("Entering sndInit()\n\n");
  sndActive = 0;
  if (voices <= 64) {
    synthInfo.voiceNum = voices;
  } else {
    synthInfo.voiceNum = 64;
  }
  if (studios <= 8) {
    synthInfo.studioNum = studios;
  } else {
    synthInfo.studioNum = 8;
  }

  synthInfo.maxMusic = music;
  synthInfo.maxSFX = sfx;
  frq = 32000;
  if ((ret = hwInit(&frq, synthInfo.voiceNum, synthInfo.studioNum, flags)) == 0) {
#if MUSY_VERSION <= MUSY_VERSION_CHECK(2, 0, 0)
    DoInit(32000, aramSize, synthInfo.voiceNum, flags);
    ret = 0;
#else
    ret = DoInit(32000, synthInfo.voiceNum, flags, aramGetFirstUserAddress(), aramSize);
#endif
  }

  MUSY_DEBUG("Leaving sndInit().\n\n");
  return ret;
}

void sndQuit() {
  MUSY_ASSERT_MSG(sndActive, "Sound system is not initialized.");

  hwExit();
    dataExit();
    s3dExit();
    synthExit();
    sndActive = 0;
}

void sndSetMaxVoices(u8 music, u8 sfx) {
  MUSY_ASSERT_MSG(music <= synthInfo.voiceNum, "Music voices are above maximum voice number.");
  MUSY_ASSERT_MSG(sfx <= synthInfo.voiceNum, "Sfx voices are above maximum voice number.");

  synthInfo.maxMusic = music;
  synthInfo.maxSFX = sfx;
}

bool sndIsInstalled() { return sndActive; }

SND_PLAYBACKINFO* sndGetPlayBackInfo() {
  if (sndActive) {
    return &synthInfo.pbInfo;
  }

  return NULL;
}

#if MUSY_VERSION >= MUSY_VERSION_CHECK(2, 0, 2)
void sndSetLowPassFilterDefaultRange(unsigned long lowFrq, unsigned long highFrq) {
  inpSetLPFDefaultRange(lowFrq, highFrq);
}
#endif
