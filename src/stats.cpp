#include "Kyojin/stats.hpp"
#include "Kyojin/statsoverlay.hpp"

#include <stddef.h>

#include "Kyojin/controller.hpp"
#include "Kyojin/filestream.hpp"
#include "Kyojin/gfx.hpp"
#include "Kyojin/material.hpp"
#include "Kyojin/options.hpp"
#include "Kyojin/stream.hpp"
#include "Kyojin/sys.hpp"
#include "Kyojin/texture.hpp"

static Texture::Tile statTiles[] = {
	{37, 191, 3, 353, 26},
	{38, 371, 3, 491, 26},
	{39, 322, 179, 468, 201},
	{40, 321, 179, 424, 201},
	{41, 512, 3, 673, 26},
	{42, 292, 159, 312, 178},
	{43, 328, 159, 348, 178},
	{44, 364, 159, 383, 178},
	{45, 400, 159, 454, 178},
	{46, 475, 159, 526, 178},
	{47, 544, 159, 564, 178},
	{48, 580, 159, 600, 178},
	{49, 615, 159, 636, 178},
	{50, 78, 179, 95, 198},
	{51, 4, 179, 24, 198},
	{52, 39, 179, 59, 198},
	{53, 115, 179, 137, 198},
	{54, 299, 179, 311, 198},
	{55, 149, 179, 157, 198},
	{56, 164, 179, 177, 198},
	{57, 182, 179, 194, 200},
	{58, 198, 179, 210, 198},
	{59, 214, 179, 227, 200},
	{60, 232, 179, 244, 198},
	{61, 249, 179, 260, 198},
	{62, 265, 179, 278, 198},
	{63, 282, 179, 294, 198},
	{64, 168, 3, 182, 26},
	{65, 2, 3, 11, 26},
	{66, 20, 3, 33, 26},
	{67, 37, 3, 51, 26},
	{68, 56, 3, 70, 26},
	{69, 75, 3, 88, 26},
	{70, 93, 3, 107, 26},
	{71, 112, 3, 125, 26},
	{72, 130, 3, 144, 26},
	{73, 149, 3, 163, 26},
	{1, 3, 28, 41, 48},
	{2, 58, 28, 159, 48},
	{3, 164, 28, 203, 48},
	{4, 219, 28, 293, 48},
	{5, 309, 28, 419, 48},
	{6, 435, 28, 564, 48},
	{8, 1, 49, 130, 70},
	{7, 146, 49, 256, 70},
	{9, 272, 49, 437, 70},
	{10, 451, 49, 581, 70},
	{11, 2, 70, 94, 92},
	{12, 110, 70, 257, 92},
	{14, 273, 70, 382, 92},
	{30, 397, 70, 490, 92},
	{15, 506, 70, 616, 92},
	{16, 1, 91, 165, 113},
	{17, 180, 91, 345, 113},
	{18, 361, 91, 489, 113},
	{19, 504, 91, 633, 113},
	{20, 2, 114, 148, 135},
	{21, 163, 113, 256, 135},
	{22, 272, 113, 455, 135},
	{23, 470, 113, 598, 135},
	{24, 272, 113, 455, 135},
	{25, 2, 135, 164, 158},
	{31, 180, 135, 328, 158},
	{26, 344, 135, 491, 158},
	{27, 148, 158, 276, 178},
	{28, 3, 158, 133, 178},
	{29, 506, 135, 670, 158},
	{0, 0, 0, 0, 0},
};

