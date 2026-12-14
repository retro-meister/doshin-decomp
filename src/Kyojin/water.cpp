#include <math.h>
#include <stdlib.h>
#include <dolphin/gx.h>
#include "Kyojin/water.hpp"
#include "Kyojin/camera.hpp"
#include "Kyojin/dosh.hpp"
#include "Kyojin/gfx.hpp"
#include "Kyojin/map.hpp"
#include "Kyojin/material.hpp"
#include "Kyojin/matrix.hpp"

static inline void drawWall(Gfx& gfx, float y, float h, float x1, float z1, float x0, float z0)
{
	gfx.beginPrim(5, 3, 4);
	gfx.primPos(x0, y, z0);
	gfx.primTex(50.0f, 0.0f);
	gfx.primPos(x0, y + h, z0);
	gfx.primTex(50.0f, 1.0f);
	gfx.primPos(x1, y + h, z1);
	gfx.primTex(0.0f, 1.0f);
	gfx.primPos(x1, y, z1);
	gfx.primTex(0.0f, 0.0f);
	gfx.endPrim();
}

void Water::initGfx(Gfx& gfx)
{
	phase = 0.0f;
}

void Water::update()
{
	height = 30.0f * sinf(phase);
	phase += 0.005f;
}

void Water::draw(Gfx& gfx)
{
	Material mat;
	mat.init();
	if (!doshCam->underwater) {
		mat.addTexture(gfx.waterTex, 0);
		mat.addTexture(waterRef->tex, 5);
		mat.addTexture(waterRef->tex, 6);
		mat.addTexture(gfx.waterTex, 0);
		mat.mode = 23;
		int spec = 0;
		float t = sun->timeInSeconds();
		if (t <= 240.0f) {
			spec = 255.0f - 255.0f * (t / 240.0f);
		}
		mat.specular.set(spec, spec, spec, spec);
	} else {
		mat.addTexture(gfx.waterTex, 0);
		mat.mode = 3;
	}
	mat.type = 2;
	mat.blend = 6;
	mat.flags = 0;
	Matrix* view = gfx.getViewMtx();
	alphaF = 1.0f - std::fabs(view->m[2][1]);
	alpha = 255.0f * alphaF;
	if (alpha < 50) {
		alpha = 50;
	}
	if (alpha > 200) {
		alpha = 200;
	}
	mat.colour.set(255, 255, 255, alpha);

	Matrix mtx;
	mtx.identity();
	gfx.loadMatrix(&mtx, true);

	if (doshCam->mode == -1) {
		Material wallMat;
		wallMat.init();
		wallMat.addTexture(map->skirtTex, 0);
		wallMat.mode = 3;
		wallMat.colour.set(100, 100, 0, 255);
		wallMat.colour *= sun->light.colour;
		gfx.useMaterial(&wallMat);
		int top = -map->wallTop * 0.5f + 5.0f;
		int depth = -6000;
		drawWall(gfx, top, depth, map->min.x + 1.0f, map->min.z, map->min.x + 1.0f, map->max.z);
		drawWall(gfx, top, depth, map->min.x, map->max.z - 1.0f, map->max.x, map->max.z - 1.0f);
		drawWall(gfx, top, depth, map->max.x - 1.0f, map->max.z, map->max.x - 1.0f, map->min.z);
		drawWall(gfx, top, depth, map->max.x, map->min.z + 1.0f, map->min.x, map->min.z + 1.0f);
	}

	if (doshCam->mode == -1 || doshCam->outside) {
		Material skirtMat;
		skirtMat.init();
		skirtMat.blend = 6;
		skirtMat.flags = 0;
		skirtMat.addTexture(gfx.waterTex, 3);
		skirtMat.type = 2;
		skirtMat.mode = 4;
		skirtMat.setColour(sky->fogColour, 100);
		gfx.useMaterial(&skirtMat);
		gfx.setCullMode(0);
		int depth = -6000;
		drawWall(gfx, height, depth, map->min.x, map->min.z, map->min.x, map->max.z);
		drawWall(gfx, height, depth, map->min.x, map->max.z, map->max.x, map->max.z);
		drawWall(gfx, height, depth, map->max.x, map->max.z, map->max.x, map->min.z);
		drawWall(gfx, height, depth, map->max.x, map->min.z, map->min.x, map->min.z);
		gfx.setCullMode(2);
	}

	gfx.useMaterial(&mat);
	mtx.identity();
	mtx.translate(Vector3(0.0f, height, 0.0f));
	gfx.loadMatrix(&mtx, true);
	gfx.loadReflectMatrix(&mtx);
	gfx.setCullMode(0);
	sky->setFog(gfx, 0.5f);
	gfx.beginPrim(5, 3, 4);
	gfx.primPos(map->min.x, 0.0f, map->max.z);
	gfx.primTex(-10.0f, 10.0f);
	gfx.primPos(map->min.x, 0.0f, map->min.z);
	gfx.primTex(-10.0f, -10.0f);
	gfx.primPos(map->max.x, 0.0f, map->min.z);
	gfx.primTex(10.0f, -10.0f);
	gfx.primPos(map->max.x, 0.0f, map->max.z);
	gfx.primTex(10.0f, 10.0f);
	gfx.endPrim();
	sky->setFog(gfx, 1.0f);
	gfx.setCullMode(2);
	GXSetTevDirect(GX_TEVSTAGE0);
	GXSetTevDirect(GX_TEVSTAGE1);
	GXSetTevDirect(GX_TEVSTAGE2);
	GXSetTevDirect(GX_TEVSTAGE3);
	GXSetNumIndStages(0);
}

