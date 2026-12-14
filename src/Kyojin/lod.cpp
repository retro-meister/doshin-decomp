#include <dolphin/gx.h>
#include <stdio.h>
#include "Kyojin/lod.hpp"
#include "Kyojin/gfx.hpp"
#include "Kyojin/material.hpp"
#include "Kyojin/object.hpp"
#include "Kyojin/light.hpp"
#include "Kyojin/sys.hpp"

extern Camera* doshCam;

LODMgr::LODMgr()
{
	cam.setOrtho(264.0f, -216.0f, -320.0f, 320.0f);
	cam2.setOrtho(0.0f, 480.0f, 0.0f, 640.0f);
	reset();
}

void LODMgr::initGfx(Gfx& gfx)
{
	for (int i = 0; i < 300; i++) {
		lods[i].tex = gfx.createTexture(4, 32, 32, 0);
	}
}

void LODMgr::removeLOD(Object* obj)
{
	if (obj->lodIdx == -1) {
		return;
	}
	LOD* lod = &lods[obj->lodIdx];
	lod->newObj = 0;
	lod->obj = 0;
	obj->lodIdx = -1;
}

bool LODMgr::addLOD(Object* obj)
{
	if (obj->lodIdx != -1) {
		LOD* lod = &lods[obj->lodIdx];
		if (lod->obj == obj || lod->obj == 0) {
			lod->dist = obj->dist;
			lod->used = 1;
			count++;
			return lod->obj == obj;
		}
	}
	for (int i = 0; i < 300; i++) {
		LOD* lod = &lods[cursor];
		if (!lod->used) {
			obj->lodIdx = cursor;
			lod->newObj = obj;
			lod->obj = 0;
			lod->dist = obj->dist;
			lod->frame = sys->frame;
			lod->used = 1;
			count++;
			return false;
		}
		cursor++;
		if (cursor >= 300) {
			cursor = 0;
		}
	}
	obj->lodIdx = -1;
	return false;
}

void LODMgr::draw(Gfx& gfx)
{
	Material mat;
	char buf[32];
	mat.init();
	mat.mode = 2;
	mat.zMode = 2;
	mat.alpha = 100;
	mat.addTexture(0);
	gfx.useMaterial(&mat);

	for (int i = 0; i < 300; i++) {
		LOD* lod = &lods[i];
		if (lod->used && lod->obj) {
			lod->obj->checkMagic();
			gfx.useTexture(lod->tex, 0);
			Matrix mtx;
			Matrix trans;
			PSMTXIdentity(mtx.m);
			Vector3* p = &lod->obj->pos;
			PSMTXTrans(trans.m, p->x, p->y, p->z);
			PSMTXConcat(mtx.m, trans.m, mtx.m);
			gfx.rotToView(&mtx);
			gfx.loadMatrix(&mtx, false);
			float s = 256.0f / lod->scale;
			float y = s / 2.0f + 32.0f * lod->scale / 2.0f;
			float x = 1.3 * (-s / 2.0f);
			gfx.drawRectangle(x, y, 1.3 * s, -s);
		}
	}

	sprintf(buf, "%d/%d lod, %d gen", count, 300, genCount);
}

void LODMgr::genLODs(Gfx& gfx)
{
	GXSetPixelFmt(GX_PF_RGBA6_Z24, GX_ZC_LINEAR);
	gfx.setClearColour(Colour(0, 0, 0, 0));
	genCount = 0;

	int oldestFrame = sys->frame + 1;
	LOD* oldest = 0;
	for (int i = 0; i < 300; i++) {
		LOD* lod = &lods[i];
		lod->valid = 0;
		if (lod->used) {
			lod->used = 0;
			if (lod->newObj) {
				gen(gfx, lod);
			} else if (lod->frame < oldestFrame && lod->obj) {
				oldestFrame = lod->frame;
				oldest = lod;
			}
		}
	}
	if (oldest) {
		gen(gfx, oldest);
	}
	GXSetPixelFmt(GX_PF_RGB8_Z24, GX_ZC_LINEAR);
	count = 0;
}

void LODMgr::gen(Gfx& gfx, LOD* lod)
{
	if (genCount == 0) {
		gfx.copyTexture(lod->tex, 0, 0, 32, 32, 2);
	}
	lod->frame = sys->frame;
	genCount++;
	lod->used = 0;
	if (lod->obj) {
		lod->newObj = lod->obj;
	}
	Object* obj = lod->newObj;
	lod->newObj = 0;
	lod->obj = obj;
	obj->checkMagic();
	lod->valid = 1;

	Vector3 dir = obj->pos;
	PSVECSubtract(&dir, &doshCam->pos, &dir);
	PSVECNormalize(&dir, &dir);
	PSVECScale(&dir, &dir, -1000.0f);
	Vector3 eye = obj->pos;
	PSVECAdd(&eye, &dir, &eye);
	cam.pos = eye;
	cam.target = obj->pos;
	Vector3 up;
	up.set(0.0f, 1.0f, 0.0f);
	if (cam.pos.x == cam.target.x && cam.pos.z == cam.target.z) {
		cam.target.x += 10.0;
		cam.target.z += 10.0;
	}
	C_MTXLookAt(cam.view.m, &cam.pos, &up, &cam.target);
	gfx.setCamera(&cam);
	lightMgr->draw(gfx);
	gfx.setScissor(0.0f, 0.0f, 32.0f, 32.0f);
	lod->scale = 70.0f / obj->radius;
	float size = 32.0f * lod->scale;
	float centre = 16.0f;
	gfx.setViewport(-size + centre, -size + centre, 2.0f * size, 2.0f * size);
	obj->drawShape(gfx, 0);
	gfx.copyTexture(lod->tex, 0, 0, 32, 32, 2);
}

void LODMgr::drawDebug(Gfx& gfx)
{
	for (int i = 0; i < 300; i++) {
		LOD* lod = &lods[i];
		gfx.useTexture(lod->tex, 0);
		float s = 256.0f / lod->scale;
		float y = s / 2.0f + 32.0f * lod->scale / 2.0f;
		float x = 1.3 * (-s / 2.0f);
		gfx.drawRectangle(x, y, 1.3 * s, -s);
	}
}