#ifdef VERSION_PAL
static Texture::Tile statTilesEN[] = {
	{37, 0, 0, 342, 20},
	{39, 0, 0, 342, 20},
	{38, 0, 20, 342, 40},
	{40, 0, 20, 342, 40},
	{54, 167, 600, 183, 620},
	{55, 0, 600, 12, 620},
	{56, 19, 600, 32, 620},
	{57, 37, 600, 51, 620},
	{58, 55, 600, 70, 620},
	{59, 74, 600, 88, 620},
	{60, 93, 600, 107, 620},
	{61, 112, 600, 125, 620},
	{62, 130, 600, 144, 620},
	{63, 149, 600, 163, 620},
	{64, 167, 600, 183, 620},
	{65, 0, 600, 12, 620},
	{66, 19, 600, 32, 620},
	{67, 37, 600, 51, 620},
	{68, 55, 600, 70, 620},
	{69, 74, 600, 88, 620},
	{70, 93, 600, 107, 620},
	{71, 112, 600, 125, 620},
	{72, 130, 600, 144, 620},
	{73, 149, 600, 163, 620},
	{1, 0, 40, 342, 60},
	{2, 0, 60, 342, 80},
	{3, 0, 80, 342, 100},
	{4, 0, 100, 342, 120},
	{5, 0, 120, 342, 140},
	{6, 0, 140, 342, 160},
	{8, 0, 180, 342, 200},
	{7, 0, 160, 342, 180},
	{9, 0, 200, 342, 220},
	{10, 0, 220, 342, 240},
	{11, 0, 240, 342, 260},
	{12, 0, 260, 342, 280},
	{14, 0, 280, 342, 300},
	{30, 0, 300, 342, 320},
	{15, 0, 320, 342, 340},
	{16, 0, 340, 342, 360},
	{17, 0, 360, 342, 380},
	{18, 0, 380, 342, 400},
	{19, 0, 400, 342, 420},
	{20, 0, 420, 342, 440},
	{21, 0, 440, 342, 460},
	{23, 0, 460, 342, 480},
	{25, 0, 480, 342, 500},
	{31, 0, 500, 342, 520},
	{26, 0, 520, 342, 540},
	{29, 0, 540, 342, 560},
	{28, 0, 560, 342, 580},
	{27, 0, 580, 342, 600},
	{0, 0, 0, 0, 0},
};
#endif

static char* statNames[] = {
	"NONE", "HEIGHT", "GROW", "WALK", "HEARTS",
	"SKULLS", "HOLDHUMAN", "HOLDTREE", "STAMPHUMAN", "OPENBOX",
	"BREAKBUILDING", "FALLDOWN", "AVOIDFALLDOWN", "HOLDTOOSMALL", "JUMP",
	"SLEEP", "RAISE", "LOWER", "SLOWSTEPS", "FLY",
	"INWATER", "POPULATION", "POPULATIONINC", "BUILDINGS", "BUILDINGSINC",
	"MONUMENTS", "LANDSIZE", "LANDTOSEA", "SEASIZE", "SEATOLAND",
	"HIPSLIDE", "NEWTREES", "NUMDISASTERS", "CURRTIME", "LOVEMON",
	"HATEMON", "DAY",
};

Stats* Stats::getDay(int day)
{
	int index = gameStats[1].counters[STAT_DAY] - day + 1;
	if (index > 49)
		index = 49;
	if (index < 0)
		index = 0;
	return &gameStats[index];
}

void Stats::calcLoveValues()
{
	heightLove = counters[STAT_HEIGHT] / 4 + (counters[STAT_HEARTS] + counters[STAT_SKULLS]) / 20;
	humanLove = (counters[STAT_HOLDHUMAN] + counters[STAT_STAMPHUMAN]) * 2;
	natureLove = counters[STAT_HOLDTREE] / 5 + counters[STAT_NEWTREES] / 5;
	walkLove = counters[STAT_WALK] / 40;
	actionLove = (counters[STAT_JUMP] + counters[STAT_SLEEP] + counters[STAT_RAISE] + counters[STAT_LOWER] + counters[STAT_SLOWSTEPS] + counters[STAT_INWATER] + counters[STAT_HIPSLIDE]) / 800;
	for (int i = 0; i < 5; ++i) {
		if (*reinterpret_cast<int*>(reinterpret_cast<char*>(this) + offsetof(Stats, heightLove) + i * static_cast<int>(sizeof(int))) > 99)
			*reinterpret_cast<int*>(reinterpret_cast<char*>(this) + offsetof(Stats, heightLove) + i * static_cast<int>(sizeof(int))) = 99;
		if (*reinterpret_cast<int*>(reinterpret_cast<char*>(this) + offsetof(Stats, heightLove) + i * static_cast<int>(sizeof(int))) < 0)
			*reinterpret_cast<int*>(reinterpret_cast<char*>(this) + offsetof(Stats, heightLove) + i * static_cast<int>(sizeof(int))) = 0;
	}
}