void Water::genTexture(Gfx& gfx)
{
	int size = 256;
	gfx.setViewport(0.0f, 0.0f, size, size);
	gfx.setScissor(0.0f, 0.0f, size, size);
	Camera cam;
	cam.setOrtho(0.0f, 480.0f, 0.0f, 640.0f);
	gfx.setCamera(&cam);
	Material mat;
	mat.init();
	mat.addTexture(gfx.waterTexSrc, 1);
	mat.addTexture(gfx.waterTexSrc, 2);
	mat.mode = 11;
	mat.colour.set(0, 0, 0, 0);
	mat.blend = 0;
	Matrix mtx;
	mtx.identity();
	gfx.loadMatrix(&mtx, true);
	gfx.useMaterial(&mat);
	gfx.drawRectangle(0.0f, 0.0f, 640.0f, 480.0f);
	gfx.copyTexture(gfx.waterTex, 0, 0, size, size, 3);
}

WaterReflection::WaterReflection(Camera* c)
{
	cam = c;
}

void WaterReflection::initGfx(Gfx& gfx)
{
	tex = gfx.createTexture(4, 320, 224, 0);
}

void WaterReflection::genTexture1(Gfx& gfx)
{
	gfx.setViewport(0.0f, 0.0f, 640.0f, 448.0f);
	gfx.setScissor(0.0f, 0.0f, 640.0f, 448.0f);
	Camera refCam;
	refCam.setPersp();
	Camera screenCam;
	screenCam.setOrtho(0.0f, 480.0f, 0.0f, 640.0f);
	sky->setFog(gfx, 1.0f);
	Vector3 target = cam->target;
	Vector3 pos = cam->pos;
	target.y = water->height - (target.y - water->height);
	pos.y = water->height - (pos.y - water->height);
	refCam.view.lookAt(pos, target);
	gfx.setCamera(&refCam);
	sky->draw(gfx);
	Light l = sun->light;
	gfx.resetLights();
	gfx.addLight(&l);
	gfx.loadLights();
	Matrix mtx;
	mtx.identity();
	gfx.loadMatrix(&mtx, true);
	map->drawReflection(gfx);
	gfx.setCullMode(0);
	mtx.identity();
	mtx.translate(Vector3(0.0f, water->height, 0.0f));
	gfx.loadMatrix(&mtx, true);
	Material mat;
	mat.init();
	mat.flags |= 0x40;
	gfx.useMaterial(&mat);
	gfx.beginPrim(5, 3, 4);
	gfx.primPos(map->min.x, 0.0f, map->max.z);
	gfx.primTex(-10.0f, 10.0f);
	gfx.primPos(map->min.x, 0.0f, map->min.z);
	gfx.primTex(-10.0f, -10.0f);
	gfx.primPos(map->max.x, 0.0f, map->min.z);
	gfx.primTex(10.0f, -10.0f);
	gfx.primPos(map->max.x, 0.0f, map->max.z);
	gfx.primTex(10.0f, 10.0f);
	gfx.endPrim();
	gfx.setCullMode(2);
	Material doshMat;
	doshMat.init();
	doshMat.mode = 0;
	doshMat.type = 0;
	doshMat.flags |= 0x12;
	doshMat.zMode = 0;
	doshMat.blend = 4;
	dosh->drawShape(gfx, &doshMat);
	if (dosh->heldObj) {
		dosh->heldObj->drawShape(gfx, &doshMat);
	}
	gfx.copyTexture(tex, 0, 0, 640, 448, 3);
}

