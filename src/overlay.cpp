#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "Kyojin/hud.hpp"
#include "Kyojin/cubesys.hpp"
#include "Kyojin/dosh.hpp"
#include "Kyojin/game.hpp"
#include "Kyojin/human.hpp"
#include "Kyojin/lod.hpp"
#include "Kyojin/map.hpp"
#include "Kyojin/menu.hpp"
#include "Kyojin/musyxmgr.hpp"
#include "Kyojin/options.hpp"
#include "Kyojin/shadow.hpp"
#include "Kyojin/sodoru.hpp"
#include "Kyojin/stats.hpp"
#include "Kyojin/statsoverlay.hpp"
#include "Kyojin/town.hpp"
#include "Kyojin/water.hpp"

void TestNode::update()
{
	doshCam->update();
	Node::update();
}

void TestNode::draw(Gfx& gfx)
{
	gfx.setClearColour(Colour(255, 255, 255, 0));
	sky->setFog(gfx, 1.0f);
	gfx.setCamera(doshCam);
	sky->draw(gfx);
	Node::draw(gfx);
}

#ifdef TARGET_PC
SodoruDebugOverlay::SodoruDebugOverlay() : Overlay("Sodoru") {}
TownOverlay::TownOverlay() : Overlay("Town") { disaster = 0; }
MapOverlay::MapOverlay() : Overlay("Map") {}
Info1Overlay::Info1Overlay() : Overlay("Info 1") {}
Info2Overlay::Info2Overlay() : Overlay("Info 2") {}
Info3Overlay::Info3Overlay() : Overlay("Info 3") {}
Info4Overlay::Info4Overlay() : Overlay("Info 4") {}

#endif
void SodoruDebugOverlay::draw(Gfx& gfx)
{
	Overlay::draw(gfx);
	sodoru->drawDebug(gfx);
}

WaterOverlay::WaterOverlay(Camera* cam) : Overlay("Water")
{
	camera = cam;
}

void WaterOverlay::draw(Gfx& gfx)
{
	if (doshCam->outside) {
		Material m;
		m.addTexture(waterRef->tex);
		m.mode = 3;
		gfx.useMaterial(&m);
		Vector3 row(0, 0, 0), p;
		Vector2 tex(0, 0), t;
		static float yang = 0.0f;
		static float xang = 0.0f;
		yang += 0.03;
		xang -= 0.02;
		int count = 16;
		Vector2 cell(640.0f / count, 480.0f / count);
		float step = 1.0f / count;
		float amplitude = 0.2f;
		float y = yang;
		tex.y += step * (amplitude * sinf(yang));
		gfx.beginPrim(5, 3, count * count * 4);
		for (int j = 0; j < count; j++) {
			tex.x = step * (amplitude * sinf(xang));
			p = row;
			t = tex;
			float dy = step * (1.0 - amplitude * sinf(y));
			row.y += cell.y;
			tex.y += dy;
			y += 2.0f;
			float x = xang;
			for (int i = 0; i < count; i++) {
				float dx = step * (1.0 - amplitude * sinf(x));
				gfx.primPos(p.x, p.y, 0);
				gfx.primTex(t.x, t.y);
				gfx.primPos(p.x + cell.x, p.y, 0);
				gfx.primTex(t.x + dx, t.y);
				gfx.primPos(p.x + cell.x, p.y + cell.y, 0);
				gfx.primTex(t.x + dx, t.y + dy);
				gfx.primPos(p.x, p.y + cell.y, 0);
				gfx.primTex(t.x, t.y + dy);
				p.x += cell.x;
				t.x += dx;
				x += 2.0f;
			}
		}
		gfx.endPrim();
	}
}

Texture::Tile NiceMap::msgTiles[] = {
	{ 0, 306, 0, 442, 42 },
	{ 1, 272, 43, 409, 84 },
	{ 2, 0, 0, 305, 42 },
	{ 3, 0, 43, 271, 84 },
	{ 4, 443, 0, 559, 37 },
	{ 5, 410, 43, 557, 69 },
	{ 0, 0, 0, 0, 0 },
};

