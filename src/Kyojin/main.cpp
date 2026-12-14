#include "Kyojin/chart.hpp"
#include "Kyojin/comments.hpp"
#include "Kyojin/cubesys.hpp"
#include "Kyojin/filestream.hpp"
#include "Kyojin/gamefilehandler.hpp"
#include "Kyojin/hiodev.hpp"
#include "Kyojin/monscreen.hpp"
#include "Kyojin/object.hpp"
#include "Kyojin/phoscreen.hpp"
#include "Kyojin/sodoru.hpp"
#include "Kyojin/stats.hpp"
#include "Kyojin/titles.hpp"
#include "Kyojin/town.hpp"
#include "Kyojin/txtstream.hpp"

#include <stdio.h>

extern void playMovie(char*, int);
extern char* treeTypes;
extern char* rockTypes;
extern char* humanTypes;
extern char* boxTypes;
extern char* stage4Types;

bool cardIsOK = true;

bool paused;
bool doScreenGrab;
unsigned char* tmpSaveBuf;
int tmpSaveSize;

__declspec(section ".data") HIODevice hio;
GameFileHandler gameFile;
TitleGameMode tm;
MainGameMode gm;
StatsGameMode sm;
MonumentGameMode mm;
PhotoGameMode pm;
OptionsGameMode om;
CommentsGameMode cm;
ChartGameMode chm;
FormatGameMode fm;
NewMapGameMode nm;
LangSelGameMode lsm;

static char commentsJP[2][32] = {"\x8b\x90\x90\x6c\x82\xcc\x83\x68\x83\x56\x83\x93", "\x83\x5a\x81\x5b\x83\x75\x83\x66\x81\x5b\x83\x5e"};
static char commentsEN[2][32] = {"Doshin the Giant", "Save Data"};
static char commentsDE[2][32] = {"Doshin the Giant", "Spieldaten"};
static char commentsIT[2][32] = {"Doshin the Giant", "Dati di gioco"};
static char commentsES[2][32] = {"Doshin the Giant", "Datos"};
static char commentsFR[2][32] = {"Doshin the Giant", "Donn\xe9" "es"};

static inline void resetStats()
{
	Stats* current = gameStats;
	for (int i = 0; i < 50; i++, current++)
		current->reset();
}

static inline int movieAudioTrack()
{
	int track = 0;
	switch (gameOptions.language) {
	case 2:
		track = 0;
		break;
	case 4:
		track = 1;
		break;
	case 3:
		track = 2;
		break;
	case 6:
		track = 3;
		break;
	case 5:
		track = 4;
		break;
	}
	return track;
}

inline int Sys::changeDir(char*)
{
	return 0;
}

inline int Sys::getDefaults(int)
{
	return 0;
}

inline void Sys::initGame()
{
}

inline Gfx& Sys::getGfx()
{
	return *static_cast<Gfx*>(0);
}

int allStatsOR(int stat)
{
	int result = 0;
	for (int i = 0; i < 49; i++)
		result |= gameStats[i].get(stat);
	return result;
}

void getGameStats(bool reload)
{
	if (reload)
		gameStatsLoaded = false;
	if (!gameStatsLoaded) {
		if (GameMode::checkSaveGame(0, false) == 0) {
			sys->getLog(0)->printf("Loading GameStats\n");
			gameFile.optionsOnly = false;
			resetStats();
			gameFile.loadSection(0);
			gameStatsLoaded = true;
		} else {
			sys->getLog(0)->printf("Cant load GameStats\n");
		}
	}
}

void clearGameStats()
{
	Stats* current;
	int day;
	current = gameStats;
	for (day = 0; day < 50; day++, current++)
		current->reset();
}

void GameFileHandler::setBannerLang()
{
	int format = 6;
	char* title;
	char* description;
	switch (gameOptions.language) {
	case 1:
		title = commentsJP[0];
		description = commentsJP[1];
		break;
	case 5:
		title = commentsES[0];
		description = commentsES[1];
		break;
	case 6:
		title = commentsIT[0];
		description = commentsIT[1];
		break;
	case 3:
		title = commentsDE[0];
		description = commentsDE[1];
		format = 7;
		break;
	case 4:
		title = commentsFR[0];
		description = commentsFR[1];
		break;
	case 2:
	default:
		title = commentsEN[0];
		description = commentsEN[1];
		break;
	}

	TimeString time = sys->getTimeStr(format, 0);
	char banner[64];
	sprintf(banner, "%s %s", description, time.str);
	setBanner(title, banner, sys->getGfx().cardBanner);
}

void GameFileHandler::setMap(Map* newMap)
{
	saveMap = newMap;
}

void GameFileHandler::readSection(Stream& stream, int section)
{
	switch (section) {
	case 0:
		skipBanner(stream);
		gameOptions.read(&stream);
		if (!optionsOnly) {
			for (int i = 0; i < 50; i++)
				gameStats[i].read(&stream);
		}
		break;
	case 1:
	case 2:
		if (!saveMap)
			sys->getLog(1)->printf("assert in %s (%d):\n %s\n", "main.cpp", 210, "saveMap");
		if (stream.readInt() != 'D005')
			throw CorruptError(0);
		char padding[8];
		saveMap->loadOverlay(&stream);
		break;
	}
}

