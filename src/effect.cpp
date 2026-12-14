#include <stdlib.h>
#include "Kyojin/effect.hpp"
#include "Kyojin/gfx.hpp"
#include "Kyojin/map.hpp"
#include "Kyojin/shape.hpp"
#include "Kyojin/smoke.hpp"
#include "Kyojin/water.hpp"

static inline void addColour(Colour& c, const Colour& d)
{
	int v;
	v = c.r + d.r;
	if (v > 255) {
		v = 255;
	}
	c.r = v;
	v = c.g + d.g;
	if (v > 255) {
		v = 255;
	}
	c.g = v;
	v = c.b + d.b;
	if (v > 255) {
		v = 255;
	}
	c.b = v;
	v = c.a + d.a;
	if (v > 255) {
		v = 255;
	}
	c.a = v;
}

static inline void scaleColour(Colour& c, int s)
{
	c.r = (c.r * s) >> 8;
	c.g = (c.g * s) >> 8;
	c.b = (c.b * s) >> 8;
	c.a = (c.a * s) >> 8;
}

static inline void lerpColour(Colour& c, const Colour& a, const Colour& b, float t)
{
	c.r = a.r + (b.r - a.r) * t;
	c.g = a.g + (b.g - a.g) * t;
	c.b = a.b + (b.b - a.b) * t;
	c.a = a.a + (b.a - a.a) * t;
}

EffectObj::EffectObj() : Object('fxob'), mAnim(this)
{
	viewDist = 10000.0f;
	mType = 0;
	mTime = 0;
	collisionMask = 0;
	flags2 = 0;
	flags &= ~OBJ_KILL_BELOW;
	flags &= ~OBJ_ACTIVE;
	anim = &mAnim;
}

void EffectObj::go(int type, Vector3& p, float size, int owner)
{
	float speed;

	flags |= OBJ_ACTIVE;
	mOwnerId = owner;
	pos = p;
	mType = type;
	mTime = 1;
	radius = 1000.0f;
	gravity = 0.0f;
	flags &= ~(OBJ_BILLBOARD | OBJ_BILLBOARD_Y);
	flags &= ~(OBJ_RIPPLES | OBJ_LANDING_FX);
	flags |= OBJ_SORTED;
	mFade = 0;
	mGrow = 0.0f;
	mLife = 0;
	vel.x = 0.0f;
	vel.y = 0.0f;
	vel.z = 0.0f;
	mMaxFrame = 100000.0f;
	mFloat = false;
	billboard = false;
	mMatPtr = &mMat;
	mMatPtr->init();
	mMatPtr->mode = 3;
	mMatPtr->blend = 6;
	mMatPtr->flags = 16;
	mMatPtr->type = 7;
	rotY = (float)(rand() & 0xFFF) * 0.0015339807878856412;
	speed = 1.0f;

	switch (mType) {
	case 4:
		speed = -1.0f;
		scale = 10.0f;
		setShape('e013', false);
		mMatPtr->colour.set(100, 100, 255, 255);
		break;
	case 3:
		speed = 1.5f;
		scale = 10.0f;
		setShape('e013', false);
		mMatPtr->colour.set(255, 100, 100, 255);
		break;
	case 2:
		speed = -1.0f;
		scale = 10.0f;
		setShape('e013', false);
		mMatPtr->colour.set(100, 255, 100, 255);
		break;
	case 1:
		speed = 1.5f;
		scale = 10.0f;
		setShape('e013', false);
		mMatPtr->colour.set(100, 255, 100, 255);
		break;
	case 5:
		pos.y = water->level;
		speed = 1.0 / size;
		if (speed > 1.5) {
			speed = 1.5f;
		}
		if (speed < 0.5) {
			speed = 0.5f;
		}
		mFade = -5.0f * speed;
		scale = 5.0f * size;
		setShape('e002', false);
		mMatPtr->colour = sky->fogColour;
		mMatPtr->colour.a = 255;
		addColour(mMatPtr->colour, Colour(100, 100, 100, 0));
		mMatPtr->type = 2;
		break;
	case 15:
		speed = 1.0 / size;
		mFade = -6.0f * speed;
		scale = 5.0f * size;
		setShape('e002', false);
		lerpColour(mMatPtr->colour, Colour(255, 0, 0, 255), Colour(255, 100, 0, 255), (rand() & 0xFF) / 256.0f);
		mMatPtr->type = 2;
		break;
	case 6:
		flags &= ~OBJ_SORTED;
		scale = 2.0f;
		setShape('e016', false);
		mMatPtr = 0;
		break;
	case 16:
		flags &= ~OBJ_SORTED;
		scale = 5.0f;
		setShape('bre0', false);
		mMatPtr = 0;
		break;
	case 17:
		flags &= ~OBJ_SORTED;
		scale = 5.0f;
		setShape('bre1', false);
		mMatPtr = 0;
		break;
	case 7:
		flags |= OBJ_BILLBOARD | OBJ_BILLBOARD_Y;
		mMatPtr = 0;
		mLife = 180;
		scale = 10.0f;
		setShape('e067', false);
		break;
	case 11:
		vel.y = -2.0f;
		goto smoke;
	case 10:
		vel.y = 0.5f;
	smoke:
		*mMatPtr = smokeMgr->mat;
		mMatPtr->setColour(sun->light.colour);
		scaleColour(mMatPtr->colour, (rand() & 0x3F) + 60);
		mMatPtr->colour.a = 255;
		scale = 100.0f * size;
		mFade = -2;
		mLife = 128;
		mGrow = 1.0f;
		billboard = true;
		break;
	case 8:
		gravity = -0.8f;
		pos.y = map->getHeight(pos.x, pos.z, 0);
	case 9:
		mMatPtr->type = 2;
		mMatPtr->flags |= 2;
		speed = 0.5f;
		mFade = -5;
		flags |= OBJ_BILLBOARD | OBJ_BILLBOARD_Y;
		scale = 5.0f * size;
		yOffset = 2.0f * -scale;
		setShape('e001', false);
		break;
	case 12:
		mMatPtr->colour.set(100, 200, 255, 50);
		speed = -1.0f;
		scale = size;
		setShape('e004', false);
		mLife = 30;
		break;
	case 13:
		mMatPtr->colour.set(100, 200, 255, 50);
		scale = size;
		setShape('e004', false);
		mLife = 30;
		break;
	case 14:
		mFloat = true;
		mMaxFrame = 30.0f;
		flags &= ~OBJ_SORTED;
		mLife = 1800;
		yOffset = 20.0f;
		gravity = -0.08f;
		scale = 1.0f;
		mGrow = -0.002f;
		mMatPtr = 0;
		setShape('e065', false);
		break;
	}

	mAnim.start(0, speed);
	mAnim.next = &EffectObj::s_end;
	update();
}

