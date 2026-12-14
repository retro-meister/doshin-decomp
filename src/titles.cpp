#include "Kyojin/showmsg.hpp"
#include "Kyojin/titles.hpp"

#include "Kyojin/controller.hpp"
#include "Kyojin/gamefilehandler.hpp"
#include "Kyojin/gfx.hpp"
#include "Kyojin/menu.hpp"
#include "Kyojin/musyxmgr.hpp"
#include "Kyojin/stats.hpp"
#include "Kyojin/sys.hpp"

#include <stdio.h>
#include <stdlib.h>

#ifdef VERSION_PAL
static const int titleHeight = 480;
#else
static const int titleHeight = 448;
#endif

Texture::Tile titleTiles[8] = {
	{ 1, 0, 0, 200, 33 },
	{ 2, 0, 35, 150, 68 },
	{ 3, 0, 70, 150, 102 },
	{ 4, 0, 105, 198, 137 },
	{ 5, 0, 140, 227, 173 },
	{ 6, 0, 175, 143, 207 },
	{ 7, 0, 210, 200, 242 },
	{ 0, 0, 0, 0, 0 },
};

#ifdef VERSION_PAL
Texture::Tile titleTilesEN[9] = {
	{ 1, 0, 0, 256, 32 },
	{ 2, 0, 35, 256, 64 },
	{ 3, 0, 64, 256, 96 },
	{ 4, 0, 96, 256, 128 },
	{ 5, 0, 128, 256, 160 },
	{ 6, 0, 160, 256, 192 },
	{ 7, 0, 192, 256, 224 },
	{ 8, 0, 224, 256, 256 },
	{ 0, 0, 0, 0, 0 },
};
#endif

Texture::Tile optionTiles[8] = {
	{ 1, 0, 0, 64, 24 },
	{ 2, 68, 0, 136, 24 },
	{ 3, 0, 25, 36, 46 },
	{ 4, 68, 25, 107, 46 },
	{ 5, 0, 49, 34, 70 },
	{ 6, 68, 49, 135, 70 },
	{ 7, 0, 70, 110, 120 },
	{ 0, 0, 0, 0, 0 },
};

struct OptionPosition {
	int x;
	int y;
};

#ifdef VERSION_PAL
Texture::Tile optionTilesEN[8] = {
	{ 1, 0, 0, 93, 32 },
	{ 2, 103, 0, 171, 32 },
	{ 3, 0, 30, 95, 60 },
	{ 4, 100, 30, 172, 60 },
	{ 5, 0, 62, 106, 94 },
	{ 6, 103, 61, 225, 91 },
	{ 7, 0, 93, 183, 139 },
	{ 0, 0, 0, 0, 0 },
};

OptionPosition optionTilesPos[7] = {
	{ 284, 193 },
	{ 378, 193 },
	{ 284, 256 },
	{ 378, 256 },
	{ 284, 319 },
	{ 378, 319 },
	{ 284, 362 },
};

OptionPosition optionTilesPosEN[7] = {
	{ 236, 122 },
	{ 385, 122 },
	{ 236, 176 },
	{ 375, 176 },
	{ 236, 240 },
	{ 395, 240 },
	{ 236, 365 },
};
#endif

Texture::Tile newmapTiles[5] = {
	{ 1, 0, 0, 216, 44 },
	{ 2, 0, 44, 216, 88 },
	{ 3, 0, 88, 216, 132 },
	{ 4, 0, 132, 216, 176 },
	{ 0, 0, 0, 0, 0 },
};

#ifdef VERSION_PAL
Texture::Tile newmapTilesEN[5] = {
	{ 1, 0, 0, 214, 34 },
	{ 2, 0, 34, 214, 68 },
	{ 3, 0, 68, 214, 102 },
	{ 4, 0, 102, 214, 136 },
	{ 0, 0, 0, 0, 0 },
};

Texture::Tile langselTiles[12] = {
	{ 2, 186, 62, 209, 97 },
	{ 3, 0, 60, 160, 110 },
	{ 4, 0, 110, 176, 150 },
	{ 5, 0, 164, 180, 200 },
	{ 6, 0, 208, 176, 255 },
	{ 7, 0, 258, 164, 296 },
	{ 10, 0, 0, 247, 19 },
	{ 11, 0, 20, 247, 39 },
	{ 12, 0, 40, 247, 59 },
	{ 13, 0, 300, 247, 319 },
	{ 14, 0, 320, 247, 340 },
	{ 0, 0, 0, 0, 0 },
};
#endif

