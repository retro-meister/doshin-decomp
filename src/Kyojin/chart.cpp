#include <math.h>
#include <stdio.h>
#include "Kyojin/chart.hpp"
#include "Kyojin/camera.hpp"
#include "Kyojin/colour.hpp"
#include "Kyojin/controller.hpp"
#include "Kyojin/gfx.hpp"
#include "Kyojin/material.hpp"
#include "Kyojin/matrix.hpp"
#include "Kyojin/musyxmgr.hpp"
#include "Kyojin/options.hpp"
#include "Kyojin/stats.hpp"
#include "Kyojin/sys.hpp"
#include "Kyojin/texture.hpp"
#include "Kyojin/vector.hpp"

static Texture::Tile chartTiles[] = {
	{ 1, 3, 112, 14, 125 },
	{ 2, 0, 0, 55, 22 },
	{ 3, 0, 22, 55, 42 },
	{ 4, 0, 44, 55, 64 },
	{ 5, 0, 65, 55, 86 },
	{ 6, 0, 87, 55, 108 },
	{ 7, 0, 129, 74, 150 },
	{ 8, 0, 152, 74, 173 },
	{ 10, 165, 174, 179, 193 },
	{ 11, 0, 174, 15, 193 },
	{ 12, 18, 174, 31, 193 },
	{ 13, 36, 174, 50, 193 },
	{ 14, 55, 174, 69, 193 },
	{ 15, 75, 174, 88, 193 },
	{ 16, 92, 174, 106, 193 },
	{ 17, 110, 174, 126, 193 },
	{ 18, 130, 174, 143, 193 },
	{ 19, 148, 174, 162, 193 },
	{ 0, 0, 0, 0, 0 },
};

#ifdef VERSION_PAL
static Texture::Tile chartTilesEN[] = {
	{ 1, 5, 206, 13, 217 },
	{ 2, 0, 0, 139, 39 },
	{ 3, 0, 40, 139, 79 },
	{ 4, 0, 80, 139, 119 },
	{ 5, 0, 120, 139, 159 },
	{ 6, 0, 160, 139, 199 },
	{ 7, 0, 129, 84, 152 },
	{ 8, 82, 129, 125, 152 },
	{ 9, 18, 200, 100, 222 },
	{ 10, 165, 222, 179, 240 },
	{ 11, 0, 222, 15, 240 },
	{ 12, 18, 222, 31, 240 },
	{ 13, 36, 222, 50, 240 },
	{ 14, 55, 222, 69, 240 },
	{ 15, 75, 222, 88, 240 },
	{ 16, 92, 222, 106, 240 },
	{ 17, 110, 222, 126, 240 },
	{ 18, 130, 222, 143, 240 },
	{ 19, 148, 222, 162, 240 },
	{ 0, 0, 0, 0, 0 },
};
#endif

static inline void updateView(Camera& cam)
{
	Vector3 up;
	up.set(0.0f, 1.0f, 0.0f);
	if (cam.pos.x == cam.target.x && cam.pos.z == cam.target.z) {
		cam.target.x += 10.0;
		cam.target.z += 10.0;
	}
	C_MTXLookAt(cam.view.m, &cam.pos, &up, &cam.target);
}

static inline void setCamLookAt(Camera& cam, const Vector3& from, const Vector3& to)
{
	cam.pos = from;
	cam.target = to;
	updateView(cam);
}

static inline void swapCards(ChartGameMode::Card& a, ChartGameMode::Card& b)
{
	ChartGameMode::Card tmp = a;
	a = b;
	b = tmp;
}

bool ChartGameMode::init(int param)
{
	if (BasicGameMode::init(param)) {
		mode = 10;
		getGameStats(false);
		scrollDay = 1;
		curDay = 1;
		maxDay = gameStats[1].get(36);
		int i;
		for (i = 1; i <= 49; i++) {
			gameStats[i].calcLoveValues();
			dayEnabled[i] = 0;
		}
		for (i = 0; i < 4; i++) {
			cards[i].day = 0;
			cards[i].loadedDay = -1;
			cards[i].tex = 0;
		}
		sndMgr->playStereoGroup(14, 0.5f);
		return true;
	}
	return false;
}