void WaterReflection::genTexture2(Gfx& gfx)
{
	gfx.copyTexture(tex, 0, 0, 640, 448, 1);
}

WaterSplash::WaterSplash()
{
	for (int i = 0; i < 32; i++) {
		ripples[i].life = 0.0f;
	}
}

void WaterSplash::initGfx(Gfx& gfx)
{
	tex = gfx.loadTexture("/doshin/textures/ring.tpl");
}

void WaterSplash::add(Vector3& pos, Vector3& vel, float scale)
{
	float speed = PSVECMag(&vel);
	int mask = 31;
	if (speed > 0.2) {
		mask = 3;
	}
	if ((rand() & mask) != 0) {
		return;
	}
	if (speed > 1.0f) {
		speed = 1.0f;
	}
	if (scale > 200.0f) {
		scale = 200.0f;
	}
	for (int i = 0; i < 32; i++) {
		if (ripples[i].life <= 0.0f) {
			Ripple* r = &ripples[i];
			r->pos = pos;
			r->pos.x += (rand() & 31) - 15;
			r->pos.z += (rand() & 31) - 15;
			r->pos.y = 0.0f;
			r->life = 10.0f + 40.0f * speed;
			r->lifeStep = 1.0f + speed;
			r->vel = vel;
			r->growSpeed = scale / 100.0f;
			r->radius = 2.0f * r->life * r->growSpeed;
			return;
		}
	}
}

void WaterSplash::update()
{
	for (int i = 0; i < 32; i++) {
		if (ripples[i].life > 0.0f) {
			Ripple* r = &ripples[i];
			r->pos.y = water->height;
			r->radius += 2.0f * r->growSpeed;
			if (r->life > 250.0f) {
				r->life = 0.0f;
			} else {
				r->life += r->lifeStep;
			}
		}
	}
}

void WaterSplash::draw(Gfx& gfx)
{
	Material mat;
	mat.init();
	mat.addTexture(waterRef->tex, 5);
	mat.addTexture(tex, 0);
	mat.mode = 18;
	mat.type = 2;
	mat.blend = 6;
	mat.flags |= 1;
	gfx.useMaterial(&mat);
	Colour c[4];
	c[0] = c[1] = c[2] = c[3] = Colour(255, 255, 255, 255);
	Matrix mtx;
	float thresh = 0.01f;
	for (int i = 0; i < 32; i++) {
		if (ripples[i].life > 0.0f) {
			Ripple* rp = &ripples[i];
			if (i & 1) {
				gfx.setTexGen(5, 0);
			} else {
				gfx.setTexGen(6, 0);
			}
			float r = rp->radius;
			float fa = (255.0f - rp->life) * water->alpha / 256.0f;
			int a = fa;
			if ((int)fa > 255) {
				a = 255;
			}
			mtx.identity();
			mtx.translate(rp->pos);
			gfx.loadMatrix(&mtx, true);
			gfx.loadReflectMatrix(&mtx);
			c[0].a = c[1].a = c[2].a = c[3].a = a;
			if (rp->vel.x > thresh) {
				c[3].a = c[0].a = 0;
			} else if (rp->vel.x < -thresh) {
				c[2].a = c[1].a = 0;
			}
			if (rp->vel.z > thresh) {
				c[1].a = c[0].a = 0;
			} else if (rp->vel.z < -thresh) {
				c[3].a = c[2].a = 0;
			}
			gfx.beginPrim(13, 3, 4);
			gfx.primPos(-r, 0.0f, -r);
			gfx.primClr(c[0]);
			gfx.primTex(0.0f, 0.0f);
			gfx.primPos(r, 0.0f, -r);
			gfx.primClr(c[1]);
			gfx.primTex(1.0f, 0.0f);
			gfx.primPos(r, 0.0f, r);
			gfx.primClr(c[2]);
			gfx.primTex(1.0f, 1.0f);
			gfx.primPos(-r, 0.0f, r);
			gfx.primClr(c[3]);
			gfx.primTex(0.0f, 1.0f);
			gfx.endPrim();
		}
	}
}
