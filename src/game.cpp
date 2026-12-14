#include "Kyojin/showmsg.hpp"
#include <dolphin/dvd.h>
#ifdef TARGET_PC
#include <pc_gx.h>
#include <pc_platform.h>
#endif
#include <dolphin/gx.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "Kyojin/game.hpp"
#include "Kyojin/hud.hpp"
#include "Kyojin/camera.hpp"
#include "Kyojin/controller.hpp"
#include "Kyojin/debug.hpp"
#include "Kyojin/dosh.hpp"
#include "Kyojin/effect.hpp"
#include "Kyojin/flock.hpp"
#include "Kyojin/gamefilehandler.hpp"
#include "Kyojin/gamemode.hpp"
#include "Kyojin/gfx.hpp"
#include "Kyojin/hiodev.hpp"
#include "Kyojin/human.hpp"
#include "Kyojin/lod.hpp"
#include "Kyojin/main.hpp"
#include "Kyojin/map.hpp"
#include "Kyojin/menu.hpp"
#include "Kyojin/musyxmgr.hpp"
#include "Kyojin/options.hpp"
#include "Kyojin/overlay.hpp"
#include "Kyojin/phoscreen.hpp"
#include "Kyojin/shadow.hpp"
#include "Kyojin/shapemgr.hpp"
#include "Kyojin/smoke.hpp"
#include "Kyojin/sodoru.hpp"
#include "Kyojin/stats.hpp"
#include "Kyojin/statsoverlay.hpp"
#include "Kyojin/texture.hpp"
#include "Kyojin/town.hpp"
#include "Kyojin/txtstream.hpp"
#include "Kyojin/water.hpp"
#include "Kyojin/window.hpp"

inline Stats::Stats()
{
	reset();
}

Stats gameStats[50];
GameOptions gameOptions;
Window* v1;
Window* v2;
Map* map;
Water* water;
TimerView* timerView;
Sun* sun;
Sky* sky;
ShadowMgr* shadMgr;
LODMgr* lodMgr;
ObjectMgr* objMgr;
class WaterOverlay* waterOverlay;
class DoshinOverlay* doshOverlay;
class EditOverlay* editOverlay;
DoshCamera* doshCam;
SmokeMgr* smokeMgr;
WaterReflection* waterRef;
WaterSplash* waterSplash;
Doshin* dosh;
class OverlaySwitch* overlay;
Stats* stats;
bool gameStatsLoaded;
LightMgr* lightMgr;
class FeelingMgr* feelMgr;
EffectMgr* effMgr;
FlockMgr* flockMgr;
class Stars* stars;
class NiceMap* niceMap;
StatsOverlay* statsPage;
class ParticleMgr* partMgr;
Menu* pauseMenu;
Sodoru* sodoru;
GameMode* currGameMode;
bool GameMode::triedToMakeNewData;

static Texture::Tile pauseTiles[] = {
	{ 1, 0, 0, 256, 33 },
	{ 2, 0, 32, 256, 65 },
	{ 3, 0, 64, 256, 97 },
	{ 4, 0, 96, 256, 129 },
	{ 5, 0, 128, 256, 161 },
	{ 6, 0, 160, 256, 193 },
	{ 7, 0, 192, 256, 225 },
	{ 8, 0, 224, 256, 256 },
	{ 9, 0, 96, 256, 129 },
	{ 0, 0, 0, 0, 0 },
};

void GameOptions::setDefaults()
{
	rumble = true;
	subtitles = 0;
	stereo = sys->getDefaults(0);
	hateMask = 0;
	loveMask = 0;
	newMap = false;
	gameStarted = 0;
	pad1C = 1;
#ifdef VERSION_PAL
	language = 0;
	textLanguage = 0;
#endif
}

#ifdef VERSION_PAL
Path GameOptions::getLangDir(char* base)
{
	Path dir;
	strcpy(dir.str, base);
	switch (language) {
	case 4: strcat(dir.str, "/fr"); break;
	case 3: strcat(dir.str, "/de"); break;
	case 6: strcat(dir.str, "/it"); break;
	case 5: strcat(dir.str, "/es"); break;
	case 2: strcat(dir.str, "/en"); break;
	}
	if (DVDConvertPathToEntrynum(dir.str) < 0) {
		strcpy(dir.str, base);
		strcat(dir.str, "/en");
	}
	return dir;
}
#endif