void ChartGameMode::initGfx(Gfx& gfx)
{
	cardBgTex = gfx.loadTexture("/doshin/textures/card/cardbg.tpl");
	bgTex = gfx.loadTexture("/doshin/textures/chart/chrtbg.tpl");
#ifdef VERSION_PAL
	Path dir;
	dir = gameOptions.getLangDir("/doshin/textures/chart");
	sys->changeDir(dir.str);
	tileTex = gfx.loadTexture("chrttrp.tpl");
	if (gameOptions.language == 1) {
		tileTex->setTiles(chartTiles);
	} else {
		tileTex->setTiles(chartTilesEN);
	}
	chartManualTex = gfx.loadTexture("chrtmnl.tpl");
	cardManualTex = gfx.loadTexture("crdmnl.tpl");
#else
	tileTex = gfx.loadTexture("/doshin/textures/chart/chrttrp.tpl");
	tileTex->setTiles(chartTiles);
	chartManualTex = gfx.loadTexture("/doshin/textures/chart/chrtmnl.tpl");
	cardManualTex = gfx.loadTexture("/doshin/textures/chart/crdmnl.tpl");
#endif
}

void ChartGameMode::drawGraph(Gfx& gfx, Stats* st, Colour& col)
{
	Point pts[5];
	int i;
	for (i = 0; i < 5; i++) {
		float v = (float)st->getLove(i) / 99.0f;
		v = 5.0f * v;
		if (v < 0.0f) {
			v = 0.0f;
		}
		double a = (2.0 * 3.141592653589793 / 5.0) * i;
		pts[i] = calcPos(150.0f * v, (float)a);
	}
	Material mat;
#ifdef VERSION_PAL
	mat.blend = 0;
#endif
	mat.type = 7;
	mat.flags |= 1;
	gfx.useMaterial(&mat);
	Colour c1 = col;
	Colour c2 = col;
	c1.a = 64;
	c2.a = c1.a;
	for (i = 0; i < 5; i++) {
		int next = (i + 1) % 5;
		gfx.beginPrim(9, 1, 3);
		drawCenter(gfx);
		gfx.primClr(c1);
		gfx.primPos(pts[next].x, pts[next].y, 0.0f);
		gfx.primClr(c2);
		gfx.primPos(pts[i].x, pts[i].y, 0.0f);
		gfx.primClr(c2);
		gfx.endPrim();
	}
}

void ChartGameMode::drawChart(Gfx& gfx)
{
	Material mat;
#ifdef VERSION_PAL
	mat.blend = 0;
#endif
	mat.addTexture(tileTex, 0);
	mat.mode = 3;
	mat.type = 2;
	gfx.useMaterial(&mat);
	drawLabels(gfx);
	ColourRamp ramp;
	ramp.add(Colour::RED);
	ramp.add(Colour::GREEN);
	ramp.add(Colour::BLUE);
	for (int i = 1; i <= 49; i++) {
		Colour c, temp;
		temp = ramp.get((float)i / 49.0f);
		c.r = temp.r;
		c.g = temp.g;
		c.b = temp.b;
		c.a = temp.a;
		if (dayEnabled[i]) {
			drawGraph(gfx, Stats::getDay(i), c);
		}
	}
}

void ChartGameMode::drawDayList(Gfx& gfx)
{
	int x = 440;
	int y = 20;
	Material mat;
#ifdef VERSION_PAL
	mat.blend = 0;
#endif
	mat.addTexture(bgTex, 0);
	mat.mode = 2;
	gfx.useMaterial(&mat);
	gfx.drawRectangle(x, y, bgTex->getWidth(), bgTex->getHeight());
	Material mat2;
#ifdef VERSION_PAL
	mat2.blend = 0;
#endif
	mat2.addTexture(tileTex, 0);
	mat2.mode = 3;
	mat2.type = 2;
	gfx.useMaterial(&mat2);
	y += 15;
	int day = scrollDay;
	for (int i = 0; i < 16; i++) {
		if (day == curDay) {
			gfx.setColour(Colour(255, 255, 255, 255));
		} else {
			gfx.setColour(Colour(255, 255, 255, 150));
		}
		if (dayEnabled[day]) {
			tileTex->drawTile(gfx, 1, 470, y, 1.0f, 1.0f);
		}
#ifdef VERSION_PAL
		if (gameOptions.language == 1) {
#endif
			if (day == 1) {
				tileTex->drawTile(gfx, 7, 530, y, 1.0f, 1.0f);
			} else {
				tileTex->drawNum(gfx, 10, day, 500, y, 1.0f, 1.0f);
				tileTex->drawTile(gfx, 8, 530, y, 1.0f, 1.0f);
			}
#ifdef VERSION_PAL
		} else {
			tileTex->drawTile(gfx, 9, 500, y, 1.0f, 1.0f);
			tileTex->drawNum(gfx, 10, day, 585, y + 2, 1.0f, 1.0f);
		}
#endif
		day++;
		y += 22;
		if (day > maxDay) {
			break;
		}
	}
}

