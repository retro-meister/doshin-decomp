#ifndef KYOJIN_THP_SIMPLE_HPP
#define KYOJIN_THP_SIMPLE_HPP

#include <dolphin/gx.h>

struct THPVideoInfo {
	u32 width;
	u32 height;
#ifdef VERSION_PAL
	u32 videoType;
#endif
};

extern "C" {
#ifdef VERSION_PAL
BOOL THPSimpleInit(s32 audioSystem);
#else
BOOL THPSimpleInit();
#endif
void THPSimpleQuit();
BOOL THPSimpleOpen(char* path);
BOOL THPSimpleClose();
u32 THPSimpleCalcNeedMemory();
BOOL THPSimpleSetBuffer(void* buffer);
BOOL THPSimplePreLoad(BOOL loop);
void THPSimpleAudioStart();
void THPSimpleAudioStop();
BOOL THPSimpleLoadStop();
#ifdef VERSION_PAL
s32 THPSimpleDecode(s32 audioTrack);
#else
s32 THPSimpleDecode();
u32 THPSimpleAudioOutput(s16* output, u32 frames, s32 volume);
#endif
s32 THPSimpleDrawCurrentFrame(GXRenderModeObj* mode, s32 x, s32 y, s32 width, s32 height);
BOOL THPSimpleGetVideoInfo(THPVideoInfo* info);
u32 THPSimpleGetTotalFrame();
void THPGXRestore();
void THPGXYuv2RgbSetup(GXRenderModeObj* mode);
void THPGXYuv2RgbDraw(u8* yData, u8* uData, u8* vData, s16 x, s16 y,
                     s16 textureWidth, s16 textureHeight, s16 polygonWidth, s16 polygonHeight);
}

#endif