void GameOptions::write(Stream* s)
{
	s->writeInt('CONF');
	int flags = 0;
	if (rumble) flags |= 1;
	if (stereo) flags |= 2;
	if (newMap) flags |= 4;
	s->writeInt(flags);
	s->writeInt(subtitles);
	s->writeInt(gameStarted);
	s->writeInt('MONU');
	s->writeInt(loveMask);
	s->writeInt(hateMask);
	s->writeInt('MAPN');
	s->writeInt(pad1C);
#ifdef VERSION_PAL
	s->writeInt('LANG');
	s->writeInt(language);
	s->writeInt(textLanguage);
#endif
	s->writeInt(0);
}

void GameOptions::read(Stream* s)
{
	int tag;
	while ((tag = s->readInt()) != 0) {
		switch (tag) {
		case 'CONF': {
			int flags = s->readInt();
			rumble = flags & 1;
			stereo = flags & 2;
			newMap = flags & 4;
			subtitles = s->readInt();
			gameStarted = s->readInt();
			break;
		}
		case 'MONU':
			loveMask = s->readInt();
			hateMask = s->readInt();
			break;
		case 'MAPN':
			pad1C = s->readInt();
			break;
#ifdef VERSION_PAL
		case 'LANG':
			language = s->readInt();
			textLanguage = s->readInt();
			break;
#endif
		}
	}
	if (!sys->getDefaults(0)) {
		stereo = false;
	}
	configure();
}

void GameOptions::configure()
{
	sys->getController(0)->rumbleEnabled = rumble;
	sndMgr->setStereo(stereo);
	sys->setDefaults(0, stereo);
}

static inline void setTimerColour(int index, Colour colour)
{
	timerView->colours[index] = colour;
}

void GameMode::initSysObjects()
{
	KYOJIN_LOG_INIT("GameMode: initSys()\n");
	KYOJIN_LOG_INIT("Stopping sound\n");
	sndMgr->stopAll();
	KYOJIN_LOG_INIT("Init game\n");
	sys->initGame();
	sys->showMsg(MSG_ACCESS_SAVE, 1);
	KYOJIN_LOG_INIT("Resetting\n");
	debug.reset();
	shpMgr.init();
	stats = gameStats;
	timerView = new TimerView;
	setTimerColour(0, Colour::WHITE);
	setTimerColour(1, Colour::LTBLUE);
	setTimerColour(2, Colour::GREEN);
	setTimerColour(3, Colour::YELLOW);
	KYOJIN_LOG_INIT("Restarting sound\n");
	sndMgr->restart();
	currGameMode = this;
	KYOJIN_LOG_INIT("initSys OK\n");
}

void GameMode::checkScreenGrab()
{
	if (doScreenGrab) {
		GXFlush();
		GXDrawDone();
		GXWaitDrawDone();
#ifdef TARGET_PC
		if (!doshin_capture_efb()) {
			doScreenGrab = false;
			return;
		}
#endif
		unsigned char* row = new unsigned char[640 * 3];
		for (int y = 0; y < 448; y++) {
			int n = 0;
			for (int x = 0; x < 640; x++) {
				u32 pixel;
				GXPeekARGB(x, y, &pixel);
#ifdef TARGET_PC
				row[n++] = pixel >> 16;
				row[n++] = pixel >> 8;
				row[n++] = pixel;
#else
				unsigned char* argb = (unsigned char*)&pixel;
				row[n++] = argb[1];
				row[n++] = argb[2];
				row[n++] = argb[3];
#endif
			}
			hio.write(1, row, n);
		}
		hio.flush();
#ifdef TARGET_PC
		delete[] row;
#else
		delete row;
#endif
		doScreenGrab = false;
	}
}