void ChartGameMode::Card::drawBack(Gfx& gfx)
{
	if (!tex->checkLoad()) {
		return;
	}
	int lum = 255.0f * (1.0f - 2.0f * rot);
	Colour c(lum, lum, lum, 255);
	tex->tile = 1;
	Material mat;
	mat.addTexture(tex, 0);
	mat.mode = 3;
	mat.blend = 0;
	mat.colour = c;
	gfx.useMaterial(&mat);
	gfx.drawRectangle(0.0f, 0.0f, 250.0f, 300.0f);
}

void ChartGameMode::Card::drawFront(Gfx& gfx, Texture* tileTex, Texture* bgTex)
{
	int x = 0;
	int y = 0;
	int lum = 255.0f * (2.0f * rot);
	Colour c(lum, lum, lum, 255);
	Material mat;
	mat.addTexture(bgTex, 0);
	mat.mode = 3;
	mat.blend = 0;
	mat.colour = c;
	gfx.useMaterial(&mat);
	gfx.drawRectangle(x, y, 250.0f, 300.0f);
	Material mat2;
	mat2.addTexture(tileTex, 0);
	mat2.mode = 3;
	mat2.type = 9;
	mat2.blend = 0;
	gfx.useMaterial(&mat2);
#ifdef VERSION_PAL
	if (gameOptions.language == 1) {
#endif
		if (day == 1) {
			tileTex->drawTile(gfx, 7, 100, 30, 1.5f, 1.5f);
		} else {
			tileTex->drawNum(gfx, 10, day, 100, 33, 1.5f, 1.5f);
			tileTex->drawTile(gfx, 8, 130, 30, 1.5f, 1.5f);
		}
#ifdef VERSION_PAL
	} else {
		tileTex->drawTile(gfx, 9, 80, 30, 1.5f, 1.5f);
		tileTex->drawNum(gfx, 10, day, 200, 33, 1.5f, 1.5f);
	}
#endif
#ifdef VERSION_PAL
	const float scale = 1.0f;
	const int numberX = 190;
#else
	const float scale = 1.5f;
	const int numberX = 120;
#endif
	tileTex->drawTile(gfx, 2, 20, 85, scale, scale);
	tileTex->drawNum(gfx, 10, Stats::getDay(day)->getLove(0), numberX, 88, 1.5f, 1.5f);
	tileTex->drawTile(gfx, 3, 20, 125, scale, scale);
	tileTex->drawNum(gfx, 10, Stats::getDay(day)->getLove(1), numberX, 128, 1.5f, 1.5f);
	tileTex->drawTile(gfx, 4, 20, 165, scale, scale);
	tileTex->drawNum(gfx, 10, Stats::getDay(day)->getLove(2), numberX, 168, 1.5f, 1.5f);
	tileTex->drawTile(gfx, 5, 20, 205, scale, scale);
	tileTex->drawNum(gfx, 10, Stats::getDay(day)->getLove(3), numberX, 208, 1.5f, 1.5f);
	tileTex->drawTile(gfx, 6, 20, 245, scale, scale);
	tileTex->drawNum(gfx, 10, Stats::getDay(day)->getLove(4), numberX, 248, 1.5f, 1.5f);
}

void ChartGameMode::setRot(Gfx& gfx, float rot)
{
	Camera cam;
	cam.setPersp(60.0f, 1.0f, 20000.0f, 1.5f);
	setCamLookAt(cam, Vector3(0.0f, 0.0f, -600.0f), Vector3(0.0f, 0.0f, 0.0f));
	gfx.setCamera(&cam);
	float angle = 3.141592653589793 + 3.141592653589793 * ((1.0 + cosf((float)(3.141592653589793 * (1.0 - rot)))) / 2.0);
	Matrix mtx;
	mtx.identity();
	mtx.translate(Vector3(0.0f, 150.0f, 0.0f));
	mtx.rotate('y', angle);
	mtx.rotate('z', 3.1415927f);
	gfx.loadMatrix(&mtx, true);
}