TitleGameMode::TitleGameMode()
{
	backgroundTile.id = 0;
	backgroundTile.x0 = 0;
	backgroundTile.y0 = 0;
	backgroundTile.x1 = 640;
	backgroundTile.y1 = titleHeight;
}

bool TitleGameMode::init(int mode)
{
	if (checkSaveGame(MSG_ASK_CONTINUE, false) == 0) {
		getGameStats(true);
	}
	if (BasicGameMode::init(mode)) {
		frame = 0;
		fade = 0.0f;
		phase = 0;
		scrollStepY = 1;
		scrollStepX = 1;
		if (mode == 2) {
			fade = 1.0f;
			phase = 1;
		} else {
			sndMgr->playStereoGroup(1, 1.0f);
		}
		sndMgr->playStereoGroup(18, 0.5f);
		fader.set(254);
		fader.off();
		return true;
	}
	return false;
}

void TitleGameMode::initGfx(Gfx& gfx)
{
#ifdef VERSION_PAL
	Path dir;
	dir = gameOptions.getLangDir("/doshin/textures");
	sys->changeDir(dir.str);
	menuTexture = gfx.loadTexture("topmenu.tpl");
	if (gameOptions.isJapanese()) {
		menuTexture->setTiles(titleTiles);
	} else {
		menuTexture->setTiles(titleTilesEN);
	}
	copyright = gfx.loadTexture("/doshin/textures/cpyrght.tpl");
	background = gfx.loadTexture("/doshin/textures/tpmnubg01.tpl");
	if (gameOptions.isJapanese()) {
		logo = gfx.loadTexture("/doshin/textures/tpmnulg.tpl");
	} else {
		logo = gfx.loadTexture("/doshin/textures/tpmnulgEU.tpl");
	}
#else
	menuTexture = gfx.loadTexture("/doshin/textures/topmenu.tpl");
	menuTexture->setTiles(titleTiles);
	background = gfx.loadTexture("/doshin/textures/tpmnubg01.tpl");
	copyright = gfx.loadTexture("/doshin/textures/cpyrght.tpl");
	logo = gfx.loadTexture("/doshin/textures/tpmnulg.tpl");
#endif
}

Menu* TitleGameMode::createMenu()
{
	Menu* menu;
#ifdef VERSION_PAL
	if (!gameOptions.isJapanese()) {
		menu = new Menu(370, 210, 256, 220);
	} else
#endif
	{
		menu = new Menu(390, 210, 220, 220);
	}
	menu->texture = menuTexture;
	menu->add("Start Game", 0, 1);
	if (gameOptions.newMap) {
		menu->add("New Map", 1, 2);
	}
	if (gameStats[1].get(STAT_DAY)) {
		menu->add("Show stats", 4, 3);
	}
	if (gameOptions.loveMask | gameOptions.hateMask) {
		menu->add("Monuments", 5, 5);
	}
	menu->add("Photo album", 6, 4);
	if (gameFile.exists()) {
		menu->add("Delete data", 8, 7);
	}
	menu->add("Options", 7, 6);
#ifdef VERSION_PAL
	if (!gameOptions.isJapanese()) {
		menu->add("Language", 10, 8);
	} else {
		menu->add("Language", 10, 0);
	}
#endif
	menu->h = menu->num * 32;
	menu->y = 430 - menu->h;
	return menu;
}

void TitleGameMode::onMenu(int id)
{
	switch (id) {
	case 0: {
		bool noSave = checkSaveGame(0, false) == 0;
		if (noSave) {
			getGameStats(true);
		}
		if (gameOptions.gameStarted) {
			if (noSave) {
				state = 4;
			} else {
				state = MODE_OPENING;
			}
		} else {
			state = MODE_OPENING;
		}
		break;
	}
	case 1:
		state = MODE_NEW_MAP;
		break;
	case 4:
		state = MODE_CHART;
		break;
	case 5:
		state = 12;
		break;
	case 6:
		state = 14;
		break;
	case 7:
		state = MODE_OPTIONS;
		break;
	case 8:
		state = MODE_FORMAT;
		break;
#ifdef VERSION_PAL
	case 10:
		state = MODE_LANGUAGE;
		break;
#endif
	}
}