int GameMode::checkSaveGame(int message, bool checkID)
{
	int result = 2;
	int step = 0;
	cardIsOK = false;
	triedToMakeNewData = false;
	while (step != 6) {
		switch (step) {
		case 0: {
			int error = sys->mountCards(true);
			gameFile.cardID = sys->getCardID(0);
			if (error) {
				step = 3;
				int format = sys->askMsg(error, 0);
				if (error == MSG_ASK_FORMAT_CARD && format && sys->askMsg(MSG_ASK_FORMAT, 0)) {
					step = 1;
				}
			} else {
				step = 4;
			}
			break;
		}
		case 4:
			step = 3;
			if (!gameFile.exists()) {
				sys->showMsg(MSG_NO_SAVE_DATA, 120);
				if (sys->askMsg(MSG_ASK_CREATE_SAVE, 0)) {
					int size = gameFile.getTotalSize();
					if (sys->getCardFreeBytes(0) < size) {
						sys->askMsg(MSG_NO_SPACE, 0);
					} else if (!sys->getCardFreeFiles(0)) {
						sys->askMsg(MSG_NO_FILE_SLOTS, 0);
					} else {
						step = 2;
					}
				}
			} else if (gameFile.check()) {
				cardIsOK = true;
				step = 7;
				if (checkID) {
					if (gameFile.cardID != gameFile.loadedCardID && !sys->askMsg(MSG_ASK_CHANGE_CARD, 0)) {
						result = 2;
						step = 6;
					}
				} else {
					gameFile.loadedCardID = gameFile.cardID;
				}
			} else if (sys->askMsg(MSG_ASK_RECREATE, 0)) {
				sys->showMsg(MSG_ERASING_CORRUPT, 120);
				gameFile.erase();
				step = 2;
			}
			break;
		case 1:
			step = 3;
			sys->showMsg(MSG_FORMATTING, 1);
			if (!(unsigned char)sys->formatCard(0)) {
				sys->showMsg(2, 120);
			} else {
				sys->showMsg(MSG_FORMATTED, 120);
				if (sys->askMsg(MSG_ASK_CREATE_SAVE, 0)) {
					step = 2;
				}
			}
			break;
		case 2:
			sys->showMsg(MSG_CREATING, 1);
			gameOptions.gameStarted = 0;
			if (gameFile.create()) {
				sys->showMsg(MSG_CREATED, 120);
				step = 7;
			} else {
				sys->showMsg(9, 120);
				step = 3;
			}
			triedToMakeNewData = true;
			break;
		case 3:
			if (message) {
				if (sys->askMsg(message, 0)) {
					result = 1;
					step = 6;
				} else if (message == MSG_ASK_QUIT) {
					result = 2;
					step = 6;
				} else {
					step = 0;
				}
			} else {
				result = 2;
				step = 6;
			}
			break;
		case 7:
			if (message == MSG_ASK_QUIT) {
				sys->showMsg(MSG_SAVING, 1);
			}
			cardIsOK = true;
			step = 6;
			result = 0;
			break;
		}
	}
	if (result != 2) {
		gameFile.loadedCardID = gameFile.cardID;
	}
	return result;
}

int GameMode::checkSavePhoto(bool checkSpace)
{
	int result = 2;
	PhotoFileHandler file(0, 0);
	int step = 0;
	while (step != 2) {
		switch (step) {
		case 0: {
			int error = sys->mountCards(true);
			if (error) {
				int format = sys->askMsg(error, 0);
				step = 2;
				if (error == MSG_ASK_FORMAT_CARD && format && sys->askMsg(MSG_ASK_FORMAT, 0)) {
					step = 1;
				}
			} else if (checkSpace) {
				step = 2;
				int size = file.getTotalSize();
				if (sys->getCardFreeBytes(0) < size) {
					sys->askMsg(MSG_NO_SPACE, 0);
				} else if (!sys->getCardFreeFiles(0)) {
					sys->askMsg(MSG_NO_FILE_SLOTS, 0);
				} else {
					step = 4;
				}
			} else {
				step = 4;
			}
			break;
		}
		case 3:
			sys->showMsg(MSG_CREATING, 1);
			if (gameFile.create()) {
				gameFile.loadedCardID = gameFile.cardID;
				sys->showMsg(MSG_CREATED, 120);
			} else {
				sys->showMsg(9, 120);
			}
			step = 4;
			break;
		case 1:
			sys->showMsg(MSG_FORMATTING, 1);
			if (!(unsigned char)sys->formatCard(0)) {
				sys->showMsg(2, 120);
				step = 5;
			} else {
				sys->showMsg(MSG_FORMATTED, 120);
				if (sys->askMsg(MSG_ASK_CREATE_SAVE, 0)) {
					step = 3;
				} else {
					step = 4;
				}
			}
			break;
		case 5:
			step = 2;
			result = 2;
			break;
		case 4:
			step = 2;
			result = 0;
			break;
		}
	}
	return result;
}

bool BasicGameMode::init(int param)
{
	pad4 = param;
	state = 0;
	initSysObjects();
	initGfx(sys->getGfx());
	window = sys->openWindow("2d", "cube", 0, 0, 640, 480);
	window->scene = new Node;
	menu = createMenu();
	if (menu) {
		menu->show();
	}
	window->initGfx();
	Camera* cam = new Camera;
	cam->setOrtho(0, 480, 0, 640);
	window->camera = cam;
	return true;
}

