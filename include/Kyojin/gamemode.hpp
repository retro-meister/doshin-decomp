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

	void go();

	Menu* menu;
	Window* window;
	Fader fader;
};

extern GameMode* currGameMode;
extern bool paused;

#endif