#ifdef VERSION_PAL
Texture::Tile NiceMap::msgTilesEN[] = {
	{ 0, 0, 64, 395, 96 },
	{ 1, 0, 96, 460, 128 },
	{ 2, 0, 0, 419, 32 },
	{ 3, 0, 32, 448, 64 },
	{ 4, 443, 0, 559, 37 },
	{ 5, 0, 128, 156, 160 },
	{ 0, 0, 0, 0, 0 },
};
#endif

Texture::Tile NiceMap::icoTiles[] = {
	{ 0, 0, 0, 16, 16 },
	{ 1, 16, 0, 32, 16 },
	{ 2, 32, 0, 48, 16 },
	{ 3, 48, 0, 64, 16 },
	{ 4, 64, 0, 80, 16 },
	{ 5, 80, 0, 96, 16 },
	{ 6, 96, 0, 112, 16 },
	{ 0, 0, 0, 0, 0 },
};

NiceMap::NiceMap() : Overlay("Nice Map")
{
	state = 0;
	alpha = targetAlpha = scale = targetScale = 0;
	origin.x = 40;
	origin.y = 40;
	active = false;
	mark = 0;
	center.x = 320;
	center.y = 240;
	target = center;
	fade = 0;
	zoom = false;
	zooming = false;
	pause = false;
	showMap = false;
	numIcons = 0;
	mapTex = 0;
	iconsTex = 0;
	mode = 0;
	message = 4;
	mapTex = sys->getGfx().createTexture(4, 256, 256, 0);
}

void NiceMap::addIcon(int id, Vector3& pos, float angle)
{
	if (numIcons < 32) {
		Icon* icon = &icons[numIcons++];
		icon->id = id;
		icon->pos = pos;
		icon->angle = angle;
	}
}

inline void NiceMap::clearMark()
{
	if (mark) {
		mark->refs--;
		mark = 0;
		pause = false;
	}
}

void NiceMap::setMark(Object* obj, int msg)
{
	if (state == 3 || state == 4) {
		return;
	}
	if (!mark && doshCam->currentMode == CAM_FOLLOW) {
		clearMark();
		markTime = 0;
		mark = obj;
		message = msg;
		obj->refs++;
		pause = true;
		Sodoru::trigger(32);
		sndMgr->playFX(135, false, 0);
	}
}

void NiceMap::initGfx(Gfx& gfx)
{
#ifdef VERSION_PAL
	Path dir;
	dir = gameOptions.getLangDir("/doshin/textures");
	sys->changeDir(dir.str);
	msgTex = gfx.loadTexture("demotex.tpl");
#else
	msgTex = gfx.loadTexture("/doshin/textures/demotex.tpl");
#endif
	msgMat.addTexture(msgTex);
	msgMat.type = 2;
	msgMat.mode = 3;
	msgMat.blend = 0;
	iconsTex = gfx.loadTexture("/doshin/textures/mapicons.tpl");
	iconsMat.addTexture(iconsTex);
	iconsMat.type = 2;
	iconsMat.mode = 3;
	iconsMat.blend = 0;
	mapMat.type = 2;
	mapMat.colour.set(255, 255, 255, 150);
	mapMat.blend = 0;
	frameMat = mapMat;
	mapMat.mode = 3;
	mapMat.addTexture(mapTex);
}

void NiceMap::switched()
{
	active = false;
	alpha = 0;
}

void NiceMap::update() {}

static inline int halfWidth(Texture::Tile& tile)
{
	return tile.getWidth() / 2;
}

#ifdef VERSION_PAL
void NiceMap::drawMsg(Gfx& gfx, int msg, int x, int y)
{
	Texture::Tile* tiles;
	if (gameOptions.isJapanese()) {
		tiles = msgTiles;
	} else {
		tiles = msgTilesEN;
	}
	x -= halfWidth(tiles[message]);
	gfx.useMaterial(&msgMat);
	msgTex->drawTile(gfx, &tiles[msg], x, y, 1, 1);
}
#endif

inline Vector2 NiceMap::mapPos(Vector3& pos)
{
	Vector2 p;
	p.x = scale * ((pos.x - map->origin.x) / map->spacing) + origin.x;
	p.y = scale * ((pos.z - map->origin.z) / map->spacing) + origin.y;
	return p;
}