int BasicGameMode::go()
{
	Gfx& gfx = sys->getGfx();
	while (!state) {
		sys->update();
		gfx.startDraw();
		window->draw();
		draw(sys->getGfx());
		if (menu) {
			menu->draw(sys->getGfx());
		}
		fader.draw(sys->getGfx());
		gfx.endDraw();
		gfx.endFrame();
		if (menu && menu->confirmed) {
			onMenu(menu->getSelection());
			menu->confirmed = false;
		}
	}
	sndMgr->stopAll();
	return state;
}

static inline void setPauseTexture(Texture* texture)
{
	Menu* menu = pauseMenu;
	menu->texture = texture;
}

void MainGameMode::initModeObjects()
{
	shpMgr.preLoad();
	objMgr = new ObjectMgr;
	lightMgr = new LightMgr;
	shadMgr = new ShadowMgr;
	lodMgr = new LODMgr;
	fader = new Fader;
	pauseMenu = new Menu(350, 150, 0, 0);
	setPauseTexture(menuTex);
	doshCam = new DoshCamera;
	flockMgr = new FlockMgr;
	smokeMgr = new SmokeMgr;
	sky = new Sky;
	sun = new Sun;
	water = new Water;
	sodoru = new Sodoru;
	statsPage = new StatsOverlay;
	niceMap = new NiceMap;
	overlay = new OverlaySwitch;
	effMgr = new EffectMgr;
	feelMgr = new FeelingMgr;
	waterRef = new WaterReflection(doshCam);
	waterOverlay = new WaterOverlay(doshCam);
	waterSplash = new WaterSplash;
	doshOverlay = new DoshinOverlay;
	editOverlay = new EditOverlay;
	stars = new Stars;
	partMgr = new ParticleMgr;
	Human::loadIcons(sys->getGfx());
}

void MainGameMode::addModeObjects(Node* world, Node* hud)
{
	hud->add(waterRef);
	hud->add(overlay);
	hud->add(fader);
	world->add(lightMgr);
	world->add(sun);
	world->add(stars);
	world->add(map);
	world->add(objMgr);
	world->add(feelMgr);
	world->add(lodMgr);
	world->add(shadMgr);
	world->add(water);
	world->add(waterSplash);
	world->add(new NodeDrawer(&map->surface));
	world->add(smokeMgr);
	world->add(partMgr);
}

static inline void lookAtDosh(Camera& camera)
{
	camera.target = dosh->pos;
	Vector3 up;
	Vector3 pad;
	up.set(0, 1, 0);
	if (camera.pos.x == camera.target.x && camera.pos.z == camera.target.z) {
		camera.target.x += 10.0;
		camera.target.z += 10.0;
	}
	C_MTXLookAt(camera.view.m, &camera.pos, &up, &camera.target);
}

static inline int randomMapIndex()
{
	return (rand() & 255) + ((rand() & 255) << 8);
}

