#ifndef KYOJIN_CUBESYS_HPP
#define KYOJIN_CUBESYS_HPP
#ifdef TARGET_PC
#include <atomic>
#endif

#include <dolphin/card.h>
#include <dolphin/dvd.h>
#include <dolphin/os.h>
#include <dolphin/pad.h>

#include "Kyojin/controller.hpp"
#include "Kyojin/filestream.hpp"
#include "Kyojin/showmsg.hpp"
#include "Kyojin/sys.hpp"
#include "Kyojin/txtstream.hpp"

class Card;
class Gfx;

class MemHeap {
public:
	MemHeap()
	{
		handle = 0;
		start = 0;
		end = 0;
	}

	void reset();
	void init(char*, int);

	void* start;
	void* end;
	int handle;
	char name[32];
};

class CubeController : public Controller {
public:
	virtual void setRumble(int, int);

	void update(PADStatus*);
	void init(int);
	void updateRumble();

	int rumbleTimer;
	int rumbleType;
	int rumbleArg;
	int chan;
};

class LogStream : public TxtStream {
public:
	virtual void writeln(char*);
	virtual void startPrint();
	virtual void endPrint();
};

class GfxLogStream : public TxtStream {
public:
	GfxLogStream()
	{
		col = 0;
		row = 0;
		numRows = 26;
	}

	virtual void writeln(char*);
	virtual void startPrint();
	virtual void endPrint();
	void draw(Gfx&);

	int col;
	int row;
	int numRows;
	char lines[60][80];
};

struct DVDFile : public DVDFileInfo {
#ifdef TARGET_PC
	std::atomic<bool> done;
#else
	bool done;
#endif
	int result;
	CardFileInfo info;
	void (*callback)(int);
	int callbackArg;
};

class DVDFileStream : public FileStream {
public:
	virtual void close();
	virtual int getLength();
	virtual int syncRead();
	virtual bool checkRead();
	virtual void writeBytes(int, void*, int);
	virtual void readBytes(int, void*, int);
	virtual bool readBytesASync(int, void*, int);
	virtual void* getFileInfo();
	virtual char* getFilename();
	virtual void setCallback(void (*)(int), int);

	bool open(char*);
#ifdef TARGET_PC
	static void readCallback(s32, DVDFileInfo*);
#else
	static void readCallback(long, DVDFileInfo*);
#endif

	DVDFile file;
};

class CardStream : public FileStream {
public:
	virtual void skip(int);
	virtual void close();
	virtual int getLength();
	virtual void writeBytes(int, void*, int);
	virtual void readBytes(int, void*, int);
	virtual void* getFileInfo();
	virtual char* getFilename();

	Card* card;
};

class Card {
public:
	bool mount();
	CardFileInfo getFileInfo(int);
	void open(char*, int);
	void create(char*, int);
	void close();
	void rename(char*, char*);
	void remove(char*);
	bool format();
	void read(int, void*, int);
	void write(int, void*, int);
	void setOffsets(int, int);
	void init(int);

	CARDFileInfo file;
	CardFileInfo info;
#ifdef TARGET_PC
	alignas(32) char workArea[CARD_WORKAREA_SIZE];
#else
	char workArea[CARD_WORKAREA_SIZE] ATTRIBUTE_ALIGN(32);
#endif
	s32 sectorSize;
	int status;
	int chan;
	bool isOpen;
	int error;
	int result;
	CardStream stream;
	int mode;
};

struct MemTrack {
	void reset()
	{
		total = 0;
		start = 0;
	}

	int start;
	int total;
};

class CubeSys : public Sys {
public:
	virtual void useHeap(MemHeap&);
	virtual int getDefaults(int);
	virtual void setDefaults(int, int);
	virtual int useHeap(int);
	virtual void resetHeap(int);
	virtual TimeString getTimeStr(int, long long);
	virtual CardFileInfo getCardFileInfo(int);
	virtual int getCardStatus(int);
	virtual void setBlack(bool);
	virtual void initGame();
	virtual void startMemTrack(int);
	virtual void stopMemTrack(int);
	virtual void resetMemTrack(int);
	virtual int readMemTrack(int);
	virtual void error(char*);
	virtual void checkHeaps();
	virtual Window* openWindow(char*, char*, int, int, int, int);
	virtual Stream* openDVDFile(char*, int);
	virtual Stream* openCardFile(char*, int);
	virtual Stream* createCardFile(char*, int);
	virtual void* loadDVDFileASync(char*, char*);
	virtual void* loadDVDFileSync(char*, char*);
	virtual bool formatCard(int);
	virtual void deleteCardFile(char*);
	virtual void renameCardFile(char*, char*);
	virtual void setCardFileOffsets(int, int);
	virtual int getCardFreeBytes(int);
	virtual int getCardFreeFiles(int);
	virtual long long getCardID(int);
	virtual int keyState(char);
	virtual void update();
	virtual void updateGame();
	virtual int changeDir(char*);
	virtual void getHeapInfo(int, int*, int*);
#ifdef VERSION_PAL
	virtual MemStream getTempBuf(int);
#else
	virtual MemStream getTempBuf();
#endif
	virtual Gfx& getGfx();
	virtual void sleep(int);
	virtual void resetTimer(int);
	virtual void startTimer(int);
	virtual void stopTimer(int);
	virtual float readTimer(int);
	virtual float readTimerSeconds(int);
	virtual void showMsg(char*);
	virtual void showMsg(int, int);
	virtual bool askMsg(int, int);
	virtual void checkDisk(bool);
	virtual TxtStream* getLog(int);
	virtual int mountCards(bool);
	virtual Controller* getController(int);

	static void init();
#ifdef VERSION_JP
	void initGfx();
#endif
	int numOpenDVDFiles();
	MemHeap* getHeap(int);
	DVDFileStream* getFreeFile();
	void reset();
	void checkReset();

	int curHeap;
	CubeController controllers[4];
	MemHeap sysHeap;
	MemHeap mainHeap;
	MemHeap jpegHeap;
	OSTime time;
	OSTime frameTicks;
	OSStopwatch timers[32];
	PADStatus pads[4];
	GfxLogStream gfxLog;
	DVDFileStream files[400];
	MemTrack memTrack[32];
	LogStream log;
	Card cards[2];
	ErrorMessage errMsg;
	char pad2C944[0x2C];
	bool resetPressed;
	bool dvdError;
};

extern CubeSys cubeSys;

#endif