void TitleGameMode::draw(Gfx& gfx)
{
	frame++;
	switch (phase) {
	case 0:
		if (backgroundTile.x1 >= background->getWidth() || backgroundTile.x0 <= 0
		    || backgroundTile.y1 >= background->getHeight() || backgroundTile.y0 <= 0) {
			scrollStepX = rand() % 4 - 2;
			scrollStepY = rand() % 4 - 1;
			if (backgroundTile.x0 <= 0) {
				scrollStepX = 2;
				backgroundTile.x0 = 0;
			}
			if (backgroundTile.x1 >= background->getWidth()) {
				scrollStepX = -2;
				backgroundTile.x0 = background->getWidth() - 640;
			}
			if (backgroundTile.y0 <= 0) {
				scrollStepY = 2;
				backgroundTile.y0 = 0;
			}
			if (backgroundTile.y1 >= background->getHeight()) {
				scrollStepY = -2;
				backgroundTile.y0 = background->getHeight() - titleHeight;
			}
		}
		backgroundTile.x0 += scrollStepX;
		backgroundTile.y0 += scrollStepY;
		backgroundTile.x1 = backgroundTile.x0 + 640;
		backgroundTile.y1 = backgroundTile.y0 + titleHeight;
		if (frame >= 1800 || sys->getController(0)->buttons) {
			frame = 0;
			phase = 1;
		}
		menu->visible = false;
		break;
	case 1: {
		if (sys->getController(0)->held) {
			frame = 0;
		} else if (frame > 3600) {
			state = 1;
		}
		menu->show();
		if (fade < 1.0f) {
			fade += 0.02;
		}
		if (fade > 1.0f) {
			fade = 1.0f;
		}
		break;
	}
	}

	menu->scale = fade;
#ifdef VERSION_PAL
	char upperPadding[4];
#endif

	Material backgroundMaterial;
	backgroundMaterial.blend = 0;
	backgroundMaterial.addTexture(background);
	backgroundMaterial.mode = 2;
	gfx.useMaterial(&backgroundMaterial);
	background->drawTile(gfx, &backgroundTile, 0, 0, 1.0f, 1.0f);

	Material copyrightMaterial;
	copyrightMaterial.blend = 0;
	copyrightMaterial.addTexture(copyright);
	copyrightMaterial.mode = 2;
#ifdef VERSION_PAL
	copyrightMaterial.type = 6;
#else
	copyrightMaterial.type = 5;
#endif
	gfx.useMaterial(&copyrightMaterial);
	const float copyrightHeight = copyright->getHeight();
	const float copyrightWidth = copyright->getWidth();
	gfx.drawRectangle(15.0f, 390.0f, copyrightWidth, copyrightHeight);

	Material logoMaterial;
	logoMaterial.blend = 0;
	logoMaterial.addTexture(logo);
	logoMaterial.mode = 3;
	logoMaterial.colour.set(255, 255, 255, static_cast<int>(255.0f * fade));
	logoMaterial.type = 2;
	gfx.useMaterial(&logoMaterial);
	const float logoHeight = logo->getHeight();
	const float logoWidth = logo->getWidth();
	gfx.drawRectangle(15.0f, 15.0f, logoWidth, logoHeight);
	char lowerPadding[12];
}

bool StatsGameMode::init(int mode)
{
	if (!BasicGameMode::init(mode)) {
		return false;
	}
	game = 0;
	line = 0;
	return true;
}

Menu* StatsGameMode::createMenu()
{
	Menu* menu = new Menu(500, 300, 0, 0);
	menu->add("Next", 0, 0);
	menu->add("Prev", 1, 0);
	menu->add("Exit", 2, 0);
	return menu;
}

void StatsGameMode::draw(Gfx& gfx)
{
	Stats& stats = gameStats[game];
	Material highlight;
	highlight.type = 12;
	int buttons = sys->getController(0)->buttons;
	buttons |= sys->getController(0)->repeatButtons;
	if (buttons & BTN_STICK_RIGHT) {
		if (line < 37) {
			line++;
		}
	}
	if (buttons & BTN_STICK_LEFT) {
		if (line > 0) {
			line--;
		}
	}
	if (buttons & BTN_X) {
		stats.add(line, 1);
	}
	if (buttons & BTN_Y) {
		stats.add(line, -1);
	}
	if (buttons & BTN_R) {
		stats.add(line, 256);
	}
	if (buttons & BTN_L) {
		stats.add(line, -256);
	}
	char buf[64];
	int y = 20;
	int x = 50;
	for (int i = 0; i < 37; i++) {
		sprintf(buf, "%s: %d", stats.name(i), stats.get(i));
		gfx.useMaterial(gfx.material);
		gfx.drawString(buf, x, y);
		if (i == line) {
			gfx.useMaterial(&highlight);
			gfx.drawRectangle(x, y, 300.0f, 20.0f);
		}
		y += 16;
		if (y > 400) {
			y = 20;
			x += 300;
		}
	}
	gfx.useMaterial(gfx.material);
	sprintf(buf, "Game %d", game);
	gfx.drawString(buf, 500.0f, 270.0f);
}