bool MainGameMode::initMap(int mode)
{
	bool load;
	bool fromRAM;
	char* filename;
	char* map1 = "/doshin/maps/map1.bin";
	char* map2 = "/doshin/maps/map2.bin";
	char* map3 = "/doshin/maps/map3.bin";
	char* map4 = "/doshin/maps/map4.bin";
	char* map5 = "/doshin/maps/map5.bin";
	load = false;
	fromRAM = false;
	switch (mode) {
	case 7: gameOptions.pad1C = 1; filename = map1; break;
	case 8: gameOptions.pad1C = 2; filename = map2; break;
	case 9: gameOptions.pad1C = 3; filename = map3; break;
	case 10: gameOptions.pad1C = 4; filename = map4; break;
	case 11: gameOptions.pad1C = 5; filename = map5; break;
	case 5:
	case 6:
		filename = map1;
		fromRAM = true;
		load = true;
		break;
	case 4:
		filename = map1;
		load = true;
		break;
	default:
		sys->getLog(1)->printf("Bad game mode");
	}
	int& mapID = gameOptions.pad1C;
	if (mapID == 2) {
		filename = map2;
		if (!fromRAM) {
			load = false;
		}
	}
	sys->startMemTrack(5);
	map = new Map(256, 200, doshCam);
	sys->stopMemTrack(5);
	switch (mapID) {
	case 5:
		map->textureSet = 2;
		break;
	}
	gameFile.setMap(map);
	map->load(filename, !load);
	if (load) {
		bool ok = false;
		if (fromRAM) {
			ok = gameFile.loadSection(tmpSaveBuf, tmpSaveSize, 1);
		} else {
			int sec = gameOptions.gameStarted & 1 ? 1 : 2;
			sys->getLog(0)->printf("Loading map from section %d\n", sec);
			if (!gameFile.getSectionCheck(sec)) {
				sec = sec == 1 ? 2 : 1;
				sys->getLog(0)->printf("Reverting to section %d\n", sec);
			}
			if (gameFile.getSectionCheck(sec)) {
				ok = gameFile.loadSection(sec);
			}
		}
		if (!ok) {
			if (sys->mountCards(true)) {
				sys->askMsg(13, 0);
			} else {
				sys->askMsg(12, 0);
				if (sys->askMsg(MSG_ASK_RECREATE, 0)) {
					sys->showMsg(MSG_ERASING_CORRUPT, 120);
					gameFile.erase();
					sys->showMsg(MSG_CREATING, 1);
					gameOptions.gameStarted = 0;
					if (gameFile.create()) {
						gameFile.loadedCardID = gameFile.cardID;
						sys->showMsg(MSG_CREATED, 120);
					} else {
						sys->showMsg(9, 120);
					}
				}
			}
			return false;
		}
		getGameStats(false);
	}
	if (!load) {
		clearGameStats();
		map->updateStats(&gameStats[1]);
		stats->set(STAT_DAY, 1);
	}
	if (load) {
		sun->setTimeInSeconds(stats->get(STAT_CURRTIME));
	}
	if (stats->get(STAT_DAY) >= 4) {
		if (map->grain != 256) {
			KYOJIN_LOG_ASSERT("game.cpp", 846, 780, "map->grain==256");
		}
		for (int i = 0; i < 30; i++) {
			map->setColourIndex(randomMapIndex(), 15);
		}
	}
	for (int i = 0; i < 15; i++) {
		map->setTreasure(randomMapIndex());
	}
	DoshStartObject* start = (DoshStartObject*)objMgr->find('spos', (Object*)0);
	dosh = (Doshin*)objMgr->find('dos1', (Object*)0);
	if (!dosh) {
		sys->getLog(0)->printf("Doshin not in map!");
		if (&sys->getGfx()) {
			sys->getGfx().drawDebug(120);
		}
		return false;
	}
	map->copyObjectParms(dosh, 'dos1');
	if (!stats->get(STAT_CURRTIME)) {
		if (start) {
			dosh->pos = start->getStartPos();
		}
		objMgr->procEvent(EVT_DAY_START);
		Sodoru::resetAllEvents();
		Sodoru::trigger(1);
	}
	if (dosh->pos.length() > 24500) {
		Vector3& p = dosh->pos;
		if (p.length() > 24500) {
			p.normalize();
			p.scale(24500);
		}
	}
	doshCam->subject = dosh;
	doshCam->setPersp(20000);
	doshCam->pos = dosh->pos;
	doshCam->pos.z -= 100;
	doshCam->pos.y += 100;
	lookAtDosh(*doshCam);
	doshCam->setDefaultMode(CAM_FOLLOW, dosh);
	if (mapID == 1 && !stats->get(STAT_CURRTIME) && stats->get(STAT_DAY) == 1) {
		doshCam->setMode(CAM_INTRO, dosh);
	}
	sys->startMemTrack(6);
	Cloud::loadTextures(sys->getGfx());
	for (int i = 0; i < 100; i++) {
		new Cloud;
	}
	DoshShock::loadTextures(sys->getGfx());
	sys->stopMemTrack(6);
	return true;
}

bool MainGameMode::init(int mode)
{
	pad4 = mode;
	state = 0;
	initSysObjects();
	Gfx& gfx = sys->getGfx();
#ifdef VERSION_PAL
	Path dir;
	dir = gameOptions.getLangDir("/doshin/textures");
	sys->changeDir(dir.str);
	menuTex = gfx.loadTexture("mnu.tpl");
#else
	menuTex = gfx.loadTexture("/doshin/textures/mnu.tpl");
#endif
	Texture::Tile* tiles = pauseTiles;
	menuTex->setTiles(tiles);
	initModeObjects();
	if (!initMap(mode)) {
		sndMgr->stopAll();
		return false;
	}
	sys->startMemTrack(3);
	v1 = sys->openWindow("3d", "cube", 0, 0, 640, 480);
	v2 = sys->openWindow("2d", "cube", 0, 0, 640, 480);
	v1->scene = new TestNode;
	v2->scene = new Node;
	addModeObjects(v1->scene, v2->scene);
	overlay->addOverlay(doshOverlay);
#ifdef TARGET_PC
	overlay->addOverlay(new TownOverlay);
	overlay->addOverlay(new MapOverlay);
	overlay->addOverlay(new Info1Overlay);
	overlay->addOverlay(new Info2Overlay);
	overlay->addOverlay(new Info3Overlay);
	overlay->addOverlay(new Info4Overlay);
	overlay->addOverlay(new SodoruDebugOverlay);
	overlay->addOverlay(editOverlay);
#endif
	v1->initGfx();
	v2->initGfx();
	sys->stopMemTrack(3);
	return true;
}

