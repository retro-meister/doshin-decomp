#ifndef KYOJIN_CUBESYS_HPP
#define KYOJIN_CUBESYS_HPP

#include "Kyojin/sys.hpp"

class CubeSys : public Sys {
public:
	static void init();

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
	unsigned char state[0x2C980 - sizeof(Sys)];
};

extern CubeSys cubeSys;

#endif