static inline void setPoint(Vector2& p, float x, float y)
{
	p.x = x;
	p.y = y;
}

inline void NiceMap::centerMark()
{
	setPoint(origin, 320.0f - 128.0f * scale, 240.0f - 128.0f * scale);
	Vector3 p;
	if (mark) {
		p = mark->pos;
		p.scale(-1.0f);
	} else {
		p.x = 0;
		p.y = 0;
		p.z = 0;
	}
	target = mapPos(p);
}

static inline float length2D(Vector2& v)
{
#ifdef TARGET_PC
	return std::sqrt(v.x * v.x + v.y * v.y);
#else
	return std::sqrtf(v.x * v.x + v.y * v.y);
#endif
}

struct IconPosition : Vector3 {
	IconPosition(float x, float y) { set(x, y, 0); }
};

static inline void drawMapIcon(NiceMap& hud, Gfx& gfx, int tile, Vector3& pos, float a)
{
	Vector2 p = hud.mapPos(pos);
	float s = hud.scale;
	if (s < 1.0f) {
		s = 1;
	}
	float off = 8.0f * -s;
	if (a == 0.0f) {
		hud.iconsTex->drawTile(gfx, &NiceMap::icoTiles[tile], p.x + off, p.y + off, s, s);
	} else {
		float x = p.x;
		Matrix m;
		m.identity();
		m.translate(IconPosition(x, p.y));
		m.rotate('z', PI - a);
		gfx.loadMatrix(&m, true);
		hud.iconsTex->drawTile(gfx, &NiceMap::icoTiles[tile], off, off, s, s);
		gfx.loadIdentMatrix();
	}
}

static inline bool isHidden(Object* obj)
{
	return obj->hidden;
}

void NiceMap::draw(Gfx& gfx)
{
	if (mark && !paused) {
		markTime++;
		if ((markTime > 900 || isHidden(mark)) && state != 3 && state != 4) {
			clearMark();
		}
	}
	bool dim = false;
	float speed = 0.04f;
	switch (state) {
	case 0:
		if (pause | showMap) {
			if (mode) {
				center.x = 200;
				center.y = 240;
				state = 1;
			} else {
				state = 2;
			}
		}
		targetAlpha = 0;
		targetScale = 0;
		break;
	case 2:
		if (!(pause | showMap)) {
			state = 0;
		}
		targetAlpha = 0.7f;
		target.x = 80;
		target.y = 80;
		targetScale = 0.5f;
		if (mode) {
			state = 1;
		}
		break;
	case 1:
		targetAlpha = 1;
		target.x = 200;
		target.y = 240;
		targetScale = 1;
		if (!pause) {
			state = 0;
		}
		dim = true;
		if (mark && zoom) {
			state = 3;
		}
		break;
	case 3:
		zoom = false;
		speed *= 2.0f;
		targetScale = 7;
		centerMark();
		if (scale >= 7.0f) {
			state = 4;
		}
		break;
	case 4:
		speed *= 0.5f;
		targetAlpha = 0;
		targetScale = 100;
		centerMark();
		if (alpha == 0.0f) {
			scale = 0;
			center.x = 0;
			center.y = 0;
			state = 0;
			clearMark();
		}
		break;
	}
	frame++;
	if (alpha < targetAlpha) {
		alpha += speed;
	} else if (alpha > targetAlpha) {
		alpha -= speed;
	}
	if (std::fabs(alpha - targetAlpha) <= speed) {
		alpha = targetAlpha;
	}
	if (scale < targetScale) {
		scale += speed;
	} else if (scale > targetScale) {
		scale -= speed;
	}
	if (std::fabs(scale - targetScale) <= speed) {
		scale = targetScale;
	}
	if (dim) {
		if (fade < 1.0f) {
			fade += 0.04;
		} else {
			fade = 1;
		}
	} else {
		if (fade > 0.0f) {
			fade -= 0.04;
		} else {
			fade = 0;
		}
	}
	if (alpha > 0.0f) {
		mapMat.colour.a = (int)(255.0f * alpha);
		Vector2 diff = center;
		diff.x -= target.x;
		diff.y -= target.y;
		float d = length2D(diff);
		if (d >= 16.0f) {
			float factor = 16.0 / d;
			diff.x *= factor;
			diff.y *= factor;
			center.x -= diff.x;
			center.y -= diff.y;
		} else {
			center = target;
		}
		origin.x = center.x - 128.0f * scale;
		origin.y = center.y - 128.0f * scale;
		if (fade > 0.0f) {
			gfx.useMaterial(&frameMat);
			unsigned int a = 150.0f * fade;
			gfx.setColour(Colour(0, 0, 0, a));
			gfx.drawRectangle(0, 0, 640, 480);
		}
		gfx.useMaterial(&mapMat);
		gfx.drawRectangle(origin.x, origin.y, 256.0f * scale, 256.0f * scale);
		gfx.useMaterial(&frameMat);
		gfx.setColour(Colour(255, 255, 255, mapMat.colour.a));
		gfx.drawFrame(origin.x, origin.y, 256.0f * scale, 256.0f * scale);
		iconsMat.colour.a = mapMat.colour.a;
		gfx.useMaterial(&iconsMat);
		for (int i = 0; i < numIcons; i++) {
			Icon& ico = icons[i];
			drawMapIcon(*this, gfx, ico.id, ico.pos, ico.angle);
		}
		if (mark && (frame & 7) < 4) {
			drawMapIcon(*this, gfx, 6, mark->pos, 0.0f);
		}
	}
	if (zooming) {
#ifdef VERSION_PAL
		drawMsg(gfx, message, 320, 20);
#else
		gfx.useMaterial(&msgMat);
		int x = 320 - halfWidth(msgTiles[message]);
		msgTex->drawTile(gfx, &msgTiles[message], x, 20, 1, 1);
#endif
	}
}

