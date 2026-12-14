#include "Kyojin/sodoru.hpp"

#include "Kyojin/controller.hpp"
#include "Kyojin/gamemode.hpp"
#include "Kyojin/gfx.hpp"
#include "Kyojin/material.hpp"
#include "Kyojin/musyxmgr.hpp"
#include "Kyojin/options.hpp"
#include "Kyojin/stats.hpp"
#include "Kyojin/sys.hpp"
#include "Kyojin/texture.hpp"
#include "Kyojin/txtstream.hpp"

#include <stdio.h>
#include <stdlib.h>

Sodoru::FileDef Sodoru::files[] = {
	{1, 1, 3, 0, 9, {1, 2, 3, 4, 301, 5, 6, 7, 8}},
	{1, 2, 3, 0, 2, {9, 10}},
	{1, 3, 3, 0, 4, {225, 11, 12, 14}},
	{1, 4, 3, 0, 4, {225, 16, 17, 18}},
	{1, 5, 3, 0, 4, {225, 19, 20, 9061}},
	{1, 6, 3, 0, 4, {225, 9050, 9051, 9052}},
	{1, 7, 3, 0, 3, {225, 22, 23}},
	{1, 8, 3, 0, 3, {225, 27, 28}},
	{1, 9, 3, 0, 2, {225, 29}},
	{1, 10, 3, 0, 5, {225, 30, 31, 32, 33}},
	{2, 1, 3, 0, 3, {41, 42, 43}},
	{2, 2, 3, 0, 3, {44, 45, 46}},
	{2, 3, 3, 0, 3, {47, 48, 49}},
	{2, 4, 3, 0, 3, {50, 51, 52}},
	{2, 5, 3, 0, 3, {53, 54, 55}},
	{2, 6, 3, 0, 3, {56, 57, 58}},
	{2, 7, 3, 0, 3, {59, 60, 61}},
	{2, 8, 3, 0, 3, {62, 63, 64}},
	{2, 9, 3, 0, 3, {65, 66, 61}},
	{2, 10, 3, 0, 3, {68, 69, 70}},
	{3, 1, 3, 0, 4, {226, 227, 228, 229}},
	{3, 2, 3, 0, 3, {230, 231, 235}},
	{3, 3, 3, 0, 3, {230, 231, 232}},
	{3, 260, 3, 0, 4, {236, 237, 238, 239}},
	{11, 1, 3, 0, 2, {9001, 9002}},
	{14, 1, 3, 0, 2, {9003, 86}},
	{15, 1, 3, 0, 2, {9004, 9006}},
	{16, 1, 3, 0, 2, {9004, 9007}},
	{17, 1, 3, 0, 2, {9008, 9009}},
	{18, 1, 3, 10, 1, {98}},
	{19, 1, 3, 10, 1, {99}},
	{20, 1, 3, 0, 2, {199, 200}},
	{21, 1, 3, 0, 2, {201, 202}},
	{23, 1, 3, 0, 2, {154, 155}},
	{24, 1, 3, 10, 1, {156}},
	{25, 1, 3, 10, 1, {160}},
	{26, 1, 3, 0, 2, {161, 150}},
	{27, 1, 3, 10, 1, {152}},
	{29, 1, 3, 10, 1, {9010}},
	{32, 1, 3, 10, 1, {9012}},
	{5, 1, 3, 0, 5, {9015, 9016, 9017, 9018, 9019}},
	{33, 1, 3, 10, 1, {9020}},
	{38, 1, 3, 0, 2, {148, 149}},
	{4, 1, 3, 10, 1, {161}},
	{39, 1, 3, 0, 2, {142, 143}},
	{7, 2, 3, 0, 2, {130, 131}},
	{34, 2, 3, 10, 1, {136}},
	{35, 2, 3, 10, 1, {138}},
	{8, 2, 3, 10, 1, {140}},
	{36, 2, 3, 0, 2, {9025, 9026}},
	{37, 2, 3, 0, 3, {9027, 9028, 9029}},
	{9, 2, 3, 0, 2, {71, 144}},
	{38, 2, 3, 0, 2, {148, 149}},
	{4, 2, 3, 10, 1, {161}},
	{39, 2, 3, 0, 2, {142, 143}},
	{40, 2, 3, 0, 2, {102, 9032}},
	{41, 2, 3, 0, 2, {101, 9033}},
	{5, 2, 3, 0, 6, {9015, 9016, 9017, 9022, 9023, 9024}},
	{43, 2, 3, 10, 1, {9036}},
	{44, 2, 3, 0, 2, {121, 122}},
	{52, 2, 3, 0, 3, {9022, 9023, 9024}},
	{17, 2, 3, 0, 3, {9047, 9048, 9049}},
	{95, 2, 3, 10, 1, {327}},
	{32, 2, 3, 10, 1, {9012}},
	{33, 2, 3, 10, 1, {9020}},
	{11, 3, 3, 10, 1, {103}},
	{47, 3, 3, 10, 1, {9041}},
	{48, 3, 3, 10, 1, {9042}},
	{49, 3, 3, 10, 1, {9043}},
	{50, 3, 3, 10, 1, {78}},
	{52, 3, 3, 0, 3, {9044, 9045, 9046}},
	{9, 3, 3, 10, 1, {77}},
	{43, 3, 3, 0, 2, {101, 9033}},
	{42, 3, 3, 0, 2, {9034, 9035}},
	{5, 3, 3, 0, 2, {9053, 9054}},
	{7, 4, 3, 10, 1, {141}},
	{54, 4, 3, 0, 2, {9055, 9056}},
	{55, 4, 3, 0, 2, {9057, 9058}},
	{56, 4, 3, 0, 2, {9059, 9060}},
	{9, 4, 3, 10, 1, {80}},
	{52, 4, 3, 0, 7, {9064, 9065, 9066, 9067, 9068, 9069, 9070}},
	{8, 4, 2, 0, 2, {9039, 9040}},
	{58, 5, 3, 0, 2, {9037, 9038}},
	{52, 5, 3, 0, 7, {9064, 9065, 9066, 9067, 9068, 9069, 9070}},
	{8, 5, 2, 10, 1, {80}},
	{135, 5, 3, 0, 2, {9089, 9090}},
	{141, 5, 3, 0, 2, {9089, 9090}},
	{52, 6, 3, 0, 4, {9071, 9072, 9073, 9074}},
	{59, 6, 3, 0, 2, {9075, 9076}},
	{43, 6, 2, 0, 2, {9082, 9083}},
	{135, 6, 3, 0, 2, {9089, 9090}},
	{141, 6, 3, 0, 2, {9089, 9090}},
	{52, 7, 3, 0, 3, {24, 25, 26}},
	{135, 7, 3, 0, 2, {9089, 9090}},
	{141, 7, 3, 0, 2, {9089, 9090}},
	{43, 7, 2, 0, 2, {9085, 9086}},
	{60, 0, 7, 0, 3, {178, 179, 9084}},
	{61, 0, 7, 0, 3, {181, 182, 183}},
	{62, 0, 7, 0, 2, {184, 185}},
	{63, 0, 7, 0, 3, {186, 187, 188}},
	{64, 0, 7, 0, 3, {189, 190, 191}},
	{65, 0, 7, 10, 1, {9087}},
	{66, 0, 3, 10, 1, {9088}},
	{67, 0, 7, 0, 2, {192, 193}},
	{68, 0, 3, 10, 1, {197}},
	{69, 0, 7, 10, 1, {172}},
	{70, 0, 3, 10, 1, {40}},
	{71, 258, 3, 10, 1, {108}},
	{72, 258, 3, 10, 1, {109}},
	{73, 258, 3, 10, 1, {110}},
	{74, 258, 3, 10, 1, {111}},
	{75, 258, 3, 10, 1, {112}},
	{76, 258, 3, 10, 1, {113}},
	{9, 258, 3, 10, 1, {114}},
	{77, 258, 3, 10, 1, {157}},
	{78, 258, 3, 10, 1, {158}},
	{79, 258, 3, 10, 1, {163}},
	{80, 258, 3, 10, 1, {164}},
	{82, 258, 3, 10, 1, {167}},
	{83, 258, 3, 10, 1, {168}},
	{84, 258, 3, 10, 1, {170}},
	{86, 258, 3, 10, 1, {205}},
	{87, 258, 3, 10, 1, {206}},
	{90, 258, 3, 0, 2, {9080, 9081}},
	{91, 258, 3, 0, 2, {9082, 9083}},
	{92, 258, 3, 0, 2, {9085, 9086}},
	{93, 258, 3, 0, 2, {9089, 9090}},
	{147, 0, 3, 10, 1, {401}},
	{148, 0, 3, 10, 1, {402}},
	{96, 0, 3, 10, 1, {116}},
	{97, 0, 3, 0, 2, {9091, 9092}},
	{98, 0, 3, 10, 1, {249}},
	{99, 0, 3, 10, 1, {250}},
	{100, 0, 3, 10, 1, {251}},
	{101, 0, 3, 10, 1, {252}},
	{102, 0, 3, 10, 1, {253}},
	{103, 0, 3, 10, 1, {254}},
	{104, 0, 3, 10, 1, {255}},
	{105, 0, 3, 10, 1, {257}},
	{106, 0, 3, 10, 1, {258}},
	{107, 0, 3, 10, 1, {259}},
	{108, 0, 3, 10, 1, {260}},
	{109, 0, 3, 10, 1, {261}},
	{110, 0, 3, 10, 1, {262}},
	{125, 0, 3, 10, 1, {305}},
	{126, 0, 3, 10, 1, {307}},
	{127, 0, 3, 10, 1, {308}},
	{128, 0, 3, 10, 1, {308}},
	{129, 0, 3, 10, 1, {336}},
	{133, 0, 3, 10, 1, {302}},
	{134, 0, 3, 10, 1, {303}},
	{135, 0, 3, 10, 1, {320}},
	{136, 0, 3, 10, 1, {321}},
	{137, 0, 3, 10, 1, {304}},
	{138, 0, 3, 10, 1, {322}},
	{139, 0, 3, 10, 1, {330}},
	{140, 0, 3, 10, 1, {331}},
	{141, 0, 3, 10, 1, {332}},
	{142, 0, 3, 10, 1, {333}},
	{143, 0, 3, 10, 1, {334}},
	{144, 0, 3, 10, 1, {335}},
	{145, 0, 3, 10, 1, {315}},
	{146, 0, 3, 10, 1, {345}},
	{94, 258, 2, 10, 2, {326, 313}},
	{149, 0, 3, 10, 2, {318, 319}},
	{0},
};

