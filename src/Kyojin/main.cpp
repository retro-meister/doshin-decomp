#include "Kyojin/THPPlay.hpp"
#include "Kyojin/chart.hpp"
#include "Kyojin/comments.hpp"
#include "Kyojin/cubesys.hpp"
#include "Kyojin/filestream.hpp"
#include "Kyojin/gamefilehandler.hpp"
#include "Kyojin/hiodev.hpp"
#include "Kyojin/main.hpp"
#include "Kyojin/monscreen.hpp"
#include "Kyojin/object.hpp"
#include "Kyojin/phoscreen.hpp"
#include "Kyojin/sodoru.hpp"
#include "Kyojin/stats.hpp"
#include "Kyojin/titles.hpp"
#include "Kyojin/town.hpp"
#include "Kyojin/txtstream.hpp"

#include <stdio.h>

bool cardIsOK = true;

bool paused;
bool doScreenGrab;
unsigned char* tmpSaveBuf;
int tmpSaveSize;

HIODevice hio;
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
#ifdef VERSION_PAL
LangSelGameMode lsm;

static char commentsJP[2][32] = {"\x8b\x90\x90\x6c\x82\xcc\x83\x68\x83\x56\x83\x93", "\x83\x5a\x81\x5b\x83\x75\x83\x66\x81\x5b\x83\x5e"};
static char commentsEN[2][32] = {"Doshin the Giant", "Save Data"};
static char commentsDE[2][32] = {"Doshin the Giant", "Spieldaten"};
static char commentsIT[2][32] = {"Doshin the Giant", "Dati di gioco"};
static char commentsES[2][32] = {"Doshin the Giant", "Datos"};
static char commentsFR[2][32] = {"Doshin the Giant", "Donn\xe9" "es"};
#endif

static inline void resetStats()
{
	Stats* current = gameStats;
	for (int i = 0; i < 50; i++, current++)
		current->reset();
}

#ifdef VERSION_PAL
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
#endif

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
	for (int day = 0; day < 50; day++) {
		Stats* current = &gameStats[day];
		current->reset();
	}
}

#ifdef VERSION_PAL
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
#endif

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
#ifdef VERSION_PAL
			sys->getLog(1)->printf("assert in %s (%d):\n %s\n", "main.cpp", 210, "saveMap");
#else
			sys->getLog(1)->printf("assert in %s (%d):\n %s\n", "main.cpp", 135, "saveMap");
#endif
		if (stream.readInt() != 'D005')
			throw CorruptError();
		saveMap->loadOverlay(&stream);
		break;
	}
}

void GameFileHandler::writeSection(Stream& stream, int section)
{
	switch (section) {
	case 0:
#ifdef VERSION_PAL
		setBannerLang();
#endif
		writeBanner(stream);
		gameOptions.write(&stream);
		for (int i = 0; i < 50; i++)
			gameStats[i].write(&stream);
		break;
	case 1:
	case 2: {
		if (!saveMap)
#ifdef VERSION_PAL
			sys->getLog(1)->printf("assert in %s (%d):\n %s\n", "main.cpp", 232, "saveMap");
#else
			sys->getLog(1)->printf("assert in %s (%d):\n %s\n", "main.cpp", 156, "saveMap");
#endif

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

#ifdef VERSION_JP
static inline void setGameBanner()
{
	static char line1[] = "\x8b\x90\x90\x6c\x82\xcc\x83\x68\x83\x56\x83\x93";
	static char line2[] = "\x83\x5a\x81\x5b\x83\x75\x83\x66\x81\x5b\x83\x5e";
	TimeString time = sys->getTimeStr(3, 0);
	char banner[64];
	sprintf(banner, "%s %s", line2, time.str);
	gameFile.setBanner(line1, banner, sys->getGfx().cardBanner);
}
#endif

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
#ifdef VERSION_JP
	setGameBanner();
#endif
	gameFile.saveMap = 0;
	gameFile.optionsOnly = false;
	gameFile.loadedCardID = -1;
	tmpSaveSize = gameFile.getSectionSize(1);
	tmpSaveBuf = new unsigned char[tmpSaveSize];

#ifdef VERSION_PAL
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
#endif

	int mode = 1;
#ifdef VERSION_PAL
	if (gameOptions.language == 0)
		mode = MODE_LANGUAGE;
#endif
	for (;;) {
#ifdef VERSION_PAL
		sys->getLog(0)->printf("New Game Mode: %d\n", mode);
#endif
		int next = 2;
		switch (mode) {
		case MODE_NEW_MAP:
			if (nm.init(mode))
				next = nm.go();
			break;
		case MODE_FORMAT:
			if (fm.init(mode))
				next = fm.go();
			break;
		case MODE_DAY_CHART:
			next = 6;
		case MODE_CHART:
			if (chm.init(mode))
				next = chm.go();
			break;
		case MODE_COMMENTS:
			if (cm.init(mode))
				next = cm.go();
			break;
#ifdef VERSION_PAL
		case MODE_LANGUAGE:
			if (lsm.init(mode))
				next = lsm.go();
			break;
#endif
		case MODE_OPTIONS:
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
		case MODE_CREDITS:
			sys->initGame();
#ifdef VERSION_PAL
			playMovie("/doshin/thp/stfrlf30.thp", 0);
#else
			playMovie("/doshin/thp/stfrl.thp");
#endif
			break;
		case MODE_ENDING_1:
			sys->initGame();
#ifdef VERSION_PAL
			playMovie("/doshin/thp/ending01f30.thp", movieAudioTrack());
#else
			playMovie("/doshin/thp/ending01.thp");
#endif
			next = 8;
			break;
		case MODE_ENDING_2:
			sys->initGame();
#ifdef VERSION_PAL
			playMovie("/doshin/thp/ending02f30.thp", movieAudioTrack());
#else
			playMovie("/doshin/thp/ending02.thp");
#endif
			next = 8;
			break;
		case MODE_ENDING_3:
			sys->initGame();
#ifdef VERSION_PAL
			playMovie("/doshin/thp/ending03f30.thp", movieAudioTrack());
#else
			playMovie("/doshin/thp/ending03.thp");
#endif
			next = 8;
			break;
		case MODE_OPENING:
			sys->initGame();
#ifdef VERSION_PAL
			playMovie("/doshin/thp/opening01f30.thp", movieAudioTrack());
#else
			playMovie("/doshin/thp/opening01.thp");
#endif
			next = 7;
			break;
		}
		mode = next;
	}
}

static void logFileSkip(int skipped)
{
	sys->getLog(0)->printf("skip %d bytes\n", skipped);
}

static void logFileRead(int length, int requested, int bytes, int total)
{
	sys->getLog(0)->printf("got file len %d,%d\n", length, requested);
	sys->getLog(0)->printf("read %d bytes, total = %d\n", bytes, total);
}

static void logFileWrite(char* name, int size)
{
	sys->getLog(0)->printf("write %s,%d\n", name, size);
}