void Stats::compare(Stats* previous)
{
	if (previous->counters[STAT_LANDSIZE] != 0) {
		int change = counters[STAT_LANDSIZE] - previous->counters[STAT_LANDSIZE];
		if (change > 0)
			counters[STAT_SEATOLAND] = change;
	}
	if (previous->counters[STAT_SEASIZE] != 0) {
		int change = counters[STAT_SEASIZE] - previous->counters[STAT_SEASIZE];
		if (change > 0)
			counters[STAT_LANDTOSEA] = change;
	}
	if (previous->counters[STAT_POPULATION] != 0) {
		int change = counters[STAT_POPULATION] - previous->counters[STAT_POPULATION];
		if (change > 0)
			counters[STAT_POPULATIONINC] = change;
	}
	if (previous->counters[STAT_BUILDINGS] != 0) {
		int change = counters[STAT_BUILDINGS] - previous->counters[STAT_BUILDINGS];
		if (change > 0)
			counters[STAT_BUILDINGSINC] = change;
	}
}

char* Stats::name(int index)
{
	return statNames[index];
}

void Stats::write(Stream* stream)
{
	stream->writeInt(37);
	for (int i = 0; i < 37; i++)
		stream->writeInt(counters[i]);
}

void Stats::read(Stream* stream)
{
	for (int i = 0; i < 37; i++)
		counters[i] = 0;
	int count = stream->readInt();
	if (count > 37)
		throw CorruptError();
	for (int i = 0; i < count; i++)
		counters[i] = stream->readInt();
}

void Stats::reset()
{
	for (int i = 0; i < 37; i++)
		counters[i] = 0;
}

void Stats::set(int index, int value)
{
	counters[index] = value;
}

void Stats::bitOR(int index, int value)
{
	counters[index] |= value;
}

int Stats::get(int index)
{
	return counters[index];
}

void Stats::add(int index, int value)
{
	counters[index] += value;
}

StatsOverlay::StatsOverlay() : Overlay("Stats")
{
	page = 0;
	frame = 0;
}

void StatsOverlay::initGfx(Gfx& gfx)
{
#ifdef VERSION_PAL
	Path dir;
	dir = gameOptions.getLangDir("/doshin/textures");
	sys->changeDir(dir.str);
	texture = gfx.loadTexture("showstats.tpl");
	if (gameOptions.isJapanese())
		texture->setTiles(statTiles);
	else
		texture->setTiles(statTilesEN);
#else
	texture = gfx.loadTexture("/doshin/textures/showstats.tpl");
	texture->setTiles(statTiles);
#endif
}

void StatsOverlay::startAuto()
{
	if (!frame) {
		frame = 1;
		page = 1;
	}
}

bool StatsOverlay::isDone()
{
	if (frame != 0)
		return page == 0;
	return false;
}

void StatsOverlay::update()
{
	Controller* controller = sys->getController(0);
	if (frame > 60 && frame < 540 && (controller->buttons & BTN_A))
		frame = 540;
	frame++;
	if (frame >= 600) {
		page++;
		frame = 1;
		if (page > 6)
			page = 0;
	}
}

inline void StatsOverlay::drawTitle(Gfx& gfx, int tile, int titleX, int number, int day)
{
	Texture::Tile* art = texture->findTile(tile);
#ifdef VERSION_PAL
	if (art)
		texture->drawTile(gfx, art, titleX, 80, 1.0f, 1.0f);
	texture->drawNum(gfx, 64, number, 450, 84, 1.0f, 1.0f);
	x = 100;
#else
	if (art)
		texture->drawTile(gfx, art, titleX, titleX == 210 ? 80 : 60, 1.0f, 1.0f);
	if (titleX == 210) {
		if (day > 1)
			texture->drawNum(gfx, 64, day, 190, 87, 1.0f, 1.0f);
		texture->drawNum(gfx, 64, number, 400, 87, 1.0f, 1.0f);
	} else {
		if (day > 1)
			texture->drawNum(gfx, 64, day, 230, 67, 1.0f, 1.0f);
		art = texture->findTile(41);
		if (art)
			texture->drawTile(gfx, art, 240, 90, 1.0f, 1.0f);
		texture->drawNum(gfx, 64, number, 420, 94, 1.0f, 1.0f);
	}
	x = 200;
#endif
	y = 140;
}