static inline void recordStats(Stats* previous)
{
	map->updateStats(&gameStats[0]);
	dosh->updateStats(&gameStats[0]);
	gameStats[0].compare(previous);
	for (int i = 49; i > 0; i--) {
		gameStats[i] = gameStats[i - 1];
	}
}

void MainGameMode::procEvent(int event)
{
	switch (event) {
	case GAME_NO_PAUSE:
		canPause = false;
		break;
	case GAME_CREDITS:
#ifdef VERSION_PAL
		sys->getLog(0)->printf("Goto credits\n");
#endif
		gameOptions.gameStarted = 0;
		save = true;
		saveMap = false;
		sndMgr->pause();
		if (!exiting) {
			exiting = true;
		}
		gameOptions.newMap = true;
		state = MODE_CREDITS;
		break;
	case GAME_OVER:
		sndMgr->pause();
		if (!exiting) {
			exiting = true;
			save = false;
			int gameOverDelay = 600;
			fader->colour = gameOverDelay;
			gameOver = true;
		}
		break;
	case GAME_END_DAY:
		save = true;
		endDay = true;
		exiting = true;
		done = true;
		recordStats(&gameStats[1]);
		break;
	case GAME_PAUSE:
		if (canPause) {
			startPause();
		}
		break;
	case GAME_RESUME:
		paused = false;
		niceMap->pause = false;
		niceMap->mode = 0;
		pauseMenu->visible = false;
		break;
	}
}

void MainGameMode::startPause()
{
	niceMap->pause = true;
	niceMap->mode = 1;
	paused = true;
	pauseMenu->num = 0;
	Object* mark = niceMap->mark;
	if (mark) {
		pauseMenu->add("Zoom In", 0, 1);
	}
	pauseMenu->add("Continue", 1, 2);
	bool blocked = objMgr->find(disTypes, 0) || dosh->quakeFrame;
	if (!blocked) {
		pauseMenu->add("Monuments", 5, 3);
		if (gameStats[1].get(STAT_DAY)) {
			pauseMenu->add("Chart", 10, 9);
		}
		pauseMenu->add("Photo album", 6, 5);
		pauseMenu->add("Sodoru", 9, 6);
		pauseMenu->add("Save & Quit", 2, 8);
	}
	pauseMenu->show();
	sndMgr->pause();
}

bool MainGameMode::isDebugMode()
{
	return overlay->current != 0;
}

static void updateScene()
{
	sys->getGfx().update();
	shpMgr.update();
	v1->update();
	v2->update();
}

static int streamPlaying(int index)
{
	return sndMgr->streams[index].state != SndStream::Idle;
}