DoshinOverlay::DoshinOverlay() : Overlay("Main")
{
	angle = 0;
	clearing = false;
	timer = 0;
	state = 0;
}

inline int DoshIcon::update()
{
	if (time) {
		time--;
		pos.x += velocity.x;
		pos.y += velocity.y;
		if (!time) {
			current = target;
			sndMgr->playFX(current == 1 ? 131 : 133, false, 0);
			if (current == 1) {
				Sodoru::trigger(20);
			}
			if (current == 2) {
				Sodoru::trigger(21);
			}
			Sodoru::trigger(22);
		}
		return 1;
	}
	return 0;
}

void DoshinOverlay::doUpdate()
{
	if (paused) {
		state = 1;
	}
	alpha = 255;
	if (clearing) {
		if (angle > -PI / 2) {
			angle -= 0.01f;
			if (angle < 0.0f) {
				alpha = 255.0 * (1.0 - std::fabs(sinf(angle)));
				if (alpha < 0) {
					alpha = 0;
				}
			}
		} else {
			clearing = false;
			for (int i = 0; i < 21; i++) {
				icons[i].reset(0);
			}
			angle = 0;
		}
	} else if (angle < PI / 2) {
		angle += 0.01f;
	}
	flying = 0;
	for (int i = 0; i < 21; i++) {
		flying += icons[i].update();
	}
	switch (state) {
	case 1:
		if (timer > 0) {
			timer -= 4;
		} else {
			state = 2;
		}
		break;
	case 2:
		if (timer < 600) {
			timer++;
		} else {
			state = 0;
		}
		break;
	}
}

void DoshinOverlay::clearIcons()
{
	clearing = true;
}

void DoshinOverlay::initGfx(Gfx& gfx)
{
	niceMap->initGfx(gfx);
	statsPage->initGfx(gfx);
	sodoru->initGfx(gfx);
}

void DoshinOverlay::draw(Gfx& gfx)
{
	doUpdate();
	waterOverlay->draw(gfx);
	if (state) {
		drawIcons(gfx);
	}
	niceMap->draw(gfx);
	statsPage->draw(gfx);
	if (!paused) {
		sodoru->drawAuto(gfx);
	}
	pauseMenu->draw(gfx);
	sodoru->drawMemo(gfx, gameStats[0].get(STAT_DAY));
}

static void drawIcon(DoshinOverlay&, Gfx&, int, float);

