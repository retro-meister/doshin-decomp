#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <dolphin/ai.h>
#include <dolphin/ar.h>
#include <dolphin/arq.h>
#include <dolphin/card.h>
#include <dolphin/dvd.h>
#include <dolphin/os.h>
#include <dolphin/pad.h>
#include <dolphin/vi.h>
#include "Kyojin/cubesys.hpp"
#include "Kyojin/cubegfx.hpp"
#include "Kyojin/musyxmgr.hpp"
#include "Kyojin/window.hpp"
#ifdef TARGET_PC
#include "pc_platform.h"
#endif


static char* months[12] = {
	"Jan", "Feb", "Mar", "Apr", "May", "Jun", "Jul", "Aug", "Sep", "Oct", "Nov", "Dec",
};

CubeSys cubeSys;
MusyxMgr* sndMgr;

static void drawLog();
#ifndef TARGET_PC
static void ErrorHandler(OSError, OSContext*, u32, u32);
#endif

inline void CubeSys::reset()
{
	PADRecalibrate(0xF0000000);
	VISetBlack(TRUE);
	VIFlush();
	VIWaitForRetrace();
	VIWaitForRetrace();
	OSResetSystem(0, 0, 0);
	while (true) {
	}
}

inline void CubeSys::checkReset()
{
	if (OSGetResetSwitchState()) {
		resetPressed = true;
	} else if (resetPressed) {
		reset();
	}
}

inline MemHeap* CubeSys::getHeap(int id)
{
	switch (id) {
	case 0:
		return &sysHeap;
	case 1:
		return &mainHeap;
	case 2:
		return &jpegHeap;
	}
	sys->getLog(1)->printf("getHeap(): Unknown heap");
	return 0;
}

inline void MemHeap::reset()
{
	if (handle) {
		OSDestroyHeap(handle);
	}
	memset(start, 0x69, (char*)end - (char*)start);
	handle = OSCreateHeap(start, end);
}

inline void MemHeap::init(char* heapName, int size)
{
	strcpy(name, heapName);
	start = OSGetArenaLo();
	end = (char*)start + size;
	OSSetArenaLo(end);
#ifdef TARGET_PC
	OSReport("New %s heap : %d bytes at %p\n", name, size, start);
#else
	OSReport("New %s heap : %d bytes at 0x%x\n", name, size, start);
#endif
	reset();
}

inline DVDFileStream* CubeSys::getFreeFile()
{
	for (int i = 0; i < 400; i++) {
		if (files[i].mode == 4) {
			return &files[i];
		}
	}
	sys->getLog(1)->printf("Out of DVDFileStreams\n");
	return 0;
}

inline bool DVDFileStream::open(char* filename)
{
	if (!DVDOpen(filename, &file)) {
		return false;
	}
	mode = 0;
	strcpy(file.info.name, filename);
	file.callback = 0;
	file.done = true;
	rewind();
	return true;
}

inline void CubeController::init(int channel)
{
	chan = channel;
	rumbleTimer = 0;
	rumbleType = 0;
	rumbleArg = 4;
	reset();
}

inline void CubeController::updateRumble()
{
	if (rumbleType != 0) {
		if (rumbleTimer != 0) {
			rumbleTimer--;
		} else {
			setRumble(0, rumbleArg);
		}
	}
}

inline void Card::init(int channel)
{
	chan = channel;
	stream.card = this;
	stream.init(0x2000);
	status = 4;
	error = 0;
	isOpen = false;
	mode = 0;
}

inline void Card::setOffsets(int commentAddr, int iconAddr)
{
	if (!isOpen) {
		sys->getLog(1)->printf("File not open");
	}
	int fileNo = file.fileNo;
	CARDStat stat;
	status = 3;
	int r = CARDGetStatus(chan, fileNo, &stat);
	if (r >= 0) {
		stat.commentAddr = commentAddr;
		CARDSetBannerFormat(&stat, CARD_STAT_BANNER_NONE);
		stat.iconAddr = iconAddr;
		CARDSetIconFormat(&stat, 0, CARD_STAT_ICON_RGB5A3);
		CARDSetIconSpeed(&stat, 0, CARD_STAT_SPEED_SLOW);
		CARDSetIconFormat(&stat, 1, CARD_STAT_ICON_NONE);
		CARDSetIconSpeed(&stat, 1, CARD_STAT_SPEED_END);
		CARDSetStatus(chan, fileNo, &stat);
		status = 0;
	} else {
		throw StreamError(r);
	}
}

void* DVDFileStream::getFileInfo()
{
	return &file.info;
}

void DVDFileStream::writeBytes(int, void*, int)
{
}

extern "C" void _error(char* msg)
{
	sys->getLog(1)->printf(msg);
}

int DVDFileStream::getLength()
{
	return file.length;
}

void DVDFileStream::close()
{
	if (mode == 4) {
		sys->getLog(1)->printf("File already closed: %s", file.info.name);
	}
	mode = 4;
	DVDClose(&file);
}