int Sodoru::events[150];
int Sodoru::gameTime;

Sodoru::Sodoru()
{
	msgId = 0;
	texLoaded = false;
	x = 30;
	y = 340;
	w = 580;
	h = 120;
	blinkTimer = 0;
	mouth = 0;
	memoId = 0;
	memoScroll = 0;
	memoActive = false;
	current = 0;
	next = files;
	timer = 0;
	duration = 0;
}

void Sodoru::resetAllEvents()
{
	gameTime = 1;
	for (int i = 0; i < 150; i++) {
		events[i] = 0;
	}
	for (FileDef* f = files; f->event; f++) {
		f->count = 0;
	}
}

void Sodoru::initGfx(Gfx& g)
{
	sys->changeDir("/doshin/textures/sodoru");
	bgTex = g.loadTexture("sodoru.tpl");
	msgTex = g.createTexture();
	memoTex = g.createTexture();
}

Sodoru::FileDef* Sodoru::loadMsg(FileDef* f, int idx)
{
	texLoaded = false;
	sndLoaded = false;
	if (!msgTex->checkLoad()) {
		return 0;
	}
	msgId = 0;
	if (f) {
		msgId = f->msgs[idx];
		sys->getLog(0)->printf("NA %d Trigger: %04d\n", f->event, msgId);
		if (msgId == 0) {
			sys->getLog(0)->printf("Invalid NA: %d\n", idx);
			return 0;
		}
		char dsp[32];
		char bin[32];
		sprintf(dsp, "%04d.dsp", msgId);
		sprintf(bin, "%04d.bin", msgId);
#ifdef VERSION_PAL
		Path path;
		if (gameOptions.textLanguage == 1) {
			sys->changeDir("/doshin/audio/na");
		} else {
			path = gameOptions.getLangDir("/doshin/audio/na");
			sys->changeDir(path.str);
		}
#else
		sys->changeDir("/doshin/audio/na/");
#endif
		sndLoaded = sndMgr->playStream(0, dsp, bin);
		blinkTimer = 0;
		mouth = 0;
		if (!sndLoaded) {
			sys->getLog(0)->printf("Msg Snd: %04d NG\n", msgId);
		}
#ifdef VERSION_PAL
		path = gameOptions.getLangDir("/doshin/textures/sodoru/na");
		sys->changeDir(path.str);
#else
		sys->changeDir("/doshin/textures/sodoru/na");
#endif
		sprintf(dsp, "%04d.tpl", msgId);
		texLoaded = msgTex->loadASync(dsp);
		if (!texLoaded) {
			sys->getLog(0)->printf("Msg Tex: %04d NG\n", msgId);
		}
		if (texLoaded || sndLoaded) {
			return f;
		}
	}
	return 0;
}