int MainGameMode::go()
{
	niceMap->numIcons = 0;
	updateScene();
	niceMap->numIcons = 0;
	updateScene();
	niceMap->numIcons = 0;
	updateScene();
	state = 2;
	canPause = true;
	int fastForward = 0;
	bool checkedSave = false;
	int cooldown = 0;
	exiting = false;
	done = false;
	save = false;
	rendering = false;
	endDay = false;
	temporary = false;
	takePhoto = false;
	statsUpdated = false;
	paused = false;
	gameOver = false;
	saveMap = true;
	sys->resetTimer(4);
	fader->set(254);
	fader->off();
	if (pad4 == 6) {
		startPause();
	}

	while (!done) {
		sys->resetTimer(1);
		sys->startTimer(1);
		sys->update();
#ifdef TARGET_PC
		if (doshin_reset_pressed()) {
			paused = false;
			save = false;
			gameStatsLoaded = false;
			state = 1;
			break;
		}
		doshin_state_point(&fastForward, &checkedSave, &cooldown);
#endif
		if (!paused) {
			int extra;
			niceMap->numIcons = extra = 0;
			updateScene();
#ifndef TARGET_PC
			sys->stopTimer(4);
			float elapsed = sys->readTimer(4);
			sys->resetTimer(4);
			sys->startTimer(4);
			if (elapsed > 1.5) {
				extra = 1;
			}
#endif
			if (fastForward) {
				extra = fastForward;
				fastForward = 0;
			}
			debug.enabled = false;
			for (int i = 0; i < extra; i++) {
				sys->updateGame();
				niceMap->numIcons = 0;
				updateScene();
			}
			debug.enabled = true;
		}
		sys->stopTimer(1);
		rendering = true;
		if (exiting) {
			MusyxMgr* audio = sndMgr;
			audio->pause();
			fader->time = 254;
			if (fader->isDone()) {
				done = true;
			}
		} else if (safetyFade) {
			safetyFade--;
			fader->time = 170;
		} else {
			fader->off();
		}
		Gfx& gfx = sys->getGfx();
		if (rendering) {
			sys->resetTimer(0);
			sys->startTimer(0);
			gfx.startDraw();
			shadMgr->genShadows(gfx);
			lodMgr->genLODs(gfx);
			water->genTexture(gfx);
			if (!doshCam->underwater) {
				waterRef->genTexture1(gfx);
			}
			v1->draw();
			if (doshCam->underwater) {
				waterRef->genTexture2(gfx);
			}
			v2->draw();
			if (gameOver) {
#ifdef VERSION_PAL
				niceMap->drawMsg(gfx, 5, 320, 220);
#else
				gfx.useMaterial(&niceMap->msgMat);
				int x = 320 - NiceMap::msgTiles[5].getWidth() / 2;
				niceMap->msgTex->drawTile(gfx, &NiceMap::msgTiles[5], x, 220, 1.0f, 1.0f);
#endif
			}
			sys->stopTimer(0);
			gfx.endDraw();
		}
		if (!overlay->current) {
			fastForward = 0;
		}
		Controller* pad = sys->getController(0);
		if (!overlay->current) {
#ifdef VERSION_PAL
			if (doshCam->currentMode == CAM_FOLLOW && !dosh->slowTime()) {
#else
			if (doshCam->currentMode == CAM_FOLLOW) {
#endif
				if (!paused && canPause) {
					sndMgr->restart();
					if ((pad->buttons & BTN_R) && !(pad->held & BTN_Z) && !cooldown) {
						takePhoto = true;
					}
					if ((pad->buttons & BTN_Z) && !(pad->held & BTN_R)) {
						if (niceMap->pause) {
							niceMap->showMap = true;
						}
						niceMap->showMap ^= true;
						if (!niceMap->showMap) {
							niceMap->pause = false;
						}
						sndMgr->playFX(1, false, 0);
					}
					if ((pad->buttons & BTN_START) && !cooldown) {
						procEvent(GAME_PAUSE);
					}
				} else if (pauseMenu->confirmed && !exiting) {
					endDay = false;
					checkedSave = false;
					switch (pauseMenu->getSelection()) {
					case 0:
						procEvent(GAME_RESUME);
						niceMap->zoom = true;
						niceMap->zooming = true;
						sndMgr->restart();
						if (niceMap->mark) {
							doshCam->setMode(CAM_ZOOM_WAIT, niceMap->mark);
						}
						break;
					case 1:
						procEvent(GAME_RESUME);
						break;
					case 2:
						procEvent(GAME_RESUME);
						save = true;
						exiting = true;
						done = true;
						break;
					case 3:
						procEvent(GAME_END_DAY);
						break;
					case 4:
						procEvent(GAME_RESUME);
						save = false;
						exiting = true;
						done = true;
						break;
					case 5:
						procEvent(GAME_RESUME);
						save = true;
						exiting = true;
						done = true;
						state = 13;
						temporary = true;
						break;
					case 6:
						procEvent(GAME_RESUME);
						save = true;
						exiting = true;
						done = true;
						state = 15;
						temporary = true;
						break;
					case 7:
						procEvent(GAME_RESUME);
						sun->setTimeInSeconds(1800);
						sndMgr->restart();
						break;
					case 8:
						procEvent(GAME_RESUME);
						save = true;
						exiting = true;
						done = true;
						state = 3;
						temporary = true;
						break;
					case 9:
						sodoru->memoActive = true;
						niceMap->pause = false;
						niceMap->mode = 0;
						pauseMenu->visible = false;
						break;
					case 10:
						procEvent(GAME_RESUME);
						save = true;
						exiting = true;
						done = true;
						state = MODE_DAY_CHART;
						temporary = true;
						break;
					}
					if (exiting && save && !temporary) {
						checkedSave = true;
						switch (checkSaveGame(MSG_ASK_QUIT, true)) {
						case 2:
							exiting = false;
							done = false;
							procEvent(GAME_PAUSE);
							break;
						case 1:
							save = false;
							break;
						}
						if (exiting) {
							break;
						}
					}
					if (exiting) {
						pauseMenu->blinkSelection = true;
					}
					pauseMenu->confirmed = false;
				}
			}
		} else if (pad->held & BTN_START) {
			if (pad->held & BTN_Z) {
				fastForward = 200;
			} else {
				fastForward = 50;
			}
		}
		if (sun->night) {
			if (!statsUpdated) {
				recordStats(&gameStats[1]);
			}
			niceMap->showMap = false;
			statsUpdated = true;
			int playing = streamPlaying(1);
			bool finish = !(playing & 0xff);
			if (sun->timeInSeconds() < 1920) {
				finish = false;
			}
			if ((pad->buttons & BTN_A) && statsPage->isDone()) {
				finish = true;
			}
			if (finish) {
				sndMgr->pause();
				save = true;
				endDay = true;
				exiting = true;
			}
		}
		if (rendering) {
			checkScreenGrab();
			if (cooldown) {
				cooldown--;
			}
#ifdef TARGET_PC
			if (takePhoto && !doshin_capture_efb()) {
				takePhoto = false;
				sys->askMsg(11, 0);
			}
#endif
			if (takePhoto) {
				cooldown = 60;
				Photo photo;
				photo.grab(sys->getGfx());
				sys->getController(0)->setRumble(0, 4);
				sys->getGfx().setClearColour(Colour::BLACK);
				if (checkSavePhoto(true) == 0) {
					sys->getGfx().setClearScreen(false, true);
					sndMgr->playFX(136, false, 0);
					sys->showMsg(MSG_SAVING_PHOTO, 1);
					sys->getGfx().setClearScreen(true, true);
					Path path;
					TimeString time;
					time = sys->getTimeStr(0, 0);
					sprintf(path.str, "DSCF%s.JPG", time.str);
					PhotoFileHandler file(path.str, &photo);
					if (!file.create()) {
						sys->askMsg(11, 0);
					}
				}
				takePhoto = false;
				photo.free();
				sys->getGfx().setClearColour(Colour::WHITE);
			}
			gfx.endFrame();
		}
		timerView->times[0] = sys->readTimer(0);
		timerView->times[1] = sys->readTimer(1);
		timerView->times[2] = sys->readTimer(2);
		timerView->times[3] = sys->readTimer(3);
		timerView->names[0] = "DRW";
		timerView->names[1] = "UPD";
		timerView->names[2] = "IDL";
		timerView->names[3] = "GPU";
	}
	sys->getController(0)->setRumble(0, 4);
	if (save && !temporary && !checkedSave) {
		int result;
		do {
			result = checkSaveGame(MSG_ASK_QUIT, true);
			switch (result) {
			case 1:
				save = false;
				clearGameStats();
				break;
			}
		} while (result == 2);
	}
	if (save) {
		objMgr->procEvent(EVT_SAVE);
		if (endDay) {
			objMgr->procEvent(EVT_DAY_END);
			int love = stats->get(STAT_LOVEMON);
			int hate = stats->get(STAT_HATEMON);
			int day = gameStats[0].get(STAT_DAY);
			gameStats[0].reset();
			if (++day > 49) {
				day = 49;
			}
			gameStats[0].set(STAT_DAY, day);
			if ((love | hate) & 0x8000) {
				if (allStatsOR(STAT_LOVEMON) == 0xffff) {
					state = MODE_ENDING_2;
				} else if (allStatsOR(STAT_HATEMON) == 0xffff) {
					state = MODE_ENDING_3;
				} else {
					state = MODE_ENDING_1;
				}
				gameOptions.pad1C = 2;
				saveMap = false;
			} else {
				state = MODE_COMMENTS;
			}
		} else {
			gameStats[0].set(STAT_CURRTIME, sun->timeInSeconds());
		}
		if (temporary) {
			gameFile.saveSection(tmpSaveBuf, tmpSaveSize, 1);
		} else {
			GameOptions options = gameOptions;
			char pad[48];
			bool ok = true;
			gameFile.optionsOnly = true;
			gameFile.loadSection(0);
			gameFile.optionsOnly = false;
			options.gameStarted = gameOptions.gameStarted;
			gameOptions = options;
			if (saveMap) {
				gameOptions.gameStarted++;
				int sec = gameOptions.gameStarted & 1 ? 1 : 2;
				if (!gameFile.saveSection(sec)) {
					ok = false;
				}
				if (ok && !gameFile.saveSection(0)) {
					ok = false;
				}
				if (!ok) {
					gameOptions.gameStarted--;
					sys->askMsg(10, 0);
				}
			} else if (!gameFile.saveSection(0)) {
				sys->askMsg(10, 0);
			}
		}
	} else {
		gameStatsLoaded = false;
	}
	sndMgr->stopAll();
	return state;
}