#ifdef TARGET_PC
void DVDFileStream::readCallback(s32 result, DVDFileInfo* fileInfo)
{
	auto* f = static_cast<DVDFile*>(fileInfo);
	auto callback = f->callback;
	int arg = f->callbackArg;
	f->result = result;
	f->done = true;
	if (result >= 0 && callback)
		callback(arg);
}
#else
void DVDFileStream::readCallback(long result, DVDFileInfo* fileInfo)
{
	DVDFile* f = (DVDFile*)fileInfo;
	f->result = result;
	if (result >= 0) {
		f->done = true;
		if (f->callback) {
			f->callback(f->callbackArg);
		}
	} else {
		cubeSys.dvdError = true;
	}
}
#endif

int DVDFileStream::syncRead()
{
	while (!checkRead()) {
		OSYieldThread();
	}
	return 1;
}

bool DVDFileStream::checkRead()
{
#ifdef TARGET_PC
	if (file.done) {
		if (file.result < 0)
			sys->getLog(1)->printf("DVD read failed: %s (%d)\n", getFilename(), file.result);
		return true;
	}
#else
	if (file.result < 0) {
		sys->getLog(0)->printf("DVDFileStream read error\n");
	}
	if (file.done) {
		return true;
	}
#endif
	cubeSys.checkDisk(true);
	return false;
}

void DVDFileStream::setCallback(void (*cb)(int), int arg)
{
	file.callback = cb;
	file.callbackArg = arg;
}

char* DVDFileStream::getFilename()
{
	return file.info.name;
}

bool DVDFileStream::readBytesASync(int offset, void* buf, int len)
{
	if (!file.done) {
		cubeSys.dvdError = true;
		return false;
	}
	int fileLen = OSRoundUp32B(getLength());
	if (len == 0) {
		sys->getLog(1)->printf("Zero length read: %s", getFilename());
	}
	if (len & 31) {
		sys->getLog(1)->printf("Bad read length %d: %s", len, getFilename());
	}
	if (offset + len > fileLen) {
		sys->getLog(1)->printf("ASync read too long: %d+%d>%d : %s\n", offset, len, fileLen, getFilename());
	}
	file.done = false;
	file.result = 0;
#ifdef TARGET_PC
	if (!DVDReadAsync(&file, buf, len, offset, readCallback)) {
		file.result = DVD_RESULT_FATAL_ERROR;
		file.done = true;
		return false;
	}
#else
	DVDReadAsync(&file, buf, len, offset, readCallback);
#endif
	return true;
}

void DVDFileStream::readBytes(int offset, void* buf, int len)
{
	readBytesASync(offset, buf, len);
	syncRead();
}

int CubeSys::getDefaults(int id)
{
	switch (id) {
	case 0:
		return (bool)(OSGetSoundMode() == 1);
#ifdef VERSION_PAL
	case 1:
		return OSGetLanguage();
#endif
	}
	return 0;
}

void CubeSys::setDefaults(int id, int value)
{
	switch (id) {
	case 0:
		OSSetSoundMode(value ? 1 : 0);
		break;
	}
}

void CubeSys::checkDisk(bool force)
{
	checkReset();
	if (dvdError || force) {
		dvdError = false;
		if (!DVDCheckDisk()) {
			sys->getLog(0)->printf("Disk check\n");
			if (sndMgr) {
				sndMgr->pause();
			}
			int last = 100000;
			bool done = false;
			while (!done) {
				int status = DVDGetDriveStatus();
				checkReset();
				if (status != last) {
					last = status;
					switch (status) {
					case DVD_STATE_COVER_OPEN:
						sys->getLog(0)->printf("Disk Cover open\n");
						sys->showMsg(MSG_COVER_OPEN, 1);
						break;
					case DVD_STATE_NO_DISK:
						sys->getLog(0)->printf("No disk\n");
						sys->showMsg(MSG_INSERT_DISC, 1);
						break;
					case DVD_STATE_WRONG_DISK:
						sys->getLog(0)->printf("Wrong disk\n");
						sys->showMsg(MSG_WRONG_DISC, 1);
						break;
					case DVD_STATE_RETRY:
						sys->getLog(0)->printf("Disk retry\n");
						sys->showMsg(MSG_DISC_READ_ERROR, 1);
						break;
					case DVD_STATE_FATAL_ERROR:
						sys->getLog(0)->printf("Disk fatal error\n");
						sys->showMsg(MSG_FATAL_ERROR, 1);
						break;
					case DVD_STATE_BUSY:
						sys->getLog(0)->printf("Disk Busy\n");
						break;
					case DVD_STATE_END:
						sys->getLog(0)->printf("Disk OK\n");
						sys->showMsg(MSG_ACCESS_SAVE, 1);
						done = true;
						break;
					default:
						sys->getLog(0)->printf("Disk status: %d\n", status);
						break;
					}
				}
			}
			if (sndMgr) {
				sndMgr->restart();
			}
		}
	}
}