void Sodoru::drawMemo(Gfx& g, int n)
{
	if (memoActive) {
		if (n < 1 || n > 49) {
			paused = false;
			memoActive = false;
		}
		Material back;
		back.colour.set(0, 0, 0, 150);
		back.type = 2;
		g.useMaterial(&back);
		short bx = 75;
		short by = 45;
#ifdef VERSION_PAL
		short bw = 500;
#else
		short bw = 490;
#endif
		short bh = 385;
		g.drawRectangle(bx, by, bw, bh);
		if (n != memoId) {
			memoTex->free();
#ifdef VERSION_PAL
			Path path;
			path = gameOptions.getLangDir("/doshin/textures/sodoru/memo");
			sys->changeDir(path.str);
			Path name;
			sprintf(name.str, "sdrmm%03d.tpl", n);
#else
			Path name;
			sprintf(name.str, "/doshin/textures/sodoru/memo/sdrmm%03d.tpl", n);
#endif
			memoId = n;
			memoTex->loadASync(name.str);
			memoTex->syncLoad();
		}
		Material m;
		m.addTexture(memoTex);
		m.mode = 2;
		m.type = 2;
		g.useMaterial(&m);
		Texture::Tile tile = {1, 0, 0, 0, 0};
		tile.y0 = memoScroll;
#ifdef VERSION_PAL
		tile.x1 = memoTex->getWidth();
#else
		tile.x1 = 480;
#endif
		tile.y1 = memoScroll + 375;
		int pressed = sys->getController(0)->buttons;
		int held = sys->getController(0)->held;
		if (held & (BTN_DOWN | BTN_STICK_DOWN)) {
			if (memoScroll < memoTex->getHeight() - 375) {
				memoScroll++;
			}
		}
		if (held & (BTN_UP | BTN_STICK_UP)) {
			if (memoScroll > 0) {
				memoScroll--;
			}
		}
		if (pressed & BTN_A) {
			currGameMode->procEvent(GAME_RESUME);
			memoActive = false;
		}
		if (pressed & BTN_B) {
			currGameMode->procEvent(GAME_PAUSE);
			memoActive = false;
		}
		memoTex->drawTile(g, &tile, 80, 50, 1.0f, 1.0f);
	}
}