void StatsGameMode::onMenu(int id)
{
	switch (id) {
	case 0:
		if (game < 49) {
			game++;
		}
		break;
	case 1:
		if (game > 0) {
			game--;
		}
		break;
	case 2:
		state = 6;
		break;
	}
}

void OptionsGameMode::initGfx(Gfx& gfx)
{
#ifdef VERSION_PAL
	Path dir;
	dir = gameOptions.getLangDir("/doshin/textures/options");
	sys->changeDir(dir.str);
	background = gfx.loadTexture("optnbg.tpl");
	items = gfx.loadTexture("optnitm.tpl");
	if (gameOptions.isJapanese()) {
		items->setTiles(optionTiles);
	} else {
		items->setTiles(optionTilesEN);
	}
#else
	background = gfx.loadTexture("/doshin/textures/options/optnbg.tpl");
	items = gfx.loadTexture("/doshin/textures/options/optnitm.tpl");
	items->setTiles(optionTiles);
#endif
	bgMaterial.numTex = 0;
	bgMaterial.addTexture(background);
	bgMaterial.mode = 2;
	onMaterial.numTex = 0;
	onMaterial.addTexture(items);
	onMaterial.mode = 2;
	offMaterial = onMaterial;
	offMaterial.type = 3;
}

static inline bool saveOptions()
{
	sys->showMsg(MSG_SAVING, 1);
	return gameFile.saveSection(0);
}

static inline void applyOptions(GameMode& mode)
{
	gameOptions.configure();
	mode.state = 2;
	if (GameMode::checkSaveGame(0, true) == 0) {
		bool saved = saveOptions();
		if (!saved) {
			sys->askMsg(10, 0);
		}
	}
}

static inline void drawOption(Gfx& gfx, const OptionsGameMode& menu, const OptionPosition* pos,
                              int tile, float scale, float shift)
{
#ifdef VERSION_PAL
	menu.items->drawTile(gfx, tile, pos[tile - 1].x + 32, pos[tile - 1].y - shift, scale, scale);
#else
	int x = (tile & 1) ? 316 : 410;
	menu.items->drawTile(gfx, tile, x, (tile == 7 ? 362 : 193 + (tile - 1) / 2 * 63) - shift, scale, scale);
#endif
}

void OptionsGameMode::draw(Gfx& gfx)
{
	int x = 32;
	gfx.useMaterial(&bgMaterial);
	gfx.drawRectangle(x, 0.0f, background->getWidth(), background->getHeight());

	const OptionPosition* pos;
#ifdef VERSION_PAL
	if (gameOptions.isJapanese()) {
		pos = optionTilesPos;
	} else {
		pos = optionTilesPosEN;
	}
	float scale = selection == 0 ? 1.2 : 1.0;
	float shift = selection == 0 ? 6 : 0;
#else
	pos = 0;
	float scale = selection == 0 ? 1.5 : 1.0;
	float shift = selection == 0 ? 12 : 0;
#endif
	if (options.stereo) {
		gfx.useMaterial(&onMaterial);
	} else {
		gfx.useMaterial(&offMaterial);
	}
	drawOption(gfx, *this, pos, 1, scale, shift);
	if (!options.stereo) {
		gfx.useMaterial(&onMaterial);
	} else {
		gfx.useMaterial(&offMaterial);
	}
	drawOption(gfx, *this, pos, 2, scale, shift);

	scale = selection == 1 ? 1.5 : 1.0;
	shift = selection == 1 ? 12 : 0;
	if (options.rumble) {
		gfx.useMaterial(&onMaterial);
	} else {
		gfx.useMaterial(&offMaterial);
	}
	drawOption(gfx, *this, pos, 3, scale, shift);
	if (!options.rumble) {
		gfx.useMaterial(&onMaterial);
	} else {
		gfx.useMaterial(&offMaterial);
	}
	drawOption(gfx, *this, pos, 4, scale, shift);

	scale = selection == 2 ? 1.5 : 1.0;
	shift = selection == 2 ? 12 : 0;
	if (options.subtitles == 0) {
		gfx.useMaterial(&onMaterial);
	} else {
		gfx.useMaterial(&offMaterial);
	}
	drawOption(gfx, *this, pos, 5, scale, shift);
	if (options.subtitles != 0) {
		gfx.useMaterial(&onMaterial);
	} else {
		gfx.useMaterial(&offMaterial);
	}
	drawOption(gfx, *this, pos, 6, scale, shift);

	scale = selection == 3 ? 1.5 : 1.0;
	shift = selection == 3 ? 12 : 0;
	gfx.useMaterial(&offMaterial);
	drawOption(gfx, *this, pos, 7, scale, shift);

	int buttons = sys->getController(0)->buttons;
	if (buttons & (BTN_DOWN | BTN_STICK_DOWN)) {
		sndMgr->playFX(0, false, 0);
		selection++;
	}
	if (buttons & (BTN_UP | BTN_STICK_UP)) {
		sndMgr->playFX(0, false, 0);
		selection--;
	}
	selection &= 3;
	bool changed = false;
	if ((buttons & (BTN_LEFT | BTN_STICK_LEFT)) || (buttons & (BTN_RIGHT | BTN_STICK_RIGHT))) {
		changed = true;
		sndMgr->playFX(0, false, 0);
	}
	if (buttons & BTN_B) {
		state = 2;
	}
	switch (selection) {
	case 0:
		if (changed) {
			options.stereo ^= true;
		}
		break;
	case 1:
		if (changed) {
			options.rumble ^= true;
		}
		break;
	case 2:
		if (changed) {
			options.subtitles ^= 1;
		}
		break;
	case 3:
		if (buttons & (BTN_A | BTN_START)) {
			sndMgr->playFX(2, false, 0);
			gameOptions = options;
			applyOptions(*this);
		}
		break;
	}
}