bool CubeSys::askMsg(int msg, int wait)
{
	PADControlMotor(0, 2);
	return errMsg.ask(cubeGfx, msg, wait);
}

void CubeSys::showMsg(int msg, int wait)
{
	PADControlMotor(0, 2);
	errMsg.show(cubeGfx, msg, wait);
}

void CubeSys::showMsg(char* msg)
{
	PADControlMotor(0, 2);
	cubeGfx.drawMsg(msg);
}

void CubeSys::setBlack(bool black)
{
	VISetBlack(black);
	VIFlush();
	VIWaitForRetrace();
}

Controller* CubeSys::getController(int id)
{
	return &controllers[id];
}

void CubeController::setRumble(int type, int arg)
{
	if (rumbleEnabled) {
		switch (type) {
		case 0:
			if (arg == 5) {
				PADControlMotor(chan, 0);
			} else {
				PADControlMotor(chan, 2);
			}
			rumbleTimer = 0;
			break;
		case 1:
			rumbleTimer = 2;
			PADControlMotor(chan, 1);
			break;
		case 2:
			rumbleTimer = 5;
			PADControlMotor(chan, 1);
			break;
		case 3:
			rumbleTimer = 10;
			PADControlMotor(chan, 1);
			break;
		}
		rumbleType = type;
		rumbleArg = arg;
	}
}

void CubeController::update(PADStatus* pad)
{
	buttons = 0;
	if (pad->err == 0) {
		stickX = pad->stickX * 100 / 72;
		stickY = pad->stickY * 100 / 72;
		subStickX = pad->substickX * 100 / 59;
		subStickY = pad->substickY * 100 / 59;
		int b = 0;
		u16 button = pad->button;
		if (button & PAD_BUTTON_A) {
			b |= BTN_A;
		}
		if (button & PAD_BUTTON_B) {
			b |= BTN_B;
		}
		if (button & PAD_BUTTON_X) {
			b |= BTN_X;
		}
		if (button & PAD_BUTTON_Y) {
			b |= BTN_Y;
		}
		if (button & PAD_BUTTON_UP) {
			b |= BTN_UP;
		}
		if (button & PAD_BUTTON_LEFT) {
			b |= BTN_LEFT;
		}
		if (button & PAD_BUTTON_RIGHT) {
			b |= BTN_RIGHT;
		}
		if (button & PAD_BUTTON_DOWN) {
			b |= BTN_DOWN;
		}
		if (button & PAD_TRIGGER_R) {
			b |= BTN_R;
		}
		if (button & PAD_TRIGGER_L) {
			b |= BTN_L;
		}
		if (button & PAD_TRIGGER_Z) {
			b |= BTN_Z;
		}
		if (button & PAD_BUTTON_START) {
			b |= BTN_START;
		}
		if (stickX > 50) {
			b |= BTN_STICK_RIGHT;
		}
		if (stickX < -50) {
			b |= BTN_STICK_LEFT;
		}
		if (stickY > 50) {
			b |= BTN_STICK_UP;
		}
		if (stickY < -50) {
			b |= BTN_STICK_DOWN;
		}
		prevHeld = held;
		held = b;
		if (cubeSys.frame > 30) {
			buttons = held & (held ^ prevHeld);
			released = prevHeld & (held ^ prevHeld);
		}
		if (held != 0) {
			if (repeatTimer++ > 40) {
				repeatButtons = held;
			}
		} else {
			repeatButtons = 0;
			repeatTimer = 0;
		}
	} else if (pad->err == -1) {
		reset();
		PADReset(0x80000000);
	}
}

void CubeSys::update()
{
	checkDisk(false);
	if (sndMgr) {
		sndMgr->update();
	}
	time = OSGetTime();
#ifdef TARGET_PC
	doshin_read_pad(pads);
#else
	PADRead(pads);
#endif
	PADClamp(pads);
	controllers[0].update(&pads[0]);
	updateGame();
}

void CubeSys::updateGame()
{
#ifdef TARGET_PC
	doshin_count_update();
#endif
	controllers[0].updateRumble();
	frame++;
}

#ifndef TARGET_PC
void operator delete(void* ptr) throw()
{
	OSFree(ptr);
}

void operator delete[](void* ptr) throw()
{
	OSFree(ptr);
}

void* operator new(size_t size)
{
	if (size == 0) {
		sys->getLog(1)->printf("new() zero size\n");
	}
	void* ptr = OSAlloc(size);
	if (ptr == 0) {
		sys->getLog(1)->printf("new() out of memory\n");
	}
	return ptr;
}

void* operator new[](size_t size)
{
	if (size == 0) {
		sys->getLog(1)->printf("new() zero size\n");
	}
	void* ptr = OSAlloc(size);
	if (ptr == 0) {
		sys->getLog(1)->printf("new() out of memory\n");
	}
	return ptr;
}
#endif

void GfxLogStream::startPrint()
{
	if (logLevel == 1) {
		writeln("\n*** ERROR\n");
	}
}

