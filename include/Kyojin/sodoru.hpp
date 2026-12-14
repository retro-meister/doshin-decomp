#ifndef KYOJIN_SODORU_HPP
#define KYOJIN_SODORU_HPP

#ifdef TARGET_PC
#include "pc_heap.hpp"
#endif

#include "Kyojin/map.hpp"

class Gfx;
class Texture;

class Sodoru {
public:
#ifdef TARGET_PC
	DOSHIN_HEAP_OBJECT
#endif
	struct FileDef {
		bool canPlay(int stat)
		{
			if (count < numMsgs) {
				short lv = level;
				if (lv == 0 || (lv & 0xff) == stat || ((lv & 0x100) && stat >= (lv & 0xff))) {
					if (((flags & 1) && !sun->afterLunch) || ((flags & 2) && sun->afterLunch) || (flags & 3) == 3) {
						return true;
					}
				}
			}
			return false;
		}

		short event;
		short level;
		short flags;
		short duration;
		short numMsgs;
		short msgs[10];
		short count;
	};

	Sodoru();
	static void resetAllEvents();
	void initGfx(Gfx&);
	FileDef* loadMsg(FileDef*, int);
	void drawMemo(Gfx&, int);
	void drawBackground(Gfx&);
	void drawAuto(Gfx&);
	void drawDebug(Gfx&);
	void drawMsg(Gfx&);

	static void trigger(int e) { events[e] = gameTime; }

	static FileDef files[];
	static int events[150];
	static int gameTime;

	int x;
	int y;
	int w;
	int h;
	int msgId;
	int timer;
	int duration;
	bool texLoaded;
	bool sndLoaded;
	Texture* bgTex;
	Texture* msgTex;
	Texture* memoTex;
	FileDef* current;
	FileDef* next;
	int memoId;
	int memoScroll;
	bool memoActive;
	int blinkTimer;
	int mouth;
};

extern Sodoru* sodoru;

#endif
