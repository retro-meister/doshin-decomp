#ifndef KYOJIN_SYS_HPP
#define KYOJIN_SYS_HPP

class Gfx;
class Window;
class Stream;
class TxtStream;
class Controller;
class HIODevice;

struct CardFileInfo {
	char name[64];
	unsigned int pad40;
	unsigned int time;
	unsigned int pad48;
	unsigned int length;
};

struct TimeString {
	char str[32];
};

class Sys {
public:
	virtual int getDefaults(int);
	virtual void setDefaults(int, int);
	virtual int useHeap(int) = 0;
	virtual void resetHeap(int) = 0;
	virtual TimeString getTimeStr(int, long long) = 0;
	virtual CardFileInfo getCardFileInfo(int) = 0;
	virtual int getCardStatus(int) = 0;
	virtual void setBlack(bool);
	virtual void initGame();
	virtual void startMemTrack(int);
	virtual void stopMemTrack(int);
	virtual void resetMemTrack(int);
	virtual int readMemTrack(int);
	virtual void error(char*);
	virtual void checkHeaps() {}
	virtual Window* openWindow(char*, char*, int, int, int, int);
	virtual Stream* openDVDFile(char*, int);
	virtual Stream* openCardFile(char*, int) { return 0; }
	virtual Stream* createCardFile(char*, int) { return 0; }
	virtual void* loadDVDFileASync(char*, char*);
	virtual void* loadDVDFileSync(char*, char*);
	virtual int formatCard(int);
	virtual void deleteCardFile(char*) {}
	virtual int renameCardFile(char*, char*);
	virtual void setCardFileOffsets(int, int) {}
	virtual int getCardFreeBytes(int);
	virtual int getCardFreeFiles(int);
	virtual long long getCardID(int) { return 0; }
	virtual int keyState(char);
	virtual void update();
	virtual void updateGame();
	virtual int changeDir(char*);
	virtual void getHeapInfo(int, int*, int*);
	virtual void* getTempBuf(int) = 0;
	virtual Gfx& getGfx();
	virtual void sleep(int);
	virtual void resetTimer(int);
	virtual void startTimer(int);
	virtual void stopTimer(int);
	virtual int readTimer(int);
	virtual float readTimerSeconds(int);
	virtual void showMsg(char*);
	virtual void showMsg(int, int);
	virtual bool askMsg(int, int);
	virtual int checkDisk(bool);
	virtual TxtStream* getLog(int) = 0;
	virtual int mountCards(bool);
	virtual Controller* getController(int);

	int frame;
};

extern Sys* sys;
extern HIODevice hio;

#endif
