#include "Kyojin/THPPlay.hpp"
#include "Kyojin/THPSimple.hpp"
#include "Kyojin/cubegfx.hpp"
#include "Kyojin/cubesys.hpp"
#include <dolphin/dvd.h>
#include <dolphin/os.h>
#include <dolphin/pad.h>
#include <dolphin/vi.h>

extern "C" {
#include <charPipeline/file.h>
}

void playMovie(char* path, int audioTrack)
{
	u32 x;
	FileStream* stream;
	u32 y;
	char* header;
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
	THPSimpleInit(1);
	GXSetDispCopyGamma(GX_GM_1_0);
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
		if (THPSimpleDecode(audioTrack) == 1) {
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
}