bool OptionsGameMode::init(int mode)
{
	if (BasicGameMode::init(mode)) {
		options = gameOptions;
		selection = 0;
		sndMgr->playStereoGroup(16, 0.5f);
		return true;
	}
	return false;
}

bool FormatGameMode::init(int mode)
{
	if (BasicGameMode::init(mode)) {
		sndMgr->playStereoGroup(14, 0.5f);
		return true;
	}
	return false;
}

void FormatGameMode::initGfx(Gfx& gfx)
{
#ifdef VERSION_JP
	background = gfx.loadTexture("/doshin/textures/format/frmtbg.tpl");
#endif
	no = gfx.loadTexture("/doshin/textures/format/no.tpl");
	yes = gfx.loadTexture("/doshin/textures/format/yes.tpl");
	message = gfx.loadTexture("/doshin/textures/format/msg.tpl");
#ifdef VERSION_PAL
	Path dir;
	dir = gameOptions.getLangDir("/doshin/textures/format");
	sys->changeDir(dir.str);
	background = gfx.loadTexture("frmtbg.tpl");
#endif
	selection = 0;
}

void FormatGameMode::draw(Gfx& gfx)
{
	int x = 32;
	Material mat;
	mat.addTexture(background);
	mat.mode = 2;
	gfx.useMaterial(&mat);
	gfx.drawRectangle(x, 0.0f, background->getWidth(), background->getHeight());

	Material highlight;
	highlight.type = 12;
	gfx.useMaterial(&highlight);
	short hx = 192;
	if (selection == 0) {
		gfx.drawRectangle(hx, 210.0f, 256.0f, 31.0f);
	}
	if (selection == 1) {
		gfx.drawRectangle(hx, 297.0f, 256.0f, 31.0f);
	}

	int buttons = sys->getController(0)->buttons;
	if (buttons & (BTN_UP | BTN_STICK_UP)) {
		if (selection != 0) {
			sndMgr->playFX(0, false, 0);
		}
		selection = 0;
	}
	if (buttons & (BTN_DOWN | BTN_STICK_DOWN)) {
		if (selection == 0) {
			sndMgr->playFX(0, false, 0);
		}
		selection = 1;
	}
	if (buttons & BTN_A) {
		if (checkSaveGame(0, false) == 0 && !triedToMakeNewData) {
			sndMgr->playFX(2, false, 0);
			if (sys->askMsg(MSG_ASK_DELETE, 0)) {
				int loveMask = gameOptions.loveMask;
				int hateMask = gameOptions.hateMask;
#ifdef VERSION_PAL
				int language = gameOptions.language;
				int textLanguage = gameOptions.textLanguage;
#endif
				sys->showMsg(MSG_ACCESS_GAME, 1);
				clearGameStats();
				gameOptions.setDefaults();
				if (selection == 0) {
					gameOptions.loveMask = loveMask;
					gameOptions.hateMask = hateMask;
				}
#ifdef VERSION_PAL
				gameOptions.language = language;
				gameOptions.textLanguage = textLanguage;
#endif
				bool saved = gameFile.erase();
				if (saved) {
					saved = gameFile.create();
				}
				if (!saved) {
					sys->askMsg(14, 0);
				}
			}
		}
		state = 2;
	}
	if (buttons & BTN_B) {
		state = 2;
	}
}

