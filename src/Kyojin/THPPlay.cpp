#include "Kyojin/THPSimple.hpp"
#include "Kyojin/stream.hpp"
#include "Kyojin/sys.hpp"
#include <dolphin/dvd.h>
#include <dolphin/os.h>
#include <dolphin/pad.h>
#include <dolphin/vi.h>

class FileStream : public Stream {
public:
	virtual int syncRead();
	virtual int checkRead();
	virtual void writeBytes(int offset, void* buffer, int size);
	virtual int readBytes(int offset, void* buffer, int size);
};

class Controller {
public:
	virtual void setRumble(int, int);

	u32 held;
	u32 pressed;
};

class CubeSys : public Sys {
public:
	int useHeap(int);
	void resetHeap(int);
	TimeString getTimeStr(int, long long);
	CardFileInfo getCardFileInfo(int);
	int getCardStatus(int);
	void* getTempBuf(int);
	TxtStream* getLog(int);
	Stream* openDVDFile(char*, int);
	void update();
	int checkDisk(bool);
	Controller* getController(int);

private:
	u8 _state[0x2C980 - sizeof(Sys)];
};

class CubeGfx {
public:
	void startDraw();
	void endDraw();
	void endFrame();

	u8 _00[0xA4];
	GXRenderModeObj renderMode;
};

extern CubeGfx cubeGfx;
extern CubeSys cubeSys;

extern "C" void _error(char*);

void playMovie(char* path, int audioTrack)
{
	DVDChangeDir("/");
	THPSimpleInit(1);
	GXSetDispCopyGamma(GX_GM_1_0);

	FileStream* stream = static_cast<FileStream*>(cubeSys.openDVDFile(path, 0));
	if (stream) {
		char* header = new char[32];
		stream->readBytes(0, header, 32);
		stream->close();
		delete header;
	}

	if (!THPSimpleOpen(path)) {
		_error("Can`t open movie");
	}

	THPVideoInfo video;
	THPSimpleGetVideoInfo(&video);
	GXRenderModeObj* mode = &cubeGfx.renderMode;
	u32 x = (mode->fbWidth - video.width) / 2;
	u32 y = (mode->efbHeight - video.height) / 2;
	u32 memorySize = THPSimpleCalcNeedMemory();
	void* buffer = OSAlloc(memorySize);
	if (!buffer) {
		_error("Can't allocate the memory\n");
	}
	THPSimpleSetBuffer(buffer);
	if (!THPSimplePreLoad(TRUE)) {
		_error("THPSimplePreLoad fail");
	}

	BOOL first = TRUE;
	u32 retrace = VIGetRetraceCount();
	u32 frame;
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
	} while (!(cubeSys.getController(0)->pressed & PAD_BUTTON_Y) &&
	         frame < THPSimpleGetTotalFrame() - 2);

	THPSimpleAudioStop();
	THPSimpleLoadStop();
	THPSimpleClose();
	OSFree(buffer);
	THPSimpleQuit();
	VIWaitForRetrace();
}