void GameFileHandler::writeSection(Stream& stream, int section)
{
	switch (section) {
	case 0:
		setBannerLang();
		writeBanner(stream);
		gameOptions.write(&stream);
		for (int i = 0; i < 50; i++)
			gameStats[i].write(&stream);
		break;
	case 1:
	case 2: {
		if (!saveMap)
			sys->getLog(1)->printf("assert in %s (%d):\n %s\n", "main.cpp", 232, "saveMap");

		objMgr->limitSaveObjects(buildTypes, 250);
		objMgr->limitSaveObjects(treeTypes, 500);
		objMgr->limitSaveObjects(rockTypes, 100);
		objMgr->limitSaveObjects(humanTypes, 300);
		objMgr->limitSaveObjects(boxTypes, 20);
		objMgr->limitSaveObjects(stage4Types, 10);

		int start = stream.getPos();
		stream.writeInt('D005');
		saveMap->saveOverlay(&stream);
		int size = stream.getPos() - start;
		sys->getLog(0)->printf("Total size: %dk\n", size / 1024);
		break;
	}
	}
}

int main()
{
	CubeSys::init();
	resetStats();
	gameOptions.setDefaults();
	Sodoru::resetAllEvents();
	gameFile.init("doshin1.bin");
	gameFile.addSection(0x4000);
	gameFile.addSection(0x26000);
	gameFile.addSection(0x26000);
	gameFile.saveMap = 0;
	gameFile.optionsOnly = false;
	gameFile.loadedCardID = -1;
	tmpSaveSize = gameFile.getSectionSize(1);
	tmpSaveBuf = new unsigned char[tmpSaveSize];

	sys->changeDir("/doshin");
	int language = sys->getDefaults(1);
	switch (language) {
	case 0:
		gameOptions.language = 2;
		break;
	case 1:
		gameOptions.language = 3;
		break;
	case 2:
		gameOptions.language = 4;
		break;
	case 3:
		gameOptions.language = 5;
		break;
	case 4:
		gameOptions.language = 6;
		break;
	case 5:
		gameOptions.language = 2;
		break;
	default:
		gameOptions.language = 2;
		break;
	}
	if (!gameFile.check()) {
		GameMode::checkSaveGame(0, false);
		if (language == 5)
			gameOptions.language = 0;
	} else {
		gameFile.optionsOnly = true;
		gameFile.loadSection(0);
		gameFile.optionsOnly = false;
	}

	int mode = 1;
	if (gameOptions.language == 0)
		mode = 17;
	for (;;) {
		sys->getLog(0)->printf("New Game Mode: %d\n", mode);
		int next = 2;
		switch (mode) {
		case 22:
			if (nm.init(mode))
				next = nm.go();
			break;
		case 21:
			if (fm.init(mode))
				next = fm.go();
			break;
		case 20:
			next = 6;
		case 19:
			if (chm.init(mode))
				next = chm.go();
			break;
		case 18:
			if (cm.init(mode))
				next = cm.go();
			break;
		case 17:
			if (lsm.init(mode))
				next = lsm.go();
			break;
		case 16:
			if (om.init(mode))
				next = om.go();
			break;
		case 1:
		case 2:
			if (tm.init(mode))
				next = tm.go();
			break;
		case 3:
			if (sm.init(mode))
				next = sm.go();
			break;
		case 13:
			next = 6;
		case 12:
			if (mm.init(mode))
				next = mm.go();
			break;
		case 15:
			next = 6;
		case 14:
			if (pm.init(mode))
				next = pm.go();
			break;
		case 4:
		case 5:
		case 6:
		case 7:
		case 8:
		case 9:
		case 10:
		case 11:
			if (gm.init(mode))
				next = gm.go();
			break;
		case 27:
			sys->initGame();
			playMovie("/doshin/thp/stfrlf30.thp", 0);
			break;
		case 24:
			sys->initGame();
			playMovie("/doshin/thp/ending01f30.thp", movieAudioTrack());
			next = 8;
			break;
		case 25:
			sys->initGame();
			playMovie("/doshin/thp/ending02f30.thp", movieAudioTrack());
			next = 8;
			break;
		case 26:
			sys->initGame();
			playMovie("/doshin/thp/ending03f30.thp", movieAudioTrack());
			next = 8;
			break;
		case 23:
			sys->initGame();
			playMovie("/doshin/thp/opening01f30.thp", movieAudioTrack());
			next = 7;
			break;
		}
		mode = next;
	}
}

void logFileRead(int length, int requested, int bytes, int total, int skipped)
{
	sys->getLog(0)->printf("got file len %d,%d\n", length, requested);
	sys->getLog(0)->printf("read %d bytes, total = %d\n", bytes, total);
	sys->getLog(0)->printf("skip %d bytes\n", skipped);
}

void logFileWrite(char* name, int size)
{
	sys->getLog(0)->printf("write %s,%d\n", name, size);
}