void DoshinOverlay::drawIcons(Gfx& gfx)
{
	int i;
	float radius = std::fabs(sinf(angle));
	Material love, hate;
	love.mode = 3;
	love.blend = 0;
	love.type = 2;
	love.colour.set(255, 255, 255, alpha);
	hate = love;
	love.addTexture(Human::icons[0]);
	hate.addTexture(Human::icons[1]);
	gfx.useMaterial(&love);
	for (i = 0; i < 21; i++) {
		if (icons[i].current == 1) {
			drawIcon(*this, gfx, i, radius);
		}
	}
	gfx.useMaterial(&hate);
	for (i = 0; i < 21; i++) {
		if (icons[i].current == 2) {
			drawIcon(*this, gfx, i, radius);
		}
	}
	if (flying) {
		gfx.useMaterial(&love);
		for (i = 0; i < 21; i++) {
			if (icons[i].time && icons[i].target == 1) {
				icons[i].draw(gfx);
			}
		}
		gfx.useMaterial(&hate);
		for (i = 0; i < 21; i++) {
			if (icons[i].time && icons[i].target == 2) {
				icons[i].draw(gfx);
			}
		}
	}
}

Vector2 DoshinOverlay::getIconPos(int i, float radius, bool giving)
{
	float a = (2.0 * PI / 22.0) * (i + 1);
	Vector2 p;
	p.x = radius * (352.0 * sinf(a)) + 320.0;
	p.y = radius * (264.0 * -cosf(a)) + 240.0;
#ifdef VERSION_PAL
	float margin = 35.0f;
	const float maxX = 610.0f;
	const float maxY = 455.0f;
#else
	float margin = 20.0f;
	const float maxX = 620.0f;
	const float maxY = 460.0f;
#endif
	if (p.x > maxX) {
		p.x = maxX;
	}
	if (p.x < margin) {
		p.x = margin;
	}
	if (p.y > maxY) {
		p.y = maxY;
	}
	if (p.y < margin) {
		p.y = margin;
	}
	if (timer > 500 && !giving) {
		float t = (timer - 500) / 100.0f;
		float start = 0.0f;
		t = t * (0.5f - start) + start;
		p.x += (p.x - 320.0f) * t;
		p.y += (p.y - 240.0f) * t;
	}
	return p;
}

bool DoshinOverlay::canGive(int type)
{
#ifdef VERSION_PAL
	if (clearing) {
		return false;
	}
#endif
	for (int i = 0; i < 21; i++) {
		if (icons[i].target != type) {
			return true;
		}
	}
	return false;
}

void DoshinOverlay::setIcons(int love, int hate)
{
	for (int i = 0; i < 21; i++) {
		icons[i].reset(0);
	}
	for (int i = 0; i < love; i++) {
		icons[i].reset(1);
	}
	for (int i = 0; i < hate; i++) {
		icons[20 - i].reset(2);
	}
	state = 1;
	angle = PI / 2;
}

inline void DoshIcon::give(Vector2& start, int type, float s, Vector2& end)
{
	time = 60 - (rand() & 15);
	pos = start;
	target = type;
	size = s;
	velocity = end;
	velocity.x -= pos.x;
	velocity.y -= pos.y;
	float speed = 1.0f / time;
	velocity.x *= speed;
	velocity.y *= speed;
}

bool DoshinOverlay::giveIcon(Vector2& pos, int type, float size)
{
	state = 1;
	int first = 0;
	int count = sizeof(icons) / sizeof(icons[0]);
	int last = count - 1;
	if (type == 1) {
		for (int i = first; i < count; i++) {
			if (icons[i].target != type) {
				Vector2 p;
				p = getIconPos(i, 1, true);
				icons[i].give(pos, type, size, p);
				return true;
			}
		}
	} else {
		for (int i = last; i >= first; i--) {
			if (icons[i].target != type) {
				Vector2 p;
				p = getIconPos(i, 1, true);
				icons[i].give(pos, type, size, p);
				return true;
			}
		}
	}
	return false;
}

static void drawIcon(DoshinOverlay& hud, Gfx& gfx, int i, float radius)
{
	Vector2 p = hud.getIconPos(i, radius, false);
	gfx.drawRectangle(p.x - 16, p.y - 16, 32, 32);
}

