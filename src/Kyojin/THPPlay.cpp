#include "Kyojin/THPPlay.hpp"
#include "Kyojin/THPSimple.hpp"
#include "Kyojin/cubegfx.hpp"
#include "Kyojin/cubesys.hpp"
#include <dolphin/ai.h>
#include <dolphin/dvd.h>
#include <dolphin/os.h>
#include <dolphin/pad.h>
#include <dolphin/vi.h>
#include <string.h>

extern "C" {
#include <charPipeline/file.h>
}

#ifdef VERSION_JP
static AIDCallback oldAudioCallback;
static s32 SoundBufferNumber;
#ifdef TARGET_PC
alignas(32) static s16 SoundBuffer[2][480];
#else
static s16 SoundBuffer[2][480] ATTRIBUTE_ALIGN(32);
#endif

static void AudioCallback(void);
#endif

#ifdef VERSION_PAL
void playMovie(char* path, int audioTrack)
#else
void playMovie(char* path)
#endif
{
	u32 x, y;
	u16 buttonDown, button;
	THPVideoInfo video;
	s32 volume;
	u32 memorySize;
#ifndef TARGET_PC
	u32 retrace;
#endif
	BOOL first;
	void* buffer;
	u32 frame;
	GXRenderModeObj* mode;

	DVDChangeDir("/");
#ifdef VERSION_PAL
#ifdef TARGET_PC
	THPSimpleInit(0);
#else
	THPSimpleInit(1);
#endif
#else
	THPSimpleInit();
#endif
	GXSetDispCopyGamma(GX_GM_1_0);
#ifdef VERSION_PAL
	FileStream* stream = static_cast<FileStream*>(cubeSys.openDVDFile(path, 0));
	if (stream) {
		char* header = new char[32];
		stream->readBytes(0, header, 32);
		stream->close();
#ifdef TARGET_PC
		delete[] header;
#else
		delete header;
#endif
	}
	if (!THPSimpleOpen(path)) {
		_error("Can`t open movie");
	}
#else
	cubeSys.checkDisk(true);
	if (!THPSimpleOpen(path)) {
		return;
	}
	oldAudioCallback = AIRegisterDMACallback(AudioCallback);
	memset(SoundBuffer[SoundBufferNumber], 0, sizeof(SoundBuffer[0]));
	DCFlushRange(SoundBuffer[SoundBufferNumber], sizeof(SoundBuffer[0]));
#ifdef TARGET_PC
	AIInitDMA((uintptr_t)SoundBuffer[SoundBufferNumber], sizeof(SoundBuffer[0]));
#else
	AIInitDMA((u32)SoundBuffer[SoundBufferNumber], sizeof(SoundBuffer[0]));
#endif
#ifndef TARGET_PC
	AIStartDMA();
#endif
#endif
	THPSimpleGetVideoInfo(&video);
	mode = &cubeGfx.renderMode;
	x = (mode->fbWidth - video.width) / 2;
	y = (mode->efbHeight - video.height) / 2;
	memorySize = THPSimpleCalcNeedMemory();
	buffer = OSAlloc(memorySize);
	if (!buffer) {
		_error("Can't allocate the memory\n");
	}
	THPSimpleSetBuffer(buffer);
	if (!THPSimplePreLoad(TRUE)) {
		_error("THPSimplePreLoad fail");
	}
	first = TRUE;
#ifndef TARGET_PC
	retrace = VIGetRetraceCount();
#endif
	do {
		cubeSys.checkDisk(true);
		cubeGfx.startDraw();
#ifdef VERSION_PAL
		if (THPSimpleDecode(audioTrack) == 1) {
#else
		if (THPSimpleDecode() == 1) {
#endif
			_error("Fail to decode video data");
		}
		frame = THPSimpleDrawCurrentFrame(mode, x, y, video.width, video.height);
#ifndef TARGET_PC
		++retrace;
		while (VIGetRetraceCount() < retrace) {
			VIWaitForRetrace();
		}
#endif
		cubeGfx.endDraw();
		cubeGfx.endFrame();
#ifndef TARGET_PC
		retrace = VIGetRetraceCount();
#endif
		if (first) {
			THPSimpleAudioStart();
			first = FALSE;
		}
		cubeSys.update();
		buttonDown = cubeSys.getController(0)->buttons;
	} while (!(buttonDown & PAD_BUTTON_Y) && frame < THPSimpleGetTotalFrame() - 2);
	THPSimpleAudioStop();
	THPSimpleLoadStop();
	THPSimpleClose();
	OSFree(buffer);
	THPSimpleQuit();
	VIWaitForRetrace();
#ifdef VERSION_JP
	AIRegisterDMACallback(oldAudioCallback);
#endif
}

#ifdef VERSION_JP
static void AudioCallback(void)
{
	BOOL interrupts = OSEnableInterrupts();
	SoundBufferNumber ^= 1;
	memset(SoundBuffer[SoundBufferNumber], 0, sizeof(SoundBuffer[0]));
	u32 framesWritten = THPSimpleAudioOutput(SoundBuffer[SoundBufferNumber], 240, 127);
	DCFlushRange(SoundBuffer[SoundBufferNumber], sizeof(SoundBuffer[0]));
#ifdef TARGET_PC
	AIInitDMA((uintptr_t)SoundBuffer[SoundBufferNumber], sizeof(SoundBuffer[0]));
#else
	AIInitDMA((u32)SoundBuffer[SoundBufferNumber], sizeof(SoundBuffer[0]));
#endif
	OSRestoreInterrupts(interrupts);
}
#endif
