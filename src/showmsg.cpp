#include "Kyojin/texture.hpp"
#include "Kyojin/sys.hpp"
#include "Kyojin/gfx.hpp"
#include "Kyojin/material.hpp"
#include "Kyojin/controller.hpp"
#include "Kyojin/msgdata.hpp"
#include "Kyojin/options.hpp"

#include "Kyojin/showmsg.hpp"

#ifdef VERSION_PAL
struct MsgIndex {
	int id;
	int index;
};

static MsgIndex msgIndex[46] = {
	{ 3, 1 },
	{ 1, 2 },
	{ 4, 3 },
	{ MSG_ASK_FORMAT_CARD, 4 },
	{ MSG_ASK_FORMAT, 5 },
	{ MSG_FORMATTED, 6 },
	{ 2, 7 },
	{ MSG_NO_SAVE_DATA, 8 },
	{ MSG_NO_SPACE, 9 },
	{ MSG_CARD_FULL, 10 },
	{ MSG_ASK_CREATE_SAVE, 11 },
	{ MSG_CREATING, 12 },
	{ 9, 13 },
	{ MSG_ASK_RECREATE, 14 },
	{ MSG_ERASING_CORRUPT, 15 },
	{ MSG_ASK_CHANGE_CARD, 16 },
	{ MSG_SAVING, 17 },
	{ 10, 18 },
	{ MSG_ASK_QUIT, 19 },
	{ MSG_CARD_FULL, 20 },
	{ MSG_NO_FILE_SLOTS, 21 },
	{ MSG_CREATED, 22 },
	{ MSG_ASK_CONTINUE, 23 },
	{ MSG_FORMATTING, 24 },
	{ MSG_SAVING_PHOTO, 25 },
	{ MSG_NO_PHOTOS, 26 },
	{ MSG_ASK_DELETE, 27 },
	{ MSG_PHOTO_DELETED, 28 },
	{ 11, 29 },
	{ MSG_ACCESS_GAME, 30 },
	{ 14, 31 },
	{ MSG_ACCESS_SAVE, 32 },
	{ 12, 33 },
	{ 13, 34 },
	{ MSG_FATAL_ERROR, 35 },
	{ MSG_DISC_READ_ERROR, 36 },
	{ MSG_COVER_OPEN, 37 },
	{ MSG_INSERT_DISC, 38 },
	{ MSG_WRONG_DISC, 39 },
	{ MSG_ASK_PROGRESSIVE, 40 },
	{ MSG_PROGRESSIVE, 41 },
	{ MSG_INTERLACED, 42 },
	{ MSG_YES, 43 },
	{ MSG_NO, 44 },
	{ 15, 45 },
	{ 0, 0 },
};
#else
#ifdef TARGET_PC
#include "jp_assets.h"
#else
#include "errmsgTex.inc"
#endif
#endif

Texture::Tile msgData[45] = {
	{ 3, 0, 0, 275, 75 },
	{ 1, 0, 450, 275, 500 },
	{ 4, 0, 500, 275, 550 },
	{ MSG_ASK_FORMAT_CARD, 0, 550, 275, 625 },
	{ MSG_ASK_FORMAT, 0, 775, 275, 850 },
	{ MSG_FORMATTED, 275, 75, 550, 100 },
	{ 2, 275, 625, 550, 700 },
	{ MSG_NO_SAVE_DATA, 275, 100, 550, 150 },
	{ MSG_NO_SPACE, 0, 75, 275, 250 },
	{ MSG_CARD_FULL, 0, 0, 0, 0 },
	{ MSG_ASK_CREATE_SAVE, 275, 200, 550, 225 },
	{ MSG_CREATING, 275, 250, 550, 325 },
	{ 9, 275, 400, 550, 450 },
	{ MSG_ASK_RECREATE, 275, 500, 550, 575 },
	{ MSG_ERASING_CORRUPT, 275, 850, 550, 900 },
	{ MSG_ASK_CHANGE_CARD, 550, 75, 825, 125 },
	{ MSG_SAVING, 550, 200, 825, 275 },
	{ 10, 0, 250, 275, 275 },
	{ MSG_ASK_QUIT, 0, 400, 275, 450 },
	{ MSG_CARD_FULL, 0, 275, 275, 400 },
	{ MSG_NO_FILE_SLOTS, 0, 625, 275, 775 },
	{ MSG_CREATED, 275, 0, 550, 75 },
	{ MSG_ASK_CONTINUE, 275, 150, 550, 200 },
	{ MSG_FORMATTING, 275, 225, 550, 250 },
	{ MSG_SAVING_PHOTO, 275, 325, 550, 400 },
	{ MSG_NO_PHOTOS, 275, 450, 550, 475 },
	{ MSG_ASK_DELETE, 275, 475, 550, 500 },
	{ MSG_PHOTO_DELETED, 275, 700, 550, 725 },
	{ 11, 275, 725, 550, 750 },
	{ MSG_ACCESS_GAME, 550, 0, 825, 75 },
	{ 14, 550, 275, 825, 300 },
	{ MSG_ACCESS_SAVE, 550, 300, 825, 375 },
	{ 12, 275, 575, 550, 625 },
	{ 13, 550, 500, 825, 575 },
	{ MSG_YES, 620, 800, 675, 825 },
	{ MSG_NO, 690, 800, 760, 825 },
	{ MSG_FATAL_ERROR, 275, 750, 550, 850 },
	{ MSG_DISC_READ_ERROR, 550, 125, 825, 200 },
	{ MSG_COVER_OPEN, 550, 375, 825, 400 },
	{ MSG_INSERT_DISC, 550, 575, 825, 625 },
	{ MSG_WRONG_DISC, 550, 400, 825, 500 },
	{ MSG_ASK_PROGRESSIVE, 550, 675, 825, 725 },
	{ MSG_PROGRESSIVE, 550, 625, 825, 675 },
	{ MSG_INTERLACED, 550, 725, 825, 775 },
	{ 0, 0, 0, 0, 0 },
};