void DoshIcon::draw(Gfx& gfx)
{
	if (size < 32.0f) {
		size += 0.5;
	}
	if (size > 32.0f) {
		size -= 0.5;
	}
	Vector2 p = pos;
	gfx.drawRectangle(p.x - size / 2.0f, p.y - size / 2.0f, size, size);
}

OverlaySwitch::OverlaySwitch()
{
	camera.setOrtho(0, 480, 0, 640);
	num = 0;
	current = 0;
}

void OverlaySwitch::addOverlay(Overlay* o)
{
	if (num < 16) {
		overlays[num++] = o;
	}
}

void OverlaySwitch::initGfx(Gfx& gfx)
{
	for (int i = 0; i < num; i++) {
		overlays[i]->initGfx(gfx);
	}
}

void OverlaySwitch::draw(Gfx& gfx)
{
	bool change = false;
	Controller* pad = sys->getController(0);
	if ((pad->held & BTN_Z) && (pad->buttons & BTN_R)) {
		change = true;
	}
	if (change) {
		current = (current + 1) % num;
		overlays[current]->switched();
	}
	if (num) {
		overlays[current]->update();
	}
	if (num) {
		gfx.setFog(0, 0, Colour::WHITE);
		gfx.setCamera(&camera);
#ifdef VERSION_PAL
		const int height = 480;
#else
		const int height = 448;
#endif
		gfx.setViewport(0, 0, 640, height);
		gfx.setScissor(0, 0, 640, height);
		Matrix m;
		m.identity();
		gfx.loadMatrix(&m, true);
		overlays[current]->draw(gfx);
	}
}

void TownOverlay::draw(Gfx& gfx)
{
	Overlay::draw(gfx);
	Town* town = (Town*)objMgr->findClosest(dosh->pos, 5000.0f, 'Town', 0);
	if (town) {
		Controller* pad = sys->getController(0);
		int x = 20;
		int y = 50;
		if ((pad->buttons & BTN_Y) && disaster > 0) {
			disaster--;
		}
		if ((pad->buttons & BTN_X) && disaster < 6) {
			disaster++;
		}
		if (pad->buttons & BTN_A) {
			town->forceDisaster(disaster);
			disaster = 0;
		}
		char buf[64];
		sprintf(buf, "ID %x\nBuild Type %d\nUpdate %d\nLove %d (%d)", town->id, town->buildType,
		        town->updateTime / 60, town->love, town->loveChange);
		gfx.drawString(buf, x, y);
		y += 4 * ((float*)gfx.curFont)[1];
		sprintf(buf, "Humans %d : R%d, G%d, B%d, Y%d", town->humans, town->population[0], town->population[1],
		        town->population[2], town->population[3]);
		gfx.drawString(buf, x, y);
		y += ((float*)gfx.curFont)[1];
		sprintf(buf, "Fields %d\nStage1 %d/%d\nStage2 %d\nStage3 %d\nStage4 %d\nWalls %d", town->fields,
		        town->stages[0], town->stage1Goal, town->stages[1], town->stages[2], town->stages[3], town->walls);
		gfx.drawString(buf, x, y);
		y += 6 * ((float*)gfx.curFont)[1];
		sprintf(buf, "Trees %d\nFlowers %d\nBirds %d", town->trees, town->flowers, town->birds);
		gfx.drawString(buf, x, y);
		y += 3 * ((float*)gfx.curFont)[1];
		sprintf(buf, "Cattle %d", town->cattle);
		gfx.drawString(buf, x, y);
		y += 2 * ((float*)gfx.curFont)[1];
		sprintf(buf, "Height %d\nLand/Water %d/%d\nMin height %d\nMax height %d", (int)town->pos.y,
		        town->terrain.land, town->terrain.water, (int)town->terrain.minHeight, (int)town->terrain.maxHeight);
		gfx.drawString(buf, x, y);
		x = 300;
		y = 20;
		char* type;
		switch (disaster) {
		case 1: type = "Tornado"; break;
		case 2: type = "Norty"; break;
		case 3: type = "Big Norty"; break;
		case 6: type = "Rain"; break;
		case 5: type = "Fire"; break;
		case 4: type = "Volcano"; break;
		default: type = "None"; break;
		}
		sprintf(buf, "Disaster: %s", type);
		gfx.drawString(buf, x, y);
	}
}