void Sodoru::drawBackground(Gfx& g)
{
	Material back;
	back.colour.set(0, 0, 0, 100);
	back.type = 2;
	g.useMaterial(&back);
	g.drawRectangle(x, y, w, h);
	Material m;
	m.addTexture(bgTex);
	m.mode = 2;
	m.type = 2;
	g.useMaterial(&m);
	Vector2 offset;
	offset.x = x - 10;
	offset.y = y - (128 - h);
	g.drawRectangle(offset.x, offset.y, 128.0f, 128.0f);
	bool talking = sndMgr->streams[0].getVolState();
	if (!talking && blinkTimer > 5) {
		blinkTimer = 5;
	}
	if (blinkTimer != 0) {
		if (--blinkTimer == 0) {
			blinkTimer = (rand() & 7) + 5;
			mouth ^= 1;
			if (!talking) {
				mouth = 0;
			}
		}
	} else if (talking && blinkTimer == 0) {
		mouth = 1;
		blinkTimer = 15;
	}
	bgTex->tile = mouth & 1;
}

inline void Sodoru::drawMsg(Gfx& g)
{
	if (texLoaded && msgTex->checkLoad()) {
		drawBackground(g);
		Material m;
		m.addTexture(msgTex);
		m.mode = 2;
		m.type = 2;
		g.useMaterial(&m);
		float th = msgTex->getHeight();
		float tw = msgTex->getWidth();
		g.drawRectangle(x + 110, y + (64 - msgTex->getHeight() / 2), tw, th);
	}
}

