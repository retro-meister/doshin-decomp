#ifndef KYOJIN_GAMEMODE_HPP
#define KYOJIN_GAMEMODE_HPP

#include "Kyojin/fader.hpp"

class Gfx;
class Menu;
class Window;

class GameMode {
public:
	GameMode() { safetyFade = 0; }

	virtual void procEvent(int) {}
	virtual bool isDebugMode() { return false; }
	virtual void setSafetyFade() { safetyFade = 60; }

	void initSysObjects();
	void checkScreenGrab();
	static int checkSavePhoto(bool);
	static int checkSaveGame(int, bool);
	static bool triedToMakeNewData;

	int pad4;
	int state;
	int safetyFade;
};

class BasicGameMode : public GameMode {
public:
	virtual bool init(int);
	virtual void initGfx(Gfx&) {}
	virtual Menu* createMenu() { return 0; }
	virtual void onMenu(int) {}
	virtual void draw(Gfx&) {}

	int go();

	Menu* menu;
	Window* window;
	Fader fader;
};

class MainGameMode : public GameMode {
public:
	virtual void procEvent(int);
	virtual bool isDebugMode();

	int go();
	void startPause();
	bool init(int);
	bool initMap(int);
	void initModeObjects();
	void addModeObjects(Node*, Node*);

	class Texture* menuTex;
	Fader* fader;
	bool exiting;
	bool done;
	bool save;
	bool rendering;
	bool endDay;
	bool temporary;
	bool takePhoto;
	bool statsUpdated;
	bool canPause;
	bool gameOver;
	bool saveMap;
};

extern GameMode* currGameMode;
extern bool paused;

#endif