void MapOverlay::draw(Gfx& gfx)
{
	Overlay::draw(gfx);
	map->drawDebug2(gfx);
	debug.draw(gfx, 450, 30);
}

void Info1Overlay::draw(Gfx& gfx)
{
	Overlay::draw(gfx);
	debug.draw(gfx, 20, 120);
	timerView->draw(gfx, 15);
	map->drawDebug1(gfx);
}

void Info2Overlay::draw(Gfx& gfx)
{
	Overlay::draw(gfx);
	timerView->draw(gfx, 15);
	gfx.useMaterial(gfx.material);
	char buf[64];
	int size, free;
	sys->getHeapInfo(1, &size, &free);
	sprintf(buf, "Main Mem: %dk/%dk", free / 1024, size / 1024);
	int y = 60;
	gfx.drawString(buf, 20, y);
	y += 20;
	sprintf(buf, "Shp: %dk Anm: %dk", sys->readMemTrack(1) / 1024, sys->readMemTrack(2) / 1024);
	gfx.drawString(buf, 20, y);
	y += 20;
	sprintf(buf, "Textures: %dk", sys->readMemTrack(4) / 1024);
	gfx.drawString(buf, 20, y);
	y += 20;
	sprintf(buf, "Map: %dk", sys->readMemTrack(5) / 1024);
	gfx.drawString(buf, 20, y);
	y += 20;
	sprintf(buf, "Dosh extras: %dk", sys->readMemTrack(6) / 1024);
	gfx.drawString(buf, 20, y);
	y += 30;
	sys->getHeapInfo(0, &size, &free);
	sprintf(buf, "Sys Mem: %dk/%dk", free / 1024, size / 1024);
	gfx.drawString(buf, 20, y);
	y += 20;
	sprintf(buf, "Game Init: %dk", sys->readMemTrack(3) / 1024);
	gfx.drawString(buf, 20, y);
	y += 30;
	sprintf(buf, "DVD Files: %d", cubeSys.numOpenDVDFiles());
	gfx.drawString(buf, 20, y);
}

void Info3Overlay::draw(Gfx& gfx)
{
	Overlay::draw(gfx);
	int x = 20;
	int y = 40;
	for (int i = 0; i < 16; i++) {
		Shadow* shadow = &shadMgr->shadows[i];
		Material mat;
		mat.addTexture(shadow->tex);
		mat.mode = 2;
		gfx.useMaterial(&mat);
		gfx.drawRectangle(x, y, 64, 64);
		x += 65;
		if (x > 576) {
			x = 20;
			y += 65;
		}
	}
	if (waterRef) {
		Material mat;
		mat.addTexture(waterRef->tex);
		mat.mode = 2;
		gfx.useMaterial(&mat);
		gfx.drawRectangle(20, 200, 128, 128);
	}
	if (water) {
		Material mat;
		mat.addTexture(gfx.waterTex);
		mat.mode = 2;
		gfx.useMaterial(&mat);
		gfx.drawRectangle(160, 200, 128, 128);
	}
}

static inline LOD* getLOD(int i)
{
	return &lodMgr->lods[i];
}

void Info4Overlay::draw(Gfx& gfx)
{
	Overlay::draw(gfx);
	int x = 20;
	int y = 40;
	for (int i = 0; i < 300; i++) {
		LOD* lod = getLOD(i);
		if (lod->used) {
			Material mat;
			mat.addTexture(lod->tex);
			mat.mode = 2;
			gfx.useMaterial(&mat);
			gfx.drawRectangle(x, y, 32, 32);
			if (lod->used) {
				Material used;
				used.colour.set(100, 100, 100, 100);
				gfx.useMaterial(&used);
				gfx.drawRectangle(x, y, 4, 4);
			}
			if (lod->valid) {
				Material valid;
				gfx.useMaterial(&valid);
				gfx.drawRectangle(x, y, 4, 4);
			}
			x += 33;
			if (x > 607) {
				x = 20;
				y += 33;
			}
		}
	}
}

