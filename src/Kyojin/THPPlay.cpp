#include "Kyojin/THPPlay.hpp"
#include "Kyojin/THPSimple.hpp"
#include "Kyojin/cubegfx.hpp"
#include "Kyojin/cubesys.hpp"
#include <dolphin/ai.h>
#include <dolphin/dvd.h>
#include <string.h>
#include <dolphin/os.h>
#include <dolphin/pad.h>
#include <dolphin/vi.h>

extern "C" {
#include <charPipeline/file.h>
}

#ifdef VERSION_PAL
void playMovie(char* path, int audioTrack)
#else
static AIDCallback oldAudioCallback;
static s32 SoundBufferNumber;
static s16 SoundBuffer[2][480] ATTRIBUTE_ALIGN(32);

static void AudioCallback();

void playMovie(char* path)
#endif
{
	u32 x;
#ifdef VERSION_PAL
	FileStream* stream;
#endif
	u32 y;
#ifdef VERSION_PAL
	char* header;
#endif
	char pad[4];
	THPVideoInfo video;
	char pad2[4];
	u32 memorySize;
	u32 retrace;
	BOOL first;
	void* buffer;
	u32 frame;
	GXRenderModeObj* mode;

	DVDChangeDir("/");
#ifdef VERSION_PAL
	THPSimpleInit(1);
#else
	THPSimpleInit();
#endif
	GXSetDispCopyGamma(GX_GM_1_0);
#ifdef VERSION_PAL
	stream = static_cast<FileStream*>(cubeSys.openDVDFile(path, 0));
	if (stream) {
		header = new char[32];
		stream->readBytes(0, header, 32);
		stream->close();
		delete header;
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
	AIInitDMA((u32)SoundBuffer[SoundBufferNumber], sizeof(SoundBuffer[0]));
	AIStartDMA();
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
	retrace = VIGetRetraceCount();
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
		++retrace;
		while (VIGetRetraceCount() < retrace) {
			VIWaitForRetrace();
		}
		cubeGfx.endDraw();
		cubeGfx.endFrame();
		retrace = VIGetRetraceCount();
		if (first) {
			THPSimpleAudioStart();
			first = FALSE;
		}
		cubeSys.update();
	} while (!(cubeSys.getController(0)->buttons & PAD_BUTTON_Y) &&
	         frame < THPSimpleGetTotalFrame() - 2);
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
static void AudioCallback()
{
	char padding[8];
	BOOL interrupts = OSEnableInterrupts();
	SoundBufferNumber ^= 1;
	memset(SoundBuffer[SoundBufferNumber], 0, sizeof(SoundBuffer[0]));
	THPSimpleAudioOutput(SoundBuffer[SoundBufferNumber], 240, 127);
	DCFlushRange(SoundBuffer[SoundBufferNumber], sizeof(SoundBuffer[0]));
	AIInitDMA((u32)SoundBuffer[SoundBufferNumber], sizeof(SoundBuffer[0]));
	OSRestoreInterrupts(interrupts);
}
#endif