inline void StatsOverlay::drawRow(Gfx& gfx, int caption, int counter, int unit, int scale)
{
	int unitY;
	int unitX;
	int rowY = y;
	int rowX = x;
	if (Texture::Tile* label = texture->findTile(caption))
		texture->drawTile(gfx, label, rowX, rowY, 1.0f, 1.0f);
	int value = stats->get(counter);
	value /= scale;
#ifdef VERSION_PAL
	texture->drawNum(gfx, 54, value, x + 400, y, 1.0f, 1.0f);
#else
	texture->drawNum(gfx, 54, value, x + 200, y, 1.0f, 1.0f);
#endif
	if (gameOptions.isJapanese()) {
		unitY = y;
		unitX = x + 230;
		if (Texture::Tile* units = texture->findTile(unit))
			texture->drawTile(gfx, units, unitX, unitY, 1.0f, 1.0f);
	}
	y += 35;
}

void StatsOverlay::draw(Gfx& gfx)
{
	if (page != 0) {
		update();
		float fade = 1.0f;
		if (frame < 60)
			fade = frame / 60.0f;
		else if (frame > 540)
			fade = (600.0f - frame) / 60.0f;

		Material backdrop;
		backdrop.type = 2;
		backdrop.colour.set(0, 0, 0, 150.0f * fade);
		gfx.useMaterial(&backdrop);
#ifdef VERSION_PAL
		gfx.drawRectangle(50.0f, 50.0f, 550.0f, 300.0f);
#else
		gfx.drawRectangle(150.0f, 50.0f, 350.0f, 300.0f);
#endif

		Material text;
		text.mode = 3;
		text.type = 2;
		text.colour.set(255, 255, 255, 255.0f * fade);
		text.addTexture(texture);
		gfx.useMaterial(&text);

#ifdef VERSION_PAL
		char padding[8];
#endif
		int day = stats->get(STAT_DAY);
		int actionTitle = day == 1 ? 39 : 37;
		int worldTitle = day == 1 ? 40 : 38;
		switch (page) {
		case 1:
			drawTitle(gfx, actionTitle, 210, 1, day);
			drawRow(gfx, 1, 1, 42);
			drawRow(gfx, 2, 2, 43);
			drawRow(gfx, 3, 3, 44);
			drawRow(gfx, 4, 4, 45);
			drawRow(gfx, 5, 5, 46);
			break;
		case 2:
			drawTitle(gfx, actionTitle, 210, 2, day);
			drawRow(gfx, 6, 6, 47);
			drawRow(gfx, 7, 7, 48);
			drawRow(gfx, 8, 8, 47);
			drawRow(gfx, 9, 9, 49);
			drawRow(gfx, 10, 10, 51);
			break;
		case 3:
			drawTitle(gfx, actionTitle, 210, 3, day);
			drawRow(gfx, 11, 11, 43);
			drawRow(gfx, 12, 12, 43);
			drawRow(gfx, 14, 14, 43);
			drawRow(gfx, 30, 30, 52, 60);
			break;
		case 4:
			drawTitle(gfx, actionTitle, 210, 4, day);
			drawRow(gfx, 15, 15, 52, 60);
			drawRow(gfx, 16, 16, 52, 60);
			drawRow(gfx, 17, 17, 52, 60);
			drawRow(gfx, 18, 18, 52, 60);
			drawRow(gfx, 19, 19, 52, 60);
			drawRow(gfx, 20, 20, 52, 60);
			break;
		case 5:
			drawTitle(gfx, worldTitle, 245, 1, day);
			drawRow(gfx, 21, 21, 47);
			drawRow(gfx, 23, 23, 51);
			drawRow(gfx, 25, 25, 50);
			drawRow(gfx, 31, 31, 48);
			break;
		case 6:
			drawTitle(gfx, worldTitle, 245, 2, day);
			drawRow(gfx, 26, 26, 53);
			drawRow(gfx, 29, 29, 53);
			drawRow(gfx, 28, 28, 53);
			drawRow(gfx, 27, 27, 53);
			break;
		}
	}
}