void GfxLogStream::endPrint()
{
	if (logLevel == 1) {
#ifdef TARGET_PC
		abort();
#else
		drawLog();
		while (true) {
		}
#endif
	}
}

void GfxLogStream::writeln(char* str)
{
#ifdef TARGET_PC
	OSReport("%s", str);
#else
	if (logLevel == 1) {
		OSReport(str);
	}
#endif
	char c;
	do {
		c = *str++;
		if (c == '\n' || col >= 40) {
			lines[row][col] = 0;
			col = 0;
			if (row >= numRows - 1) {
				for (int i = 1; i <= row; i++) {
					strcpy(lines[i - 1], lines[i]);
				}
			} else {
				row++;
				lines[row][0] = 0;
			}
		} else {
			lines[row][col] = c;
			if (c) {
				col++;
			}
		}
	} while (c);
}

void LogStream::startPrint()
{
	if (logLevel == 1) {
		writeln("\n*** ERROR\n");
	}
}

void LogStream::endPrint()
{
	if (logLevel == 1) {
#ifdef TARGET_PC
		abort();
#else
		drawLog();
		while (true) {
		}
#endif
	}
}

void LogStream::writeln(char* str)
{
#ifdef TARGET_PC
	OSReport("%s", str);
#else
	OSReport(str);
#endif
}

int CubeSys::changeDir(char* dir)
{
	DVDChangeDir(dir);
	return 0;
}

void CubeSys::resetTimer(int id)
{
	OSResetStopwatch(&timers[id]);
}

void CubeSys::startTimer(int id)
{
	OSStartStopwatch(&timers[id]);
}

void CubeSys::stopTimer(int id)
{
	OSStopStopwatch(&timers[id]);
}

float CubeSys::readTimer(int id)
{
	OSTime ticks = OSCheckStopwatch(&timers[id]);
	return (double)ticks / (double)frameTicks;
}

float CubeSys::readTimerSeconds(int id)
{
	OSTime ticks = OSCheckStopwatch(&timers[id]);
	return OSTicksToSeconds(ticks);
}

void CubeSys::checkHeaps()
{
}

void CubeSys::getHeapInfo(int id, int* size, int* free)
{
	MemHeap* heap = getHeap(id);
	if (size) {
		*size = (char*)heap->end - (char*)heap->start;
	}
	if (free) {
		*free = OSCheckHeap(heap->handle);
	}
}

void CubeSys::resetHeap(int id)
{
	getHeap(id)->reset();
}

int CubeSys::useHeap(int id)
{
	int old = curHeap;
	curHeap = id;
	MemHeap* heap = getHeap(curHeap);
	useHeap(*heap);
	return old;
}

void CubeSys::useHeap(MemHeap& heap)
{
	OSSetCurrentHeap(heap.handle);
}

TimeString CubeSys::getTimeStr(int format, long long seconds)
{
	TimeString s;
	OSCalendarTime t;
	OSTicksToCalendarTime(seconds != 0 ? OSSecondsToTicks(seconds) : OSGetTime(), &t);
#ifdef VERSION_PAL
	enum { DateWithMonth = 1, MonthDayTime = 2, YearMonthDay = 5 };
#else
	enum { DateWithMonth = 2, MonthDayTime = 1, YearMonthDay = 3 };
#endif
	switch (format) {
	case 0:
		sprintf(s.str, "%02d%02d%02d%02d%02d%02d", t.year, t.mon + 1, t.mday, t.hour, t.min, t.sec);
		break;
	case DateWithMonth:
		sprintf(s.str, "%d %s %d %02d:%02d:%02d", t.year, months[t.mon], t.mday, t.hour, t.min, t.sec);
		break;
	case MonthDayTime:
		sprintf(s.str, "%d/%d %02d:%02d:%02d", t.mon + 1, t.mday, t.hour, t.min, t.sec);
		break;
#ifdef VERSION_PAL
	case 3:
		sprintf(s.str, "%d/%d %02d:%02d:%02d", t.mday, t.mon + 1, t.hour, t.min, t.sec);
		break;
	case 4:
		sprintf(s.str, "%d.%d. %02d:%02d:%02d", t.mday, t.mon + 1, t.hour, t.min, t.sec);
		break;
#endif
	case YearMonthDay:
		sprintf(s.str, "%d/%d/%d", t.year, t.mon + 1, t.mday);
		break;
#ifdef VERSION_PAL
	case 6:
		sprintf(s.str, "%d/%d/%d", t.mday, t.mon + 1, t.year);
		break;
	case 7:
		sprintf(s.str, "%d.%d.%d", t.mday, t.mon + 1, t.year);
		break;
	case 8:
		sprintf(s.str, "%d.%d", t.mday, t.mon + 1);
		break;
#endif
	}
	return s;
}

TxtStream* CubeSys::getLog(int level)
{
	TxtStream* stream = &gfxLog;
	stream->logLevel = level;
	return stream;
}

