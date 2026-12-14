#include <stdio.h>
#include <string.h>
#include "Kyojin/shadow.hpp"
#include "Kyojin/gfx.hpp"
#include "Kyojin/material.hpp"
#include "Kyojin/object.hpp"
#include "Kyojin/map.hpp"

ShadowMgr::ShadowMgr()
{
	shadowCam.setOrtho(264.0f, -216.0f, -320.0f, 320.0f);
	screenCam.setOrtho(0.0f, 480.0f, 0.0f, 640.0f);
	numShadows = 0;
	numObjects = 0;
}

void ShadowMgr::initGfx(Gfx& gfx)
{
	for (int i = 0; i < 16; i++) {
		shadows[i].tex = gfx.createTexture(3, 128, 128, 0);
		shadows[i].light.flags |= 2;
	}
}

void ShadowMgr::removeShadow(Object* obj)
{
	for (int i = 0; i < numObjects; i++) {
		if (objects[i] == obj) {
			objects[i] = 0;
		}
	}
}

void ShadowMgr::addShadow(Object* obj)
{
	int i;
	for (i = 0; i < numObjects; i++) {
		if (objects[i] && obj->dist <= objects[i]->dist) {
			if (objects[i] == obj) {
				return;
			}
			int n = (numObjects < 16) ? numObjects - i : 15 - i;
			if (n > 0) {
				memmove(&objects[i + 1], &objects[i], n * sizeof(Object*));
			}
			break;
		}
	}
	if (i < 16) {
		objects[i] = obj;
		if (numObjects < 16) {
			numObjects++;
		}
	}
}

void ShadowMgr::draw(Gfx& gfx)
{
	gfx.setFog(0, 0, Colour::BLACK);
	for (int i = 0; i < numShadows; i++) {
		shadows[i].draw(gfx);
	}
	char buf[32];
	sprintf(buf, "%d/%d shad", numShadows, 16);
	sky->setFog(gfx, 1.0f);
}

void ShadowMgr::genShadows(Gfx& gfx)
{
	Colour black;
	Material objMat;
	objMat.init();
	Material gradMat;
	gradMat.init();
	Material plainMat;
	plainMat.init();

	Colour top;
	Colour bottom;
	black = Colour::BLACK;
	objMat.colour = black;
	objMat.blend = 0;
	objMat.mode = 20;
	objMat.flags |= 16;
	objMat.zMode = 2;
	objMat.alpha = 100;
	objMat.specular = black;
	plainMat.colour = black;
	plainMat.blend = 0;
	gradMat.type = 6;
	gradMat.blend = 0;
	gradMat.colour = Colour::WHITE;
	gradMat.flags = 1;

	top.r = 255;
	top.g = 255;
	top.b = 255;
	top.a = 0;
	bottom.r = 0;
	bottom.g = 0;
	bottom.b = 0;
	bottom.a = 0;

	numShadows = 0;
	gfx.setClearColour(Colour::WHITE);

	for (int i = 0; i < numObjects; i++) {
		Shadow* s = &shadows[numShadows];
		Object* obj = objects[i];
		if (!obj) {
			continue;
		}
		obj->checkMagic();
		s->alpha = 1.0f;
		if (obj->dist > 3000.0f) {
			s->alpha = 1.0f - (obj->dist - 3000.0f) / 1000.0f;
			if (s->alpha > 1.0f) {
				s->alpha = 1.0f;
			}
			if (s->alpha <= 0.0f) {
				continue;
			}
		}
		s->pos = obj->pos;
		Light* light = lightMgr->getClosest(s->pos);
		if (!light) {
			continue;
		}
		Vector3 eye;
		Vector3 target;
		Vector3 dir = light->pos;
		dir -= s->pos;
		dir.normalize();
		if (dir.y <= 0.0f) {
			continue;
		}
		s->alpha *= dir.y * dir.y * dir.y;
		if (s->alpha <= 0.0f) {
			continue;
		}
		eye = dir;
		eye.scale(2000.0f);
		eye += s->pos;
		s->light.mtx.lookAt(eye, s->pos);
		shadowCam.view = s->light.mtx;
		gfx.setCamera((::Camera*)&shadowCam);
		gfx.setViewport(4.0f, 4.0f, 120.0f, 120.0f);
		gfx.setScissor(4.0f, 4.0f, 120.0f, 120.0f);
		gfx.resetLights();
		if (obj->flags & 0x1000) {
			obj->drawShape(gfx, &objMat);
		} else {
			obj->drawShape(gfx, &plainMat);
		}
		gfx.setCamera((::Camera*)&screenCam);
		Matrix ident;
		PSMTXIdentity(ident.m);
		gfx.loadMatrix(&ident, true);
		gfx.useMaterial(&gradMat);
		gfx.drawRectangleGrad(0.0f, 0.0f, 640.0f, 128.0f, top, bottom);
		gfx.copyTexture(s->tex, 0, 0, 128, 128, 2);
		numShadows++;
	}
	numObjects = 0;
}

void Shadow::draw(Gfx& gfx)
{
	Vector3 dir;
	dir.x = light.mtx.m[2][0];
	dir.y = light.mtx.m[2][1];
	dir.z = light.mtx.m[2][2];
	Light sun;
	sun.pos = dir;
	sun.pos.scale(1000.0f);
	sun.pos += pos;
	sun.colour = Colour::WHITE;
	sun.type = 2;
	Vector3 ground = dir;
	ground.scale(-300.0f);
	ground += pos;

	gfx.resetLights();
	gfx.addLight(&sun);
	gfx.addLight(&light);
	gfx.loadLights();

	Material mat;
	mat.init();
	mat.ambient = Colour::BLACK;
	mat.colour = Colour::WHITE;
	mat.scaleColour(alpha);
	mat.addTexture(tex, 4);
	mat.mode = 14;
	mat.type = 5;
	mat.flags = 2;
	mat.blend = 6;
	gfx.useMaterial(&mat);
	gfx.useShapeMaterial(&mat);
	map->drawShadow(gfx, ground.x, ground.z);
	gfx.useShapeMaterial(0);
}