void NewMapGameMode::initGfx(Gfx& gfx)
{
#ifdef VERSION_PAL
	Path dir;
	dir = gameOptions.getLangDir("/doshin/textures");
	sys->changeDir(dir.str);
	background = gfx.loadTexture("nwmpbg.tpl");
	items = gfx.loadTexture("nwmpitm.tpl");
	if (gameOptions.isJapanese()) {
		items->setTiles(newmapTiles);
	} else {
		items->setTiles(newmapTilesEN);
	}
#else
	background = gfx.loadTexture("/doshin/textures/nwmpbg.tpl");
	items = gfx.loadTexture("/doshin/textures/nwmpitm.tpl");
	items->setTiles(newmapTiles);
#endif
}

Menu* NewMapGameMode::createMenu()
{
	Menu* menu = new Menu(211, 145, 216, 176);
	menu->texture = items;
	menu->add("Map 1", 1, 1);
	menu->add("Map 2", 2, 2);
	menu->add("Map 3", 3, 3);
	menu->add("Map 4", 4, 4);
	return menu;
}

void NewMapGameMode::draw(Gfx& gfx)
{
	int x = 32;
	Material mat;
	mat.addTexture(background);
	mat.mode = 2;
	gfx.useMaterial(&mat);
	gfx.drawRectangle(x, 0.0f, background->getWidth(), background->getHeight());
	if (sys->getController(0)->buttons & BTN_B) {
		state = 2;
	}
}

void NewMapGameMode::onMenu(int id)
{
	switch (id) {
	case 1:
		state = 7;
		break;
	case 2:
		state = 9;
		break;
	case 3:
		state = 10;
		break;
	case 4:
		state = 11;
		break;
	}
}

#ifdef VERSION_PAL
void LangSelGameMode::initGfx(Gfx& gfx)
{
	Path dir;
	texture = gfx.loadTexture("/doshin/textures/options/ls.tpl");
	texture->setTiles(langselTiles);
	material.numTex = 0;
	material.addTexture(texture);
	material.mode = 2;
}

void LangSelGameMode::draw(Gfx& gfx)
{
	gfx.useMaterial(&material);
	texture->drawTile(gfx, 10, 80, 40, 1.0f, 1.0f);
	texture->drawTile(gfx, 11, 80, 60, 1.0f, 1.0f);
	texture->drawTile(gfx, 12, 80, 80, 1.0f, 1.0f);
	texture->drawTile(gfx, 13, 80, 100, 1.0f, 1.0f);
	texture->drawTile(gfx, 14, 80, 120, 1.0f, 1.0f);
	int y = 150;
	for (int i = 0; i < 5; i++, y += 50) {
		texture->drawTile(gfx, i + 3, 202, y, 1.0f, 1.0f);
		if (selection == i) {
			texture->drawTile(gfx, 2, 165, y, 1.0f, 1.0f);
		}
	}
	int buttons = sys->getController(0)->buttons;
	if (buttons & (BTN_A | BTN_START)) {
		int lang = 2;
		switch (selection) {
		case 0:
			lang = 2;
			break;
		case 1:
			lang = 3;
			break;
		case 2:
			lang = 4;
			break;
		case 3:
			lang = 5;
			break;
		case 4:
			lang = 6;
			break;
		case 5:
			lang = 1;
			break;
		}
		gameOptions.language = lang;
		gameOptions.textLanguage = lang;
		applyOptions(*this);
	}
	if (buttons & (BTN_UP | BTN_STICK_UP)) {
		sndMgr->playFX(0, false, 0);
		selection--;
	}
	if (buttons & (BTN_DOWN | BTN_STICK_DOWN)) {
		sndMgr->playFX(0, false, 0);
		selection++;
	}
	if (selection > 4) {
		selection = 0;
	}
	if (selection < 0) {
		selection = 4;
	}
}

bool LangSelGameMode::init(int mode)
{
	if (BasicGameMode::init(mode)) {
		selection = 0;
		sndMgr->playStereoGroup(16, 0.5f);
		return true;
	}
	return false;
}
#endif
