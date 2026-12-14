#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "Kyojin/gfx.hpp"
#include "Kyojin/window.hpp"
#include "Kyojin/light.hpp"
#include "Kyojin/texture.hpp"
#include "Kyojin/shape.hpp"
#include "Kyojin/node.hpp"
#include "Kyojin/sys.hpp"
#include "Kyojin/txtstream.hpp"

Colour Colour::BLACK(0, 0, 0, 255);
Colour Colour::LTGREY(200, 200, 200, 255);
Colour Colour::DKGREY(100, 100, 100, 255);
Colour Colour::WHITE(255, 255, 255, 255);
Colour Colour::RED(255, 0, 0, 255);
Colour Colour::GREEN(0, 255, 0, 255);
Colour Colour::BLUE(0, 0, 255, 255);
Colour Colour::LTBLUE(150, 150, 255, 255);
Colour Colour::DKBLUE(0, 0, 150, 255);
Colour Colour::YELLOW(255, 255, 0, 255);
Colour Colour::ORANGE(255, 100, 0, 255);

Geo::Geo()
{
	primType = 1;
	indices = 0;
	displayList = 0;
	flags = 0;
	vtxBuffer = 0;
	dynamic = false;
}

Gfx::Gfx()
{
	width = 640.0f;
	height = 480.0f;
}

void Window::draw()
{
	if (camera) {
		gfx->setCamera(camera);
	}
	Matrix m;
	PSMTXIdentity(m.m);
	gfx->loadMatrix(&m, true);
	gfx->setViewport(x, y, w, h);
	gfx->setScissor(x, y, w, h);
	if (scene) {
		scene->draw(*gfx);
	}
}

void Window::update()
{
	if (scene) {
		scene->update();
	}
}

void Window::initGfx()
{
	if (scene) {
		scene->initGfx(*gfx);
	}
}

void Texture::drawCenter(Gfx& g, int x, int y)
{
	g.drawRectangle(x - getWidth() / 2, y - getHeight() / 2, getWidth(), getHeight());
}

void Texture::drawTile(Gfx& g, int id, int x, int y, float sx, float sy)
{
	Tile* t = findTile(id);
	if (t) {
		drawTile(g, t, x, y, sx, sy);
	}
}

void Texture::drawTile(Gfx& g, Tile* t, int x, int y, float sx, float sy)
{
	float u0 = (float)t->x0 / getWidth();
	float v0 = (float)t->y0 / getHeight();
	float u1 = (float)t->x1 / getWidth();
	float v1 = (float)t->y1 / getHeight();
	g.setTexPos(u0, v0, u1 - u0, v1 - v0);
	g.drawRectangle(x, y, sx * (t->x1 - t->x0), sy * (t->y1 - t->y0));
	g.setTexPos(0.0f, 0.0f, 1.0f, 1.0f);
}

void Texture::drawNum(Gfx& g, int base, int num, int startX, int y, float sx, float sy)
{
	char* p;
	char buf[32];
	sprintf(buf, "%d", num);
	int x = startX - strlen(buf) * 8;
	p = buf;
	int c;
	while ((c = *p++) != 0) {
		Tile* t = findTile(c - '0' + base);
		if (t) {
			drawTile(g, t, x, y + (18 - t->getHeight()), sx, sy);
		}
		x += sx * t->getWidth();
	}
}

Texture::Tile* Texture::findTile(int id)
{
	if (tiles) {
		for (Tile* t = tiles; t->id != 0; t++) {
			if (t->id == id) {
				return t;
			}
		}
	}
	return 0;
}

void Shape::badShape()
{
	sys->getLog(1)->printf("Dead shape");
}

Light::Light()
{
	PSMTXIdentity(mtx.m);
	colour = Colour::WHITE;
	ambient.set(40, 40, 40, 255);
	unusedScale = 1.0f;
	dir.x = 0.0f;
	dir.y = -1.0f;
	dir.z = 0.0f;
	type = 1;
	nearDist = 1000.0f;
	farDist = 4000.0f;
	flags = 0;
}

void Light::initFireLight(Vector3& p)
{
	type = 2;
	pos = p;
	pos.y += 50.0f;
	nearDist = 200.0f;
	farDist = 1000.0f * ((rand() & 255) / 256.0f) + 2000.0f;
	ColourRamp ramp;
	ramp.add(Colour(150, 0, 0, 255));
	ramp.add(Colour(255, 0, 0, 255));
	colour = ramp.get((rand() & 255) / 256.0f);
}