#ifdef VERSION_PAL
static inline int findMsg(int id)
{
	for (MsgIndex* p = msgIndex; p->id != 0; p++) {
		if (p->id == id) {
			return p->index;
		}
	}
	return 0;
}
#endif

void ErrorMessage::initGfx(Gfx& gfx)
{
#ifdef VERSION_PAL
	font = 0;
#else
	font = gfx.createTexture();
#ifdef TARGET_PC
	font->loadFromRAM(errmsgTex, sizeof(errmsgTex));
#else
	font->loadFromRAM(errmsgTex);
#endif
	font->setTiles(msgData);
#endif
}

bool ErrorMessage::drawMsg(Gfx& gfx, int msg, int wait)
{
#ifdef VERSION_JP
	Texture::Tile* tile = font->findTile(msg);
#endif
	Controller* pad = sys->getController(0);
	int sel = 1;
	if (msg > MSG_ASK_OVERWRITE) {
		sel = 2;
	}
	int result = 0;
	do {
		for (int i = 0; i < 2; i++) {
			gfx.startDraw();
			gfx.setupDraw2D();

#ifdef VERSION_PAL
			Material back;
			back.setColour(Colour::BLACK, 100);
			back.type = 2;
			gfx.useMaterial(&back);
			gfx.drawRectangle(50.0f, 100.0f, 550.0f, 200.0f);

			Material text;
			text.mode = 2;
			text.type = 2;
			text.addTexture(font);
			Material normal;
			Material highlight;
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

			if (msg > MSG_ASK_DISPLAY) {
				gfx.useMaterial(sel == 1 ? &highlight : &normal);
				gfx.drawString(list[findMsg(MSG_YES)], 50.0f, 300.0f);
				gfx.useMaterial(sel == 2 ? &highlight : &normal);
				gfx.drawString(list[findMsg(MSG_NO)], 200.0f, 300.0f);
			}
#else
			if (tile) {
				Material text;
				text.mode = 2;
				text.addTexture(font);
				gfx.useMaterial(&text);
				int x = 320 - tile->getWidth() / 2;
				int y = 224 - tile->getHeight() / 2;
				font->drawTile(gfx, tile, x, y, 1.0f, 1.0f);
				if (msg > MSG_ASK_DISPLAY) {
					y += tile->getHeight() + 20;
					Texture::Tile* yes = font->findTile(MSG_YES);
					Texture::Tile* no = font->findTile(MSG_NO);
					Material back;
					Material highlight;
					highlight.mode = 3;
					highlight.type = 9;
					highlight.addTexture(font);
					gfx.useMaterial(&text);
					font->drawTile(gfx, yes, x, y, 1.0f, 1.0f);
					font->drawTile(gfx, no, x + 100, y, 1.0f, 1.0f);
					gfx.useMaterial(&back);
					if (sel == 1) {
						gfx.drawRectangle(x, y, yes->x1 - yes->x0 + 2, yes->y1 - yes->y0 + 2);
						gfx.useMaterial(&highlight);
						font->drawTile(gfx, yes, x, y, 1.0f, 1.0f);
					}
					if (sel == 2) {
						x += 100;
						gfx.drawRectangle(x, y, no->x1 - no->x0 + 2, no->y1 - no->y0 + 2);
						gfx.useMaterial(&highlight);
						font->drawTile(gfx, no, x, y, 1.0f, 1.0f);
					}
				}
			}
#endif

			gfx.endDraw();
#ifdef VERSION_PAL
			if (msg != MSG_FATAL_ERROR) {
				sys->update();
			} else {
				wait = 0;
			}
#else
			sys->update();
#endif

			int buttons = pad->buttons;
			if (buttons & (BTN_LEFT | BTN_STICK_LEFT)) {
				sel = 1;
				result = 0;
			}
			if (buttons & (BTN_RIGHT | BTN_STICK_RIGHT)) {
				sel = 2;
				result = 0;
			}
			if (buttons & BTN_A) {
				result = wait + 1;
			}
			if (buttons & BTN_B) {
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
