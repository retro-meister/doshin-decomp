#ifndef KYOJIN_SYS_HPP
#define KYOJIN_SYS_HPP

#include "Kyojin/filestream.hpp"

#ifdef VERSION_PAL
#define KYOJIN_ASSERT_LINE(pal, jp) pal
#define KYOJIN_LOG_INIT(msg) sys->getLog(0)->printf(msg)
#else
#define KYOJIN_ASSERT_LINE(pal, jp) jp
#define KYOJIN_LOG_INIT(msg) ((void)0)
#endif

#define KYOJIN_LOG_ASSERT(file, pal, jp, expr) \
	sys->getLog(1)->printf("assert in %s (%d):\n %s\n", file, KYOJIN_ASSERT_LINE(pal, jp), expr)

class Gfx;
class Window;
class TxtStream;
class Controller;

struct CardFileInfo {
	CardFileInfo() { name[0] = 0; }

	char name[64];
	long long time;
	Stream* stream;
	unsigned int length;
};

struct TimeString {
	TimeString() { str[0] = 0; }

	char str[32];
};

class Sys {
public:
	virtual int getDefaults(int) { return 0; }
	virtual void setDefaults(int, int) {}
	virtual int useHeap(int) = 0;
	virtual void resetHeap(int) = 0;
	virtual TimeString getTimeStr(int, long long) = 0;
	virtual CardFileInfo getCardFileInfo(int) = 0;
	virtual int getCardStatus(int) = 0;
	virtual void setBlack(bool) {}
	virtual void initGame() {}
	virtual void startMemTrack(int) {}
	virtual void stopMemTrack(int) {}
	virtual void resetMemTrack(int) {}
	virtual int readMemTrack(int) { return 0; }
	virtual void error(char*) {}
	virtual void checkHeaps() {}
	virtual Window* openWindow(char*, char*, int, int, int, int) { return 0; }
	virtual Stream* openDVDFile(char*, int) { return 0; }
	virtual Stream* openCardFile(char*, int) { return 0; }
	virtual Stream* createCardFile(char*, int) { return 0; }
	virtual void* loadDVDFileASync(char*, char*) { return 0; }
	virtual void* loadDVDFileSync(char*, char*) { return 0; }
	virtual bool formatCard(int) { return false; }
	virtual void deleteCardFile(char*) {}
	virtual void renameCardFile(char*, char*) {}
	virtual void setCardFileOffsets(int, int) {}
	virtual int getCardFreeBytes(int) { return 0; }
	virtual int getCardFreeFiles(int) { return 0; }
	virtual long long getCardID(int) { return 0; }
	virtual int keyState(char) { return 0; }
	virtual void update() {}
	virtual void updateGame() {}
	virtual int changeDir(char*) { return 0; }
	virtual void getHeapInfo(int, int*, int*) {}
#ifdef VERSION_PAL
	virtual MemStream getTempBuf(int) = 0;
#else
	virtual MemStream getTempBuf() = 0;
#endif
#ifdef TARGET_PC
	virtual Gfx& getGfx() = 0;
#else
	virtual Gfx& getGfx() { return *(Gfx*)0; }
#endif
	virtual void sleep(int) {}
	virtual void resetTimer(int) {}
	virtual void startTimer(int) {}
	virtual void stopTimer(int) {}
	virtual float readTimer(int) { return 0.0f; }
	virtual float readTimerSeconds(int) { return 0.0f; }
	virtual void showMsg(char*) {}
	virtual void showMsg(int, int) {}
#if defined(VERSION_PAL) || defined(TARGET_PC)
	virtual bool askMsg(int, int) { return false; }
#else
	virtual bool askMsg(int, int) {}
#endif
	virtual void checkDisk(bool) {}
	virtual TxtStream* getLog(int) = 0;
	virtual int mountCards(bool) { return 0; }
	virtual Controller* getController(int) { return 0; }

	int frame;
};

extern Sys* sys;

#endif
