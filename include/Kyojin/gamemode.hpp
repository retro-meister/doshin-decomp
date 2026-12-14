#ifndef KYOJIN_GAMEMODE_HPP
#define KYOJIN_GAMEMODE_HPP

class Gfx;
class Window;

class GameMode {
public:
	virtual void procEvent(int) {}
	virtual bool isDebugMode() { return false; }
	virtual void setSafetyFade() { safetyFade = 60; }

	static int checkSavePhoto(bool);

	int pad4;
	int state;
	int safetyFade;
};

class BasicGameMode : public GameMode {
public:
	virtual bool init(int);
	virtual void initGfx(Gfx&) {}
	virtual void* createMenu() { return 0; }
	virtual void onMenu(int) {}
	virtual void draw(Gfx&) {}

	void go();

	int pad10;
	Window* window;
	int pad18[10];
};

#endif