#ifdef VERSION_PAL
MemStream CubeSys::getTempBuf(int size)
{
	if (cubeGfx.frameBuffer[0]->size < size) {
		sys->getLog(1)->printf("assert in %s (%d):\n %s\n", "cubesys.cpp", 780, "cubeGfx.frameBuffer[0]->size >= size");
	}
#else
MemStream CubeSys::getTempBuf()
{
#endif
	return MemStream(cubeGfx.frameBuffer[0]->ptr, cubeGfx.frameBuffer[0]->size);
}

void CubeSys::initGame()
{
	sys->getLog(0)->printf("CubeSys::initGame()\n");
	KYOJIN_LOG_INIT("DVD Cancel\n");
	DVDCancelAll();
#ifdef TARGET_PC
	for (auto& file : files) {
		if (file.mode != 4)
			file.close();
	}
#endif
	KYOJIN_LOG_INIT("DVD Cancel OK\n");
	PADControlMotor(0, 2);
	mainHeap.reset();
	useHeap(1);
	KYOJIN_LOG_INIT("GFX Init\n");
	cubeGfx.initGame();
	KYOJIN_LOG_INIT("GFX OK\n");
	int i;
	for (i = 0; i < 32; i++) {
		memTrack[i].reset();
	}
	srand(OSGetTick());
	frame = 0;
	for (i = 0; i < 400; i++) {
		files[i].mode = 4;
	}
	for (i = 0; i < 32; i++) {
		char name[32];
		sprintf(name, "Timer%d", i);
		OSInitStopwatch(&timers[i], name);
	}
#ifdef TARGET_PC
	VIWaitForRetrace();
	VIWaitForRetrace();
	frameTicks = OS_TIME_SPEED / DOSHIN_HZ;
#else
	OSStopwatch sw;
	OSInitStopwatch(&sw, "");
	VIWaitForRetrace();
	OSStartStopwatch(&sw);
	VIWaitForRetrace();
	OSStopStopwatch(&sw);
	frameTicks = OSCheckStopwatch(&sw);
#endif
	update();
	KYOJIN_LOG_INIT("initGame() OK\n");
}

void CubeSys::sleep(int frames)
{
	for (int i = 0; i < frames; i++) {
		VIWaitForRetrace();
	}
}

void CubeSys::startMemTrack(int id)
{
	memTrack[id].start = OSCheckHeap(mainHeap.handle);
}

void CubeSys::stopMemTrack(int id)
{
	memTrack[id].total += memTrack[id].start - OSCheckHeap(mainHeap.handle);
}

void CubeSys::resetMemTrack(int id)
{
	id *= sizeof(MemTrack);
	((MemTrack*)((char*)memTrack + id))->reset();
}

int CubeSys::readMemTrack(int id)
{
	return memTrack[id].total;
}

static inline void initCards()
{
#ifdef TARGET_PC
	char game[] = DOSHIN_VERSION;
	game[4] = 0;
	CARDInit(game, &DOSHIN_VERSION[4]);
#else
	CARDInit();
#endif
	for (int i = 0; i < 2; i++) {
		cubeSys.cards[i].init(i);
	}
}

static inline void initHeaps()
{
	void* lo = (void*)OSRoundUp32B(OSGetArenaLo());
	void* hi = (void*)OSRoundUp32B(OSGetArenaHi());
	OSSetArenaLo(OSInitAlloc(lo, hi, 3));
#ifdef TARGET_PC
	cubeSys.sysHeap.init("Sys", 0x600000);
#elif defined(VERSION_PAL)
	cubeSys.sysHeap.init("Sys", 0x500000);
#else
	cubeSys.sysHeap.init("Sys", 0x400000);
#endif
#ifdef TARGET_PC
	cubeSys.jpegHeap.init("Jpeg", 0x20000);
#else
	cubeSys.jpegHeap.init("Jpeg", 0xC800);
#endif
	lo = (void*)OSRoundUp32B(OSGetArenaLo());
#ifdef TARGET_PC
	cubeSys.mainHeap.init("Main", (char*)hi - (char*)lo);
#else
	cubeSys.mainHeap.init("Main", OSRoundUp32B(OSGetArenaHi()) - (u32)lo);
#endif
}

void CubeSys::init()
{
	sys = &cubeSys;
	PADSetSpec(5);
#ifndef TARGET_PC
	OSSetErrorHandler(2, ErrorHandler);
	OSSetErrorHandler(5, ErrorHandler);
	OSSetErrorHandler(15, ErrorHandler);
#endif
	OSInit();
	DVDInit();
	VIInit();
#ifdef TARGET_PC
	doshin_init_input();
#else
	PADInit();
#endif
	AIInit(0);
	ARInit(0, 0);
	ARQInit();
	cubeSys.resetPressed = false;
	cubeSys.dvdError = false;
	srand(OSGetTime());
	initHeaps();
	int previousHeap = ((Sys*)&cubeSys)->useHeap(0);
#ifdef VERSION_PAL
	cubeGfx.init();
	cubeSys.errMsg.initGfx(cubeGfx);
	cubeGfx.drawTitles();
	cubeGfx.loadTextures();
#else
	cubeSys.initGfx();
#endif
	cubeSys.controllers[0].init(0);
	initCards();
	sndMgr = new MusyxMgr;
	sndMgr->init();
}

#ifdef VERSION_JP
void CubeSys::initGfx()
{
	cubeGfx.init();
	errMsg.initGfx(cubeGfx);
	if (VIGetDTVStatus()) {
		sys->update();
		if ((sys->getController(0)->held & BTN_B) || OSGetProgressiveMode()) {
			bool reset = OSGetResetCode() == 0x80000000;
			if (OSGetProgressiveMode() && reset) {
				cubeGfx.setRenderMode(2);
			}
			if (!reset) {
				if (sys->askMsg(MSG_ASK_PROGRESSIVE, 300)) {
					OSSetProgressiveMode(1);
					cubeGfx.setRenderMode(2);
					sys->showMsg(MSG_PROGRESSIVE, 120);
				} else {
					OSSetProgressiveMode(0);
					cubeGfx.setRenderMode(1);
					sys->showMsg(MSG_INTERLACED, 120);
				}
			}
		}
	} else {
		OSSetProgressiveMode(0);
	}
	cubeGfx.drawTitles();
	cubeGfx.loadTextures();
}
#endif

static void logTriggered(int ms)
{
	sys->getLog(1)->printf("LOG triggered. last update: %dms\n", ms);
}

bool CubeSys::formatCard(int id)
{
	return cards[id].format();
}

int CubeSys::getCardStatus(int id)
{
	return cards[id].status;
}

int CubeSys::getCardFreeBytes(int id)
{
	cards[id].mount();
	s32 files;
	s32 bytes;
	if (CARDFreeBlocks(cards[id].chan, &bytes, &files) == CARD_RESULT_READY) {
		return bytes;
	}
	return -1;
}

long long CubeSys::getCardID(int id)
{
#ifdef TARGET_PC
	if (!cards[id].mount())
		return -1;
	u64 serial = 0;
#else
	cards[id].mount();
	u64 serial;
#endif
	CARDGetSerialNo(cards[id].chan, &serial);
	return serial;
}

int CubeSys::getCardFreeFiles(int id)
{
	cards[id].mount();
	s32 files;
	s32 bytes;
	if (CARDFreeBlocks(cards[id].chan, &bytes, &files) == CARD_RESULT_READY) {
		return files;
	}
	return -1;
}

int CubeSys::mountCards(bool force)
{
	if (force) {
		cards[0].status = 4;
	}
	if (!cards[0].mount()) {
		return cards[0].error;
	}
	return 0;
}

Stream* CubeSys::openCardFile(char* filename, int mode)
{
	mountCards(true);
	for (int i = 0; i < 2; i++) {
		Card* card = &cards[i];
		if (card->status == 0) {
			card->open(filename, mode);
			card->stream.rewind();
			return &card->stream;
		}
	}
	throw NotReadyError();
	return 0;
}

Stream* CubeSys::createCardFile(char* filename, int size)
{
	mountCards(true);
	for (int i = 0; i < 2; i++) {
		Card* card = &cards[i];
		if (card->status == 0) {
			card->create(filename, size);
			card->stream.rewind();
			return &card->stream;
		}
	}
	throw NotReadyError();
	return 0;
}

void CubeSys::deleteCardFile(char* filename)
{
	mountCards(true);
	for (int i = 0; i < 2; i++) {
		Card* card = &cards[i];
		if (card->status == 0) {
			card->remove(filename);
		}
	}
}

void CubeSys::renameCardFile(char* from, char* to)
{
	mountCards(true);
	for (int i = 0; i < 2; i++) {
		Card* card = &cards[i];
		if (card->status == 0) {
			card->rename(from, to);
		}
	}
}

void CubeSys::setCardFileOffsets(int commentAddr, int iconAddr)
{
	for (int i = 0; i < 2; i++) {
		Card* card = &cards[i];
		if (card->status == 0) {
			card->setOffsets(commentAddr, iconAddr);
			return;
		}
	}
}

CardFileInfo CubeSys::getCardFileInfo(int fileNo)
{
	mountCards(false);
	for (int i = 0; i < 2; i++) {
		Card* card = &cards[i];
		if (card->status == 0) {
			return card->getFileInfo(fileNo);
		}
	}
	return CardFileInfo();
}

void CardStream::readBytes(int offset, void* buf, int len)
{
	card->read(offset, buf, len);
}

void CardStream::writeBytes(int offset, void* buf, int len)
{
	card->write(offset, buf, len);
}

int CardStream::getLength()
{
	return card->info.length;
}

void* CardStream::getFileInfo()
{
	return &card->info;
}

char* CardStream::getFilename()
{
	return card->info.name;
}

void CardStream::close()
{
	card->close();
}

void CardStream::skip(int count)
{
	switch (card->mode) {
	case 'r':
		while (count-- != 0) {
			readByte();
		}
		break;
	case 'w':
		FileStream::skip(count);
		if (getPos() & (card->sectorSize - 1)) {
			KYOJIN_LOG_ASSERT("cubesys.cpp", 1209, 1176, "!(getPos() & (card->sectorSize-1))");
		}
		break;
	}
}

void Card::open(char* filename, int openMode)
{
	mount();
	mode = openMode;
	sys->getLog(0)->printf("Card open: %s %c\n", filename, openMode);
	status = 3;
	if (isOpen) {
		throw BusyError();
	}
	result = CARDOpen(chan, filename, &file);
	if (result == CARD_RESULT_NOFILE) {
		throw NoFileError();
	}
	if (result != CARD_RESULT_READY) {
		throw StreamError(result);
	}
	isOpen = true;
	status = 0;
	info = getFileInfo(file.fileNo);
	info.stream = &stream;
	stream.rewind();
}

void Card::create(char* filename, int size)
{
	mount();
	sys->getLog(0)->printf("Card create: %s, %dk\n", filename, size / 1024);
	status = 3;
	result = CARDCreate(chan, filename, size, &file);
	if (result == CARD_RESULT_INSSPACE) {
		throw NoSpaceError();
	}
	if (result != CARD_RESULT_READY) {
		throw StreamError(result);
	}
	isOpen = true;
	status = 0;
	info = getFileInfo(file.fileNo);
	info.stream = &stream;
	stream.rewind();
}

void Card::remove(char* filename)
{
	mount();
	sys->getLog(0)->printf("Card delete: %s\n", filename);
	status = 3;
	CARDDelete(chan, filename);
	status = 0;
}

void Card::rename(char* from, char* to)
{
	mount();
	sys->getLog(0)->printf("Card rename: %s to %s\n", from, to);
	status = 3;
	CARDRename(chan, from, to);
	status = 0;
}

bool Card::format()
{
	sys->getLog(0)->printf("Card Format: ");
	int r = CARDFormat(chan);
	sys->getLog(0)->printf("%d\n", r);
	return r == CARD_RESULT_READY;
}

void Card::close()
{
	mount();
	sys->getLog(0)->printf("Card close\n");
	status = 3;
	isOpen = false;
	CARDClose(&file);
	status = 0;
}

void Card::write(int offset, void* buf, int len)
{
	status = 3;
	result = CARDWrite(&file, buf, len, offset);
	if (result != CARD_RESULT_READY) {
		throw StreamError(result);
	}
	status = 0;
}

inline void Card::read(int offset, void* buf, int len)
{
	status = 3;
	int r = CARDRead(&file, buf, len, offset);
	if (r != CARD_RESULT_READY) {
		throw StreamError(r);
	}
	status = 0;
}

CardFileInfo Card::getFileInfo(int fileNo)
{
	mount();
	CARDStat stat;
	CardFileInfo fileInfo;
	status = 3;
	int r = CARDGetStatus(chan, fileNo, &stat);
	if (r >= 0) {
#ifdef TARGET_PC
		memcpy(fileInfo.name, stat.fileName, CARD_FILENAME_MAX);
		fileInfo.name[CARD_FILENAME_MAX] = 0;
#else
		strcpy(fileInfo.name, stat.fileName);
#endif
		fileInfo.length = stat.length;
		long long time = stat.time;
		fileInfo.time = time;
		status = 0;
	} else {
		strcpy(fileInfo.name, "");
		fileInfo.time = 0;
		fileInfo.length = 0;
		if (r == CARD_RESULT_NOFILE) {
			status = 0;
		} else {
			status = 2;
		}
	}
	fileInfo.stream = 0;
	return fileInfo;
}

bool Card::mount()
{
	if (status == 0) {
		return true;
	}
	isOpen = false;
	error = 0;
	sys->getLog(0)->printf("Card mount %d (%d): ", chan, status);
	if (!CARDProbe(chan)) {
		sys->sleep(30);
	}
#ifdef VERSION_PAL
	s32 memSize;
	result = CARDProbeEx(chan, &memSize, &sectorSize);
	if (result < CARD_RESULT_READY) {
		TxtStream* log = sys->getLog(0);
		log->printf("Damaged (%d)\n", result);
		CARDUnmount(chan);
		switch (result) {
		case CARD_RESULT_NOCARD:
			error = 3;
			return false;
		case CARD_RESULT_WRONGDEVICE:
			error = 15;
			return false;
		default:
			error = 1;
			return false;
		}
	}
	if (sectorSize != 0x2000) {
		sys->getLog(0)->printf("Bad sector size (%d)\n", sectorSize);
		error = 4;
		return false;
	}
#else
	if (CARDProbe(chan))
#endif
	{
		status = 1;
		result = CARDMount(chan, workArea, 0);
		while ((result = CARDGetResultCode(chan)) == CARD_RESULT_BUSY) {
		}
		switch (result) {
		case CARD_RESULT_NOCARD:
			error = 3;
			return false;
#ifdef VERSION_PAL
		case CARD_RESULT_IOERROR:
		case CARD_RESULT_WRONGDEVICE:
			error = 15;
			return false;
#endif
		case CARD_RESULT_BROKEN:
		case CARD_RESULT_ENCODING:
			sys->getLog(0)->printf("Corrupt. (%d)\n", result);
			error = MSG_ASK_FORMAT_CARD;
			return false;
		default:
			sys->getLog(0)->printf("Bad. (%d)\n", result);
			error = 1;
			return false;
		case CARD_RESULT_READY:
#ifdef VERSION_JP
			sectorSize = 0;
			result = CARDGetSectorSize(chan, (u32*)&sectorSize);
			s32 sizeResult = result;
			if (sizeResult < CARD_RESULT_READY) {
				TxtStream* log = sys->getLog(0);
				log->printf("Damaged (%d)\n", result);
				CARDUnmount(chan);
				if (result == CARD_RESULT_NOCARD) {
					error = 3;
				} else {
					error = 1;
				}
				return false;
			}
			if ((u32)sectorSize != 0x2000) {
				sys->getLog(0)->printf("Bad sector size (%d)\n", sectorSize);
				error = 4;
				return false;
			}
#endif
			sys->getLog(0)->printf("OK\n");
			status = 0;
			return true;
		}
	}
#ifdef VERSION_JP
	else {
		sys->getLog(0)->printf("N/A\n");
		error = 3;
		return false;
	}
#endif
}

Gfx& CubeSys::getGfx()
{
	return cubeGfx;
}

void CubeSys::error(char* msg)
{
	sys->getLog(1)->printf(msg);
}

int CubeSys::numOpenDVDFiles()
{
	int count = 0;
	for (int i = 0; i < 400; i++) {
		if (files[i].mode != 4) {
			count++;
		}
	}
	return count;
}

Stream* CubeSys::openDVDFile(char* filename, int bufSize)
{
	DVDFileStream* file = getFreeFile();
	if (file->open(filename)) {
		file->init(bufSize);
		return file;
	}
	return 0;
}

void* CubeSys::loadDVDFileASync(char* filename, char* ext)
{
	char path[64];
	path[0] = 0;
	strcpy(path, filename);
	if (ext) {
		strcat(path, ext);
	}
	DVDFileStream* file = getFreeFile();
	if (file->open(path)) {
		int len = OSRoundUp32B(file->getLength());
		file->init(len);
		file->readBytesASync(0, file->contents.buffer, len);
		return file;
	}
	return 0;
}

void* CubeSys::loadDVDFileSync(char* filename, char* ext)
{
	FileStream* file = (FileStream*)loadDVDFileASync(filename, ext);
	if (file) {
		file->syncRead();
	}
	return file;
}

Window* CubeSys::openWindow(char*, char*, int x, int y, int w, int h)
{
	Window* window = new Window(x, y, w, h);
	window->gfx = &cubeGfx;
	return window;
}

int CubeSys::keyState(char)
{
	return 0;
}

static void drawLog()
{
	static PADStatus pad[4];

	cubeSys.reset();
	cubeGfx.startDraw();
	cubeGfx.setupDraw2D();
	cubeGfx.setColour(Colour::WHITE);
	for (int i = 0; i <= cubeSys.gfxLog.row; i++) {
		cubeGfx.drawString(cubeSys.gfxLog.lines[i], 0, i);
	}
	cubeGfx.endDraw();
	cubeGfx.endFrame();
	do {
#ifdef TARGET_PC
		doshin_read_pad(pad);
#else
		PADRead(pad);
#endif
		VIWaitForRetrace();
	} while (pad[0].button == 0);
	cubeGfx.startDraw();
	cubeGfx.endDraw();
	cubeGfx.endFrame();
	VIWaitForRetrace();
}

#ifndef TARGET_PC
static void dispContext(OSContext* context)
{
	u32* sp = (u32*)context->gpr[1];
	int column = 0;
	for (int i = 0; i < 16; i++) {
		if (sp == 0 || sp == (u32*)0xFFFFFFFF) {
			break;
		}
		sys->getLog(0)->printf("%x:0x%08x ", i, sp[1]);
		if (column++ == 2) {
			sys->getLog(0)->printf("\n");
			column = 0;
		}
		sp = (u32*)*sp;
	}
	sys->getLog(0)->printf("\n");
}

static void ErrorHandler(OSError error, OSContext* context, u32, u32)
{
	sys->getLog(0)->printf("\n*** Exception %d: 0x%08x\n", error, context->srr0);
	int sysFree;
	int mainFree;
	cubeSys.getHeapInfo(0, 0, &sysFree);
	cubeSys.getHeapInfo(1, 0, &mainFree);
	sys->getLog(0)->printf("Heaps: Sys=%dk Main=%dk\n", sysFree / 1024, mainFree / 1024);
	dispContext(context);
	drawLog();
	while (true) {
	}
}
#endif