static void getChartCardParams(float* camera, double* rotation, float* card)
{
	camera[0] = 60.0f;
	camera[1] = 20000.0f;
	camera[2] = 1.5f;
	camera[3] = -600.0f;
	rotation[0] = 3.141592653589793;
	rotation[1] = 1.0;
	rotation[2] = 0.5;
	card[0] = 150.0f;
	card[1] = 3.1415927f;
	card[2] = 255.0f;
	card[3] = 2.0f;
	card[4] = 250.0f;
	card[5] = 300.0f;
	rotation[3] = 10.0;
	camera[4] = 0.5f;
	camera[5] = -0.5f;
}

void ChartGameMode::draw(Gfx& gfx)
{
#ifdef VERSION_PAL
	chartX = 250;
#else
	chartX = 200;
#endif
	chartY = 200;
	Controller* pad = sys->getController(0);
	int pressed = pad->buttons;
	int repeat = pad->buttons | pad->repeatButtons;
	switch (mode) {
	case 0:
		if (pressed & 0x20) {
			mode = 5;
		}
		if (repeat & 0x8002) {
			curDay++;
		}
		if (repeat & 0x4001) {
			curDay--;
		}
		if (pressed & 0x10) {
			dayEnabled[curDay] ^= 1;
		}
		if (curDay > maxDay) {
			curDay = maxDay;
		}
		if (curDay < 1) {
			curDay = 1;
		}
		if (curDay > scrollDay + 15) {
			scrollDay = curDay - 15;
		}
		if (curDay < scrollDay) {
			scrollDay = curDay;
		}
		drawChart(gfx);
		drawDayList(gfx);
		drawChartManual(gfx);
		break;
	case 5:
		if (curDay > 1) {
			cards[1].load(gfx, curDay - 1);
			if (cards[1].tex && cards[1].tex->checkLoad()) {
				mode = 1;
			}
		} else {
			mode = 1;
		}
		if (pressed & 0x10) {
			mode = 0;
		}
		drawDayList(gfx);
		drawChart(gfx);
		drawChartManual(gfx);
		break;
	case 10:
		cards[1].load(gfx, curDay - 1);
		if (cards[1].tex && cards[1].tex->checkLoad()) {
			mode = 1;
		}
		break;
	case 11:
		cards[0].loadedDay = -1;
		cards[1].loadedDay = -1;
		cards[2].loadedDay = -1;
		cards[3].loadedDay = -1;
		mode = 1;
	case 1:
		cards[0].load(gfx, curDay - 2);
		cards[1].load(gfx, curDay - 1);
		cards[2].load(gfx, curDay);
		cards[3].load(gfx, curDay + 1);
		cards[0].rot = 0.0f;
		cards[1].rot = 0.0f;
		cards[2].rot = 1.0f;
		cards[3].rot = 1.0f;
		drawCardManual(gfx);
		drawCard(gfx, 1);
		drawCard(gfx, 2);
		if (pressed & 0x20) {
			state = 2;
			if (pad4 == MODE_DAY_CHART) {
				state = 6;
			}
		}
		if (pressed & 0x10) {
			mode = 0;
		}
		if ((repeat & 0x2008) && curDay < maxDay) {
			mode = 3;
		}
		if ((repeat & 0x1004) && curDay > 1) {
			mode = 4;
		}
		break;
	case 3:
		drawCardManual(gfx);
		drawCard(gfx, 1);
		drawCard(gfx, 3);
		drawCard(gfx, 2);
		cards[2].rot -= 0.02f;
		if (cards[2].rot < 0.0f) {
			swapCards(cards[0], cards[1]);
			swapCards(cards[1], cards[2]);
			swapCards(cards[2], cards[3]);
			mode = 1;
			curDay++;
		}
		break;
	case 4:
		drawCardManual(gfx);
		drawCard(gfx, 2);
		drawCard(gfx, 0);
		drawCard(gfx, 1);
		cards[1].rot += 0.02f;
		if (cards[1].rot > 1.0f) {
			swapCards(cards[2], cards[3]);
			swapCards(cards[1], cards[2]);
			swapCards(cards[0], cards[1]);
			mode = 1;
			curDay--;
		}
		break;
	}
}
