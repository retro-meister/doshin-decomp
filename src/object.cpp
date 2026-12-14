#include "Kyojin/object.hpp"
#include "Kyojin/gfx.hpp"
#include "Kyojin/sys.hpp"
#include "Kyojin/txtstream.hpp"
#include "Kyojin/map.hpp"
#include "Kyojin/lod.hpp"
#include "Kyojin/shadow.hpp"
#include "Kyojin/shape.hpp"
#include "Kyojin/shapemgr.hpp"
#include "Kyojin/anim.hpp"
#include "Kyojin/material.hpp"
#include "Kyojin/water.hpp"
#include "Kyojin/effect.hpp"
#include "Kyojin/musyxmgr.hpp"
#include "Kyojin/light.hpp"

#include <stdio.h>
#ifdef TARGET_PC
#include "byte_order.hpp"
#endif
#include <stdlib.h>

static inline float absf(float x)
{
	*(int*)&x &= 0x7fffffff;
	return x;
}

static inline float squareDist(Vector3& a, Vector3& b)
{
	return PSVECSquareDistance(&a, &b);
}

static inline float squareDistXZ(Vector3& a, Vector3& b)
{
	float dx = a.x - b.x;
	float dz = a.z - b.z;
	return dx * dx + dz * dz;
}

unsigned int Object::currGUID;

void Object::printInfo()
{
	char name[32];
	getTypeString(name);
	sys->getLog(0)->printf("Obj '%s': %d (0x%x) \n", name, id, this);
	sys->getLog(0)->printf("  Scale=%4.1f  Mass=%4.1f  shpRad=%4.1f\n", scale, viewDist, radius);
}

Object::~Object()
{
	char name[32];
	getTypeString(name);
	sys->getLog(0)->printf("Obj removed: %s, %x\n", name, this);
	checkMagic();
	parent->remove(this);
	map->removeObject(this);
	lodMgr->removeLOD(this);
	shadMgr->removeShadow(this);
	setShape(0, false);
}

Object::Object(int t)
{
	type = t;
	shapeId = 0;
	shape = 0;
	id = currGUID++;
	if (t) {
		setShape(type, false);
	}
	anim = 0;
	scale = 1.0f;
	vel.x = 0.0f;
	vel.y = 0.0f;
	vel.z = 0.0f;
	pos.x = 0.0f;
	pos.y = 0.0f;
	pos.z = 0.0f;
	gravity = -0.8f;
	radius = 100.0f;
	collRadius = 100.0f;
	viewDist = 1.0f;
	mapBlockIdx = -1;
	onGround = true;
	inWater = false;
	blockActive = true;
	flags = OBJ_ACTIVE | OBJ_GROUND | OBJ_RIPPLES | OBJ_LANDING_FX | OBJ_KILL_BELOW;
	held = false;
	rotX = 0.0f;
	rotY = 0.0f;
	rotZ = 0.0f;
	yOffset = 0.0f;
	objMgr->add(this);
	unusedFlag = false;
	groundY = 0.0f;
	lodIdx = -1;
	unusedIndex = -1;
	collTimer = 0;
	colour = Colour::WHITE;
	friction = 0.2f;
	friction2 = 0.5f;
	friction3 = 2.0f;
	collisionMask = 0xffff;
	flags2 = 0;
	collIdx = 0;
	numColl = 1;
	setRadius(collRadius);
	dist = 0.0f;
	genMatrix();
}

void Object::doShapeTick()
{
	if (anim->mAnim >= 0 && shape->hasAnim()) {
		shape->setSeq((int)anim->getSeq(anim->mAnim));
		shape->setTime(anim->mFrame);
		shape->doTick();
	}
}

void Object::moveTo(Vector3& p)
{
	pos = p;
	genMatrix();
	map->updateObject(this);
}

void Object::moveTo(float x, float z)
{
#ifdef TARGET_PC
	Vector3 destination(x, map->getHeight(pos.x, pos.z, 0), z);
	moveTo(destination);
#else
	moveTo(Vector3(x, map->getHeight(pos.x, pos.z, 0), z));
#endif
}

int ObjectMgr::collDetect(Object* obj, Object** hits, int max)
{
	Object* list[32];
	int n = 0;
	int num = map->getObjectSearch(obj->pos, 2000.0f, list);
	for (int i = 0; i < num; i++) {
		for (Object* o = list[i]; o; o = o->mapNext) {
			if (obj->canCollide(o) && o->type && o != obj) {
				float d = squareDist(o->pos, obj->pos);
				float r = obj->collRadius + o->collRadius;
				if (d < r * r) {
					hits[n++] = o;
					if (n >= max) {
						return n;
					}
				}
			}
		}
	}
	return n;
}

