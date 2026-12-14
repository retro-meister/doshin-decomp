#include "Kyojin/sys.hpp"
#include "Kyojin/gfx.hpp"
#include "Kyojin/material.hpp"
#include "Kyojin/controller.hpp"
#include "Kyojin/options.hpp"

class ErrorMessage {
public:
	Texture* font;

	void show(Gfx&, int, int);
	bool ask(Gfx&, int, int);
	bool drawMsg(Gfx&, int, int);
	void initGfx(Gfx&);
};

extern char* msgListJP[];
extern char* msgListEN[];
extern char* msgListFR[];
extern char* msgListDE[];
extern char* msgListES[];
extern char* msgListIT[];

static int msgIndex[46][2] = {
	{ 3, 1 },
	{ 1, 2 },
	{ 4, 3 },
	{ 50, 4 },
	{ 45, 5 },
	{ 21, 6 },
	{ 2, 7 },
	{ 23, 8 },
	{ 28, 9 },
	{ 37, 10 },
	{ 41, 11 },
	{ 24, 12 },
	{ 9, 13 },
	{ 49, 14 },
	{ 25, 15 },
	{ 48, 16 },
	{ 27, 17 },
	{ 10, 18 },
	{ 47, 19 },
	{ 37, 20 },
	{ 29, 21 },
	{ 22, 22 },
	{ 46, 23 },
	{ 26, 24 },
	{ 32, 25 },
	{ 31, 26 },
	{ 44, 27 },
	{ 30, 28 },
	{ 11, 29 },
	{ 38, 30 },
	{ 14, 31 },
	{ 39, 32 },
	{ 12, 33 },
	{ 13, 34 },
	{ 16, 35 },
	{ 17, 36 },
	{ 18, 37 },
	{ 20, 38 },
	{ 19, 39 },
	{ 42, 40 },
	{ 36, 41 },
	{ 35, 42 },
	{ 33, 43 },
	{ 34, 44 },
	{ 15, 45 },
	{ 0, 0 },
};

struct MsgPos {
	int id;
	int x0;
	int y0;
	int x1;
	int y1;
};

MsgPos msgData[45] = {
	{ 3, 0, 0, 275, 75 },
	{ 1, 0, 450, 275, 500 },
	{ 4, 0, 500, 275, 550 },
	{ 50, 0, 550, 275, 625 },
	{ 45, 0, 775, 275, 850 },
	{ 21, 275, 75, 550, 100 },
	{ 2, 275, 625, 550, 700 },
	{ 23, 275, 100, 550, 150 },
	{ 28, 0, 75, 275, 250 },
	{ 37, 0, 0, 0, 0 },
	{ 41, 275, 200, 550, 225 },
	{ 24, 275, 250, 550, 325 },
	{ 9, 275, 400, 550, 450 },
	{ 49, 275, 500, 550, 575 },
	{ 25, 275, 850, 550, 900 },
	{ 48, 550, 75, 825, 125 },
	{ 27, 550, 200, 825, 275 },
	{ 10, 0, 250, 275, 275 },
	{ 47, 0, 400, 275, 450 },
	{ 37, 0, 275, 275, 400 },
	{ 29, 0, 625, 275, 775 },
	{ 22, 275, 0, 550, 75 },
	{ 46, 275, 150, 550, 200 },
	{ 26, 275, 225, 550, 250 },
	{ 32, 275, 325, 550, 400 },
	{ 31, 275, 450, 550, 475 },
	{ 44, 275, 475, 550, 500 },
	{ 30, 275, 700, 550, 725 },
	{ 11, 275, 725, 550, 750 },
	{ 38, 550, 0, 825, 75 },
	{ 14, 550, 275, 825, 300 },
	{ 39, 550, 300, 825, 375 },
	{ 12, 275, 575, 550, 625 },
	{ 13, 550, 500, 825, 575 },
	{ 33, 620, 800, 675, 825 },
	{ 34, 690, 800, 760, 825 },
	{ 16, 275, 750, 550, 850 },
	{ 17, 550, 125, 825, 200 },
	{ 18, 550, 375, 825, 400 },
	{ 20, 550, 575, 825, 625 },
	{ 19, 550, 400, 825, 500 },
	{ 42, 550, 675, 825, 725 },
	{ 36, 550, 625, 825, 675 },
	{ 35, 550, 725, 825, 775 },
	{ 0, 0, 0, 0, 0 },
};

static inline int findMsg(int id)
{
	for (int* p = msgIndex[0]; p[0] != 0; p += 2) {
		if (p[0] == id) {
			return p[1];
		}
	}
	return 0;
}

void ErrorMessage::initGfx(Gfx&)
{
	font = 0;
}

bool ErrorMessage::drawMsg(Gfx& gfx, int msg, int wait)
{
	Controller* pad = sys->getController(0);
	int sel = 1;
	if (msg > 43) {
		sel = 2;
	}
	int result = 0;
	do {
		for (int i = 0; i < 2; i++) {
		gfx.startDraw();
		gfx.setupDraw2D();

		Material back;
		back.init();
		back.setColour(Colour::BLACK, 100);
		back.type = 2;
		gfx.useMaterial(&back);
		gfx.drawRectangle(50.0f, 100.0f, 550.0f, 200.0f);

		Material text;
		text.init();
		text.mode = 2;
		text.type = 2;
		text.addTexture(font);
		Material normal;
		normal.init();
		Material highlight;
		highlight.init();
		normal = text;
		highlight = text;
		highlight.type = 1;
		highlight.mode = 5;
		gfx.useMaterial(&normal);
		gfx.curFont = &gfx.font;

		int idx = findMsg(msg);
		char** list = msgListEN;
		switch (gameOptions.language) {
		case 1:
			list = msgListJP;
			break;
		case 2:
			list = msgListEN;
			break;
		case 5:
			list = msgListES;
			break;
		case 3:
			list = msgListDE;
			break;
		case 4:
			list = msgListFR;
			break;
		case 6:
			list = msgListIT;
			break;
		}
		gfx.drawString(list[idx], 60.0f, 150.0f);

		if (msg > 40) {
			gfx.useMaterial(sel == 1 ? &highlight : &normal);
			gfx.drawString(list[findMsg(33)], 50.0f, 300.0f);
			gfx.useMaterial(sel == 2 ? &highlight : &normal);
			gfx.drawString(list[findMsg(34)], 200.0f, 300.0f);
		}

		gfx.endDraw();
		if (msg != 16) {
			sys->update();
		} else {
			wait = 0;
		}

		int buttons = pad->buttons;
		if (buttons & 0x1004) {
			sel = 1;
			result = 0;
		}
		if (buttons & 0x2008) {
			sel = 2;
			result = 0;
		}
		if (buttons & 0x10) {
			result = wait + 1;
		}
		if (buttons & 0x20) {
			result = wait + 1;
			sel = 2;
		}
		gfx.endFrame();
		if (wait) {
			result++;
		}
	}
	} while (result <= wait);

	return sel == 1;
}

bool ErrorMessage::ask(Gfx& gfx, int msg, int wait)
{
	return drawMsg(gfx, msg, wait);
}

void ErrorMessage::show(Gfx& gfx, int msg, int wait)
{
	drawMsg(gfx, msg, wait);
}