void EditOverlay::draw(Gfx& gfx)
{
	Overlay::draw(gfx);
	gfx.useMaterial(gfx.material);
	int x = 20;
	int y = 100;
	for (int i = 0; i < num; i++) {
		char buf[64];
		if (i == selection) {
			gfx.drawString(">", x - 16, y);
		}
		values[i].toString(buf);
		gfx.drawString(buf, x, y);
		y += 16;
	}
	Controller* pad = sys->getController(0);
	if ((pad->buttons & BTN_UP) && selection > 0) {
		selection--;
	}
	if ((pad->buttons & BTN_DOWN) && selection < num - 1) {
		selection++;
	}
	if (pad->buttons & BTN_LEFT) {
		values[selection].dec();
	}
	if (pad->buttons & BTN_RIGHT) {
		values[selection].inc();
	}
	gfx.drawDebug(0);
}

void Menu::draw(Gfx& gfx)
{
	if (!visible) {
		return;
	}
	if (scale == 1.0) {
		Controller* pad = sys->getController(0);
		if (pad->buttons & (BTN_UP | BTN_STICK_UP)) {
			selection--;
			sndMgr->playFX(0, false, 0);
		}
		if (pad->buttons & (BTN_DOWN | BTN_STICK_DOWN)) {
			selection++;
			sndMgr->playFX(0, false, 0);
		}
		if (pad->buttons & (BTN_A | BTN_START)) {
			confirmed = true;
			sndMgr->playFX(2, false, 0);
		}
	}
	if (selection >= num) {
		selection = 0;
	} else if (selection < 0) {
		selection = num - 1;
	}
	if (w && h) {
		Material bg;
		bg.mode = 17;
		bg.type = 2;
		bg.colour.set(0, 0, 0, 150.0f * scale);
		gfx.useMaterial(&bg);
		gfx.drawRectangle(x - 10, y - 10, w + 20, h + 20);
	}
	Material text, selected, highlight, image, inverted;
	text = *gfx.material;
	text.colour.set(255, 255, 255, 255.0f * scale);
	selected = text;
	selected.colour.set(0, 0, 0, 255.0f * scale);
	highlight.colour.set(255, 255, 255, 255.0f * scale);
	highlight.type = 2;
	if (texture) {
		image.addTexture(texture);
		image.mode = 3;
		int alpha = 255.0f * scale;
		image.colour.set(alpha, alpha, alpha, alpha);
		image.type = 6;
		inverted = image;
		inverted.type = 9;
	}
	bool show = true;
	if (scale != 1.0) {
		show = false;
	}
	if (blinkSelection) {
		show = (sys->frame & 7) <= 3;
	}
	int px = x;
	int py = y;
	for (int i = 0; i < num; i++) {
		if (tiles[i]) {
			if (!texture) {
				sys->getLog(1)->printf("Texture Menu has no texture");
			}
			Texture::Tile* tile = texture->findTile(tiles[i]);
			if (!tile) {
				sys->getLog(1)->printf("Can`t find Menu texture tile:%d ", tiles[i]);
			}
			if (selection == i && show) {
				gfx.useMaterial(&highlight);
				gfx.drawRectangle(px, py, tile->getWidth(), tile->getHeight());
				gfx.useMaterial(&inverted);
			} else {
				gfx.useMaterial(&image);
			}
			texture->drawTile(gfx, tile, px, py, 1, 1);
			py += tile->getHeight();
		} else {
			if (selection == i && show) {
				gfx.useMaterial(&highlight);
				gfx.drawRectangle(px - 1, py - 1, strlen(names[i]) * 16 + 4, 18);
				gfx.useMaterial(&selected);
			} else {
				gfx.useMaterial(&text);
			}
			gfx.drawString(names[i], px, py);
			py += 20;
		}
	}
}

bool Fader::isDone()
{
	if (time == total) {
		if (colour) {
			colour--;
		} else {
			return true;
		}
	}
	return false;
}

void Fader::draw(Gfx& gfx)
{
	if (total < time) {
		total += 4;
	}
	if (total > time) {
		total -= 4;
	}
	if (total > 0) {
		Material m;
		m.type = 2;
		m.colour.set(0, 0, 0, total);
		gfx.useMaterial(&m);
		gfx.drawRectangle(0, 0, 640, 480);
	}
}