unsigned int Object::getMask(int type)
{
	union {
		int i;
		unsigned char c[4];
	} m;
	m.i = type;
	for (int i = 0; i < 4; i++) {
		m.c[i] = (m.c[i] == '*') ? 0 : 0xff;
	}
	return m.i;
}

bool Object::isEvery(int secs)
{
	return (id + sys->frame) % (secs * 60) == 0;
}

bool Object::isPer(int pct)
{
	return id % 10 <= pct / 10;
}

bool Object::isType(int t)
{
	int mask = getMask(t);
	return (type & mask) == (t & mask);
}

bool Object::isType(char* types)
{
	for (;;) {
#ifdef TARGET_PC
		if (isType(disc::word(types))) {
#else
		if (isType(*(int*)types)) {
#endif
			return true;
		}
		if (types[4] == 0) {
			break;
		}
		types += 5;
	}
	return false;
}

float Object::distFrom(Object* o)
{
	Vector3 d = pos;
	d -= o->pos;
	return PSVECMag(&d);
}

void ObjectMgr::update()
{
#ifndef TARGET_PC
	char buf[32];
	sprintf(buf, "Obj srch: %d, Coll chk: %d", searches, collChecks);
#endif
	searches = 0;
	collChecks = 0;
}

int ObjectMgr::numObjects(int type)
{
	int mask = Object::getMask(type);
	int n = 0;
	Object* o = (Object*)child;
	type &= mask;
	for (; o; o = (Object*)o->next) {
		if (type == (o->type & mask)) {
			n++;
		}
	}
	return n;
}

int ObjectMgr::numObjects(char* types)
{
	int n = 0;
	for (;;) {
#ifdef TARGET_PC
		n += numObjects(disc::word(types));
#else
		n += numObjects(*(int*)types);
#endif
		if (types[4] == 0) {
			break;
		}
		types += 5;
	}
	return n;
}

Object* ObjectMgr::findRandom(Vector3& p, float r, char* types)
{
	Object* list[32];
	int n = findClosest(p, r, types, list, 32);
	if (n == 0) {
		return 0;
	}
	return list[rand() % n];
}

Object* ObjectMgr::findClosest(Vector3& p, float r, char* types, Object* excl)
{
	for (;;) {
#ifdef TARGET_PC
		Object* o = findClosest(p, r, disc::word(types), excl);
#else
		Object* o = findClosest(p, r, *(unsigned int*)types, excl);
#endif
		if (o) {
			return o;
		}
		if (types[4] == 0) {
			break;
		}
		types += 5;
	}
	return 0;
}

Object* ObjectMgr::find(unsigned int type, Object* excl)
{
	int mask = Object::getMask(type);
	type &= mask;
	for (Object* o = (Object*)child; o; o = (Object*)o->next) {
		if (type == (o->type & mask) && o != excl) {
			return o;
		}
	}
	return 0;
}

Object* ObjectMgr::find(char* types, Object* excl)
{
	for (;;) {
#ifdef TARGET_PC
		Object* o = find(disc::word(types), excl);
#else
		Object* o = find(*(unsigned int*)types, excl);
#endif
		if (o) {
			return o;
		}
		if (types[4] == 0) {
			break;
		}
		types += 5;
	}
	return 0;
}

int ObjectMgr::limitSaveObjects(char* types, int max)
{
	int n = 0;
	for (Object* o = (Object*)child; o; o = (Object*)o->next) {
		if (o->isType(types)) {
			n++;
			if (n > max) {
				o->flags &= ~OBJ_SAVED;
			}
		}
	}
	return n;
}

int ObjectMgr::find(unsigned int type, Object** out, int max)
{
	int n = 0;
	for (Object* o = (Object*)child; o; o = (Object*)o->next) {
		if (o->type == type) {
			out[n++] = o;
			if (n >= max) {
				return n;
			}
		}
	}
	return n;
}

Object* ObjectMgr::findClosest(Vector3& p, float r, unsigned int type, Object* excl)
{
	float d;
	Object* best = 0;
	searches++;
	int mask = Object::getMask(type);
	type &= mask;
	Object* list[32];
	int num = map->getObjectSearch(p, r, list);
	r *= r;
	for (int i = 0; i < num; i++) {
		for (Object* o = list[i]; o; o = o->mapNext) {
			if (type == (o->type & mask) && o != excl && (o->flags & OBJ_ACTIVE)) {
				d = squareDistXZ(o->pos, p);
				if (d < r) {
					r = d;
					best = o;
				}
			}
		}
	}
	return best;
}

int ObjectMgr::findClosest(Vector3& p, float r, char* types, Object** out, int max)
{
	Object* list[32];
	int num = map->getObjectSearch(p, r, list);
	r *= r;
	int n = 0;
	for (;;) {
#ifdef TARGET_PC
		unsigned int type = disc::word(types);
#else
		unsigned int type = *(unsigned int*)types;
#endif
		int mask = Object::getMask(type);
		type &= mask;
		searches++;
		for (int i = 0; i < num; i++) {
			for (Object* o = list[i]; o; o = o->mapNext) {
				if (type == (o->type & mask) && (o->flags & OBJ_ACTIVE)) {
					float d = squareDistXZ(o->pos, p);
					if (d < r && n < max) {
						out[n++] = o;
					}
				}
			}
		}
		if (types[4] == 0) {
			break;
		}
		types += 5;
	}
	return n;
}

int ObjectMgr::numClosest(Vector3& p, float r, unsigned int type)
{
	Object* list[32];
	int num = map->getObjectSearch(p, r, list);
	r *= r;
	int mask = Object::getMask(type);
	int n = 0;
	type &= mask;
	searches++;
	for (int i = 0; i < num; i++) {
		for (Object* o = list[i]; o; o = o->mapNext) {
			if (type == (o->type & mask) && !o->held) {
				float d = squareDistXZ(o->pos, p);
				if (d < r) {
					n++;
				}
			}
		}
	}
	return n;
}

int ObjectMgr::numClosest(Vector3& p, float r, char* types)
{
	int n = 0;
	for (;;) {
#ifdef TARGET_PC
		n += numClosest(p, r, disc::word(types));
#else
		n += numClosest(p, r, *(unsigned int*)types);
#endif
		if (types[4] == 0) {
			break;
		}
		types += 5;
	}
	return n;
}

void Object::applyTorque(Vector3 f, Object*)
{
	rotX += f.x / 10.0;
}

float Object::applyForce(Vector3 f, Object* o)
{
	float ratio = o->getMass() / (getMass() + o->getMass());
	if (viewDist >= 10000.0f) {
		ratio = 0.0f;
	}
	if (PSVECMag(&f) > 20.0f) {
		f.normalize();
		f.scale(20.0f);
	}
	f.scale(ratio);
	pos += f;
	float mag = PSVECMag(&f);
	vel += f;
	return mag;
}

bool Object::onScreen(Gfx& g)
{
	Vector3 v = pos;
	PSMTXMultVec(g.getViewMtx()->m, &v, &v);
	if (v.z > radius) {
		return false;
	}
	dist = -v.z;
	Vector3 s(radius, -radius, v.z);
	g.projectView(s);
	s.x -= g.viewW / 2.0f;
	s.y -= g.viewH / 2.0f;
	float h = s.y;
	float w = s.x;
	screenW = w;
	screenH = h;
	g.projectView(v);
	screenX = v.x;
	screenY = v.y;
	if (v.x < -screenW) {
		return false;
	}
	if (v.x > g.viewW + screenW) {
		return false;
	}
	if (v.y < -screenH) {
		return false;
	}
	if (v.y > g.viewH + screenH) {
		return false;
	}
	return true;
}

void Object::draw(Gfx& g)
{
	flags &= ~OBJ_ON_SCREEN;
	if ((flags & OBJ_ACTIVE) && onScreen(g)) {
		flags |= OBJ_ON_SCREEN;
		if ((flags & OBJ_SHADOW) && dist < 4000.0f) {
			shadMgr->addShadow(this);
		}
		if (screenW <= 16.0f && !(flags & OBJ_BILLBOARD)) {
			int minSize = lodMgr->count > 236 ? 10 : 5;
			if (screenW < minSize) {
				return;
			}
			if (lodMgr->addLOD(this)) {
				return;
			}
		}
		drawShape(g, 0);
	}
}

void Object::drawShape(Gfx& g, Material* mat)
{
	if (shape) {
		if (flags & OBJ_BILLBOARD) {
			Matrix m;
			m.identity();
			m.translate(pos);
			m.scale(scale);
			if (flags & OBJ_BILLBOARD_Y) {
				g.rotToViewY(&m);
			} else {
				g.rotToView(&m);
			}
			m.rotate('x', -1.5705f);
			g.useMatrix(&m);
		} else {
			g.useMatrix(&mtx);
			if (shape->material && (shape->material->flags & 0x80)) {
				g.loadSpecularMatrix(&mtx, scale);
			}
		}
		if (anim) {
			doShapeTick();
		}
		if (mat) {
			g.useShapeMaterial(mat);
		} else if (shape->material) {
			g.useShapeMaterial(shape->material);
		}
		g.drawShape(shape);
		g.useShapeMaterial(0);
	}
}

void Object::getTypeString(char* s)
{
	char c[8];
#ifdef TARGET_PC
	disc::tag(c, type);
#else
	*(int*)c = type;
#endif
	s[0] = c[0];
	s[1] = c[1];
	s[2] = c[2];
	s[3] = c[3];
	s[4] = 0;
}

bool Object::setShape(unsigned int id, bool wait)
{
	if (id != shapeId) {
		Shape* s = shpMgr.getShape(id);
		if (wait && s && !s->checkLoad()) {
			return false;
		}
		if (shape) {
			shpMgr.releaseShape(shape);
		}
		if (id) {
			shape = s;
		} else {
			shape = 0;
		}
		shapeId = id;
		return shape != 0;
	}
	return true;
}

void Object::kill()
{
	if (!held) {
		hidden = true;
	}
}

void Object::genMatrix()
{
	mtx.identity();
	mtx.translate(Vector3(pos.x, pos.y + yOffset, pos.z));
	mtx.rotate('y', rotY);
	side.x = mtx.m[0][0];
	side.y = mtx.m[1][0];
	side.z = mtx.m[2][0];
	front.x = mtx.m[0][2];
	front.y = mtx.m[1][2];
	front.z = mtx.m[2][2];
	mtx.rotate('x', rotX - 1.5705);
	mtx.scale(scale);
}

void Object::checkRipple()
{
	float d = pos.y - water->level;
	if (d < 0.0f && d > -collRadius && (flags & OBJ_ON_SCREEN) && (flags & OBJ_RIPPLES)) {
		waterSplash->add(pos, vel, collRadius);
		if (vel.y < -5.0f) {
			float s = collRadius / 100.0f;
			if (s > 0.2) {
				if (s > 3.0f) {
					s = 3.0f;
				}
				Vector3 p = pos;
				p.x += (rand() & 31) - 15;
				p.z += (rand() & 31) - 15;
				effMgr->add(5, p, s, 0);
				sndMgr->playFX(0x2f, false, this);
			}
		}
	}
}

void Object::hitGround()
{
	if ((flags & OBJ_LANDING_FX) && (flags & OBJ_ON_SCREEN) && pos.y > water->level && vel.y < -5.0f) {
		float s = (-vel.y * viewDist) / 100.0f;
		if (s > 5.0f) {
			if (s > 10.0f) {
				s = 10.0f;
			}
			effMgr->add(8, pos, s / 5.0f, 0);
			sndMgr->playFX(0x30, true, this);
		}
	}
}

void Object::simpleUpdate()
{
	if (mapBlockIdx == 64) {
		vel.z = 0.0f;
		vel.x = 0.0f;
		gravity = -0.8f;
	}
	groundY = map->getHeight(pos.x, pos.z, &ground);
	vel.y += gravity;
	pos += vel;
	if (pos.y <= groundY) {
		if (vel.y < 0.0f) {
			vel.y = 0.0f;
		}
		pos.y = groundY;
		onGround = true;
	} else {
		onGround = false;
	}
	genMatrix();
	checkRipple();
	map->updateObject(this);
}

void Object::update()
{
	if (mapBlockIdx == 64) {
		vel.z = 0.0f;
		vel.x = 0.0f;
		gravity = -0.8f;
	}
	groundY = map->getHeight(pos.x, pos.z, &ground);
	if (held) {
		vel.x = 0.0f;
		vel.y = 0.0f;
		vel.z = 0.0f;
		onGround = false;
	} else {
		vel.y += gravity;
		pos += vel;
		if (collisionMask && (flags2 & 0xff)) {
			if (PSVECSquareMag(&vel) >= 1.0f) {
				collTimer = 1;
			}
			if (collTimer) {
				bool touching;
				Object* hits[16];
				objMgr->collChecks++;
				int n = objMgr->collDetect(this, hits, 16);
				if (n) {
					updateCollObj();
					Object* o;
					for (int i = 0; i < n; i++) {
						o = hits[i];
						if (o->numColl) {
							o->updateCollObj();
							for (int j = 0; j < numColl; j++) {
								touching = coll[j].isTouching(&o->coll[0]);
								if (touching) {
									collIdx = j;
									o->collIdx = 0;
									Vector3 f = coll[j].calcForce(&o->coll[0]);
									applyForce(f, o);
									f.scale(-1.0f);
									o->applyForce(f, this);
									collIdx = 0;
									collTimer = 5;
								}
							}
						}
					}
				}
				collTimer--;
			}
		}
		inWater = pos.y <= water->level;
		if (flags & OBJ_GROUND) {
			if (flags & OBJ_RIDES_SURFACE) {
				if (inWater) {
					pos.y = water->level;
				}
				if (pos.y - groundY <= 0.0f) {
					pos.y = groundY;
				}
				onGround = false;
			} else if (pos.y - groundY <= 0.0f) {
				if (!onGround) {
					onGround = true;
					hitGround();
				}
				pos.y = groundY;
				float d = PSVECDotProduct(&vel, &ground.normal);
				Vector3 n = ground.normal;
				n.scale(-d);
				vel += n;
			} else {
				onGround = false;
			}
		}
		if (onGround || inWater) {
			float speed = PSVECMag(&vel);
			if (speed > 0.0f) {
				Vector3 v = vel;
				float f = speed * friction;
				if (f > friction3) {
					f = friction3;
				} else if (f < friction2 && ground.normal.y >= 0.9) {
					f = speed;
				}
				if (onGround) {
					float d = PSVECDotProduct(&v, &ground.normal);
					v.x -= d * ground.normal.x;
					v.y -= d * ground.normal.y;
					v.z -= d * ground.normal.z;
				} else {
					v.y = 0.0f;
				}
				v.scale(f / speed);
				vel -= v;
			}
		}
	}
	genMatrix();
	checkRipple();
	map->updateObject(this);
}

void ObjectSorter::draw(Gfx& g)
{
	Matrix* view = g.getViewMtx();
	Object* head = 0;
	for (int i = 0; i < numObjects; i++) {
		Object* o = objects[i];
		o->viewPos = o->pos;
		PSMTXMultVec(view->m, &o->viewPos, &o->viewPos);
		o->sortNext = 0;
		if (o->viewPos.z < 0.0f) {
			Object* c;
			if ((c = head)) {
				Object* prev = 0;
				while (c) {
					if (o->viewPos.z < c->viewPos.z) {
						if (prev) {
							prev->sortNext = o;
							o->sortNext = c;
						} else {
							o->sortNext = head;
							head = o;
						}
						prev = 0;
						break;
					}
					prev = c;
					c = c->sortNext;
				}
				if (prev) {
					prev->sortNext = o;
				}
			} else {
				head = o;
			}
		}
	}
	Object* o = head;
	if (o) {
		lightMgr->draw(g);
	}
	for (; o; o = o->sortNext) {
		o->draw(g);
	}
}

void CollObj::setSphere(float r)
{
	type = 1;
	size = r;
	radius = r;
	height = r;
	touching = false;
}

void CollObj::setCylinder(float r, float h)
{
	type = 2;
	radius = r;
	height = h;
	if (r > h) {
		size = r;
	} else {
		size = h;
	}
	touching = false;
}

bool CollObj::isTouching(CollObj* o)
{
	bool t = false;
	float d = squareDistXZ(pos, o->pos);
	float r = radius + o->radius;
	float h = height + o->height;
	if (d < r * r && absf(pos.y - o->pos.y) < h) {
		t = true;
	}
	touching = t;
	return touching;
}

Vector3 CollObj::calcForce(CollObj* o)
{
	if (o->type == 1 && type == 1) {
		Vector3 d = pos;
		d -= o->pos;
		float m = PSVECMag(&d);
		if (m > 0.0f) {
			d.scale(1.0f / m);
			d.scale(size + o->size);
			d += o->pos;
			d -= pos;
		} else {
			d.x = 0.0f;
			d.y = 0.0f;
			d.z = 0.0f;
		}
		return d;
	} else {
		Vector3 d = pos;
		d -= o->pos;
		d.y = 0.0f;
		float m = PSVECMag(&d);
		if (m > 0.0f) {
			d.scale(1.0f / m);
			d.scale(radius + o->radius);
			d += o->pos;
			d -= pos;
			d.y = 0.0f;
		} else {
			d.x = 0.0f;
			d.y = 0.0f;
			d.z = 0.0f;
		}
		return d;
	}
}