void EffectObj::draw(Gfx& gfx)
{
	if (billboard) {
		Matrix mtx;
		Matrix trans;
		PSMTXIdentity(mtx.m);
		PSMTXTrans(trans.m, pos.x, pos.y, pos.z);
		PSMTXConcat(mtx.m, trans.m, mtx.m);
		gfx.rotToView(&mtx);
		gfx.loadMatrix(&mtx, true);
		gfx.useMaterial(mMatPtr);
		gfx.drawRectangle(-scale, scale, 2.0f * scale, 2.0f * -scale);
	} else {
		if (mMatPtr && shape) {
			shape->material = mMatPtr;
		}
		Object::draw(gfx);
	}
}

void EffectObj::s_end()
{
	if (mLife == 0) {
		end();
	}
}

void EffectObj::update()
{
	if (mTime == 0) {
		return;
	}
	mTime++;
	scale += mGrow;
	if (scale < 0.0f) {
		scale = 0.0f;
		end();
	}
	if (mFade) {
		int a = mMat.colour.a;
		a += mFade;
		if (a > 255) {
			a = 255;
		}
		if (a < 0) {
			a = 0;
		}
		mMat.colour.a = a;
	}
	if (mLife && mTime > mLife) {
		end();
	}
	if (anim->mFrame > mMaxFrame) {
		anim->mFrame = mMaxFrame;
	}
	if (mFloat) {
		if (pos.y < water->level + yOffset) {
			pos.y = water->level + yOffset;
			vel.y = 0.0f;
		}
	}
	anim->update();
	if (mTime == 0) {
		map->removeObject(this);
	} else {
		simpleUpdate();
	}
}

int EffectMgr::add(int type, Vector3& pos, float size, int owner)
{
	for (int i = 0; i < 64; i++) {
		if (effects[i].mType == 0) {
			effects[i].go(type, pos, size, owner);
			return 1;
		}
	}
	return 0;
}

int EffectMgr::update(int type, Vector3& pos, Object* obj, float size)
{
	int owner = 0;
	int i;
	if (obj) {
		owner = obj->id;
	}
	for (i = 0; i < 64; i++) {
		if (effects[i].mType == type && effects[i].mOwnerId == owner) {
			effects[i].pos = pos;
			return 1;
		}
	}
	start(type, pos, size, owner);
	return 0;
}