void Sodoru::drawAuto(Gfx& g)
{
	if (paused || sun->night) {
		return;
	}
	if (gameOptions.pad1C != 1) {
		return;
	}
	if (!sun->visible) {
		gameTime++;
	}
	char padAuto[16];
	bool playing = sndMgr->streams[0].state != 0;
	FileDef* f;
	bool vis = sun->visible;
	bool curNight = current ? current->flags & 4 : 0;
	for (int i = 0; i < 4; i++) {
		f = next;
		int* ev = &events[f->event];
		bool night = f->flags & 4;
		if (((timer == 0 && !playing) || (night && !curNight)) && vis == night && *ev && *ev - gameTime < 180
		    && f->canPlay(stats->get(STAT_DAY))) {
			if (night && next != current && playing) {
				sndMgr->stopStream(0, true);
			}
			if (loadMsg(next, next->count)) {
				if (!night || (night && (sndLoaded & texLoaded))) {
					duration = next->duration;
					next->count++;
					if (duration != 0) {
						*ev = 0;
					}
					current = next;
					timer = 1;
				}
#ifdef VERSION_PAL
			} else {
				next->count++;
				timer = 0;
#endif
			}
			break;
		}
		next++;
		if (next->event == 0) {
			next = files;
		}
	}
	if (timer == 0) {
		return;
	}
	if (sndLoaded) {
		if (sndMgr->streams[0].state != 0) {
			timer = 1;
		} else {
			timer = 180;
			sndLoaded = false;
		}
	}
	if (timer < 180) {
#ifdef VERSION_JP
		char name[32];
		sprintf(name, "file: %04d", msgId);
#endif
		drawMsg(g);
		timer++;
	} else {
		current = 0;
		if (timer++ >= duration * 60) {
			timer = 0;
		}
	}
}

void Sodoru::drawDebug(Gfx& g)
{
#ifdef VERSION_PAL
	if (current) {
		Controller* c = sys->getController(0);
		bool changed = false;
		if (c->buttons & BTN_Z) {
			current = files;
			changed = true;
			current->count = 0;
		}
		if (c->buttons & BTN_Y) {
			if (current > files) {
				current--;
				changed = true;
				current->count = 0;
			}
		}
		if (c->buttons & BTN_X) {
			if (current[1].event > 0) {
				current++;
				changed = true;
				current->count = 0;
			}
		}
		if (c->buttons & BTN_A) {
			if (current->count >= current->numMsgs - 1) {
				current->count = 0;
			} else {
				current->count++;
			}
			changed = true;
		}
		if (c->buttons & BTN_B) {
			changed = true;
		}
		if (changed) {
			if (!current) {
				current = files;
			}
			sndMgr->stopStream(0, true);
			loadMsg(current, current->count);
		}
		drawMsg(g);
	}
#else
	if (sys->getController(0)->buttons & BTN_A) {
		if (next->count >= next->numMsgs - 1) {
			next++;
		} else {
			next->count++;
		}
		if (!next->event) {
			next = files;
		}
		current = next;
		loadMsg(current, current->count);
	}
	char name[32];
	sprintf(name, "file: %04d", msgId);
	drawMsg(g);
#endif
}
