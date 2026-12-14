#include <math.h>
#include <stdlib.h>
#include "Kyojin/disaster.hpp"
#include "Kyojin/dosh.hpp"
#include "Kyojin/effect.hpp"
#include "Kyojin/map.hpp"
#include "Kyojin/musyxmgr.hpp"
#include "Kyojin/smoke.hpp"
#include "Kyojin/sys.hpp"
#include "Kyojin/town.hpp"
#include "Kyojin/water.hpp"

Material Tornado::mat;
Material Rain::mat;

class Random {
public:
	Random() { z = w = rand(); }
	Random(unsigned int seed) { z = w = seed; }

	int offset()
	{
		return (int)(next() & 255) - 128;
	}

	unsigned int next()
	{
		return ((z = 36969 * (z & 65535) + (z >> 16)) << 16) +
		       (w = 18000 * (w & 65535) + (w >> 16));
	}

	unsigned int z;
	unsigned int w;
};

static inline float randomAngle()
{
	float sample = rand() & 4095;
	return sample * 0.0015339807878856412;
}

Tornado::Tornado(Town* origin, Vector3& position) : Object('disT'), stateAnim(this)
{
	town = origin;
	town->refs++;
	pos = position;
	wait = 180;
	vel.x = 1.0f;
	vel.y = 0.0f;
	vel.z = 1.0f;
	viewDist = 3000.0f;
	radius = 2000.0f;
	flags |= OBJ_SORTED | OBJ_RIDES_SURFACE;
	friction2 = 0.0f;
	friction = 0.05f;
	shape->material = &mat;
	mat.mode = 3;
	mat.blend = 6;
	mat.flags = 0x12;
	mat.type = 2;
	lifetime = 0;
	heading = randomAngle();
	scale = 10.0f;
	damage = 0;
	flags2 = 8;
	collisionMask = 0;
	sun->visible = true;
	anim = &stateAnim;
	stateAnim.setState(&Tornado::s_wait);
	update();
}

float Tornado::applyForce(Vector3 force, Object* other)
{
	float impulse = Object::applyForce(force, other);
	damage += (int)impulse;
	return impulse;
}

void Tornado::s_wait()
{
	flags &= ~OBJ_ACTIVE;
	if (wait) {
		wait--;
	}
	if (!wait && shape->checkLoad()) {
		stateAnim.setState(&Tornado::s_appear);
	}
}

void Tornado::s_appear()
{
	flags |= OBJ_ACTIVE;
	stateAnim.play(0, 1.0f);
	stateAnim.setNext(&Tornado::s_doit);
}

void Tornado::s_doit()
{
	stateAnim.play(1, 1.0f);
	pos.y = groundY;
	if (pos.y < water->level && !(rand() & 3)) {
		effMgr->add(5, pos, 1.0f, 0);
		pos.y = water->level;
	}
	float reach = 100.0f * scale;
	setRadius(reach);
	Object* nearby[32];
	int count = objMgr->findClosest(pos, reach, "****", nearby, 32);
	for (int i = 0; i < count; i++) {
		Object* other = nearby[i];
		if (other->flags2 && !(other->viewDist >= 10000.0f) && !other->held && !other->isType("disT")) {
			Vector3 offset = pos;
			offset -= other->pos;
			Vector3 force = offset;
			force.y = 0.0f;
			float distance = force.length();
			if (distance < reach / 2.0f) {
				float x = force.x;
				force.x = -force.z;
				force.y = 0.0f;
				force.z = x;
			}
			if (force.length() > 4.0f) {
				force.normalize();
				force.scale(4.0f);
			}
			force.y = -gravity * 3.0;
			float strength = 1.0 - distance / reach;
			if (offset.y < -reach) {
				force.x = 0.0f;
				force.z = 0.0f;
				force.y *= 1.1;
			}
			force.scale(strength);
			if (other->isType("dos*")) {
				force.y *= 0.5;
			} else if (!other->onGround) {
				other->applyTorque(Vector3(strength, 0.0f, 0.0f), this);
			}
			other->rotY += 0.1 * strength;
			other->applyForce(force, this);
			if (other->vel.length() > 15.0f) {
				other->vel.normalize();
				other->vel.scale(15.0f);
			}
		}
	}
	if (town) {
		Vector3 steering(0.0f, 0.0f, 0.0f);
		float minDistance = 100.0f;
		if (distFrom(town) > minDistance) {
			Vector3 toTown = Vector3(town->pos);
			toTown -= pos;
			toTown.normalize();
			steering.x = toTown.x;
			steering.z = toTown.z;
		}
		if ((rand() & 63) < 30) {
			steering.x = sinf(heading);
			steering.z = cosf(heading);
			heading += 0.005 * ((float)(rand() & 4095) * 0.0015339807878856412 - 3.141592653589793);
		}
		vel.y = 0.0f;
		float speed = vel.length();
		if (speed < 2.0f) {
			vel += steering;
		}
		vel.x *= 0.99f;
		vel.z *= 0.99f;
	}
	lifetime++;
	if (damage >= 200 || lifetime >= 5400) {
		stateAnim.setState(&Tornado::s_die);
	}
}

void Tornado::s_die()
{
	stateAnim.play(2, 1.0f);
	stateAnim.setNext(&Tornado::s_dead);
}

static inline int release(Node* node)
{
	return --node->refs;
}

void Tornado::s_dead()
{
	if (town) {
		town->allGive(pos, 1);
		release(town);
		town = 0;
	}
	sndMgr->stopFX(0x92);
	flags &= ~OBJ_ACTIVE;
	kill();
	sun->visible = false;
	stateAnim.setState(0);
}

void Tornado::update()
{
	sndMgr->loopFX(0x92, this);
	stateAnim.update();
	Object::update();
}

void Tornado::draw(Gfx& gfx)
{
	Object::draw(gfx);
}

inline RainCloud::RainCloud() : Object('rain'), stateAnim(this)
{
	flags |= OBJ_SORTED | OBJ_BILLBOARD | OBJ_BILLBOARD_Y;
	scale = 2.0f;
	radius = 2000.0f;
	stateAnim.setState(&RainCloud::s_wait);
	anim = &stateAnim;
	float sample = rand() & 255;
	sample *= 0.001953125f;
	animSpeed = 0.5 + sample;
	active = true;
	sun->visible = true;
}

void RainCloud::s_wait()
{
	if (shape->checkLoad()) {
		stateAnim.setState(&RainCloud::s_norm);
	}
}

void RainCloud::s_norm()
{
	stateAnim.play(0, animSpeed);
}

void RainCloud::s_die()
{
	stateAnim.play(1, 0.5f);
	stateAnim.setNext(&RainCloud::s_dead);
}

void RainCloud::s_dead()
{
	active = false;
	flags &= ~OBJ_ACTIVE;
	stateAnim.stop();
}

void RainCloud::update()
{
	stateAnim.update();
	vel.x = 0.0f;
	vel.y = 0.0f;
	vel.z = 0.0f;
	simpleUpdate();
}

Rain::Rain(Town* origin, Vector3& position) : Object('disR')
{
	town = origin;
	town->refs++;
	pos = position;
	friction2 = 0.0f;
	friction = 0.05f;
	flags &= ~(OBJ_RIPPLES | OBJ_LANDING_FX);
	damage = 0;
	lifetime = 0;
	for (int i = 0; i < 10; i++) {
		clouds[i] = new RainCloud;
	}
	update();
}

static inline void scatterCloud(Random& random, Vector3& p, const Vector3& center)
{
	int dx = random.offset();
	p.x += dx;
	int dz = random.offset();
	p.z += dz;
	float height = 200.0f;
	p.y = center.y;
	p.y += height;
}

void Rain::update()
{
	sndMgr->loopFX(0x8E, this);
	if (lifetime == 420) {
		vel = town->pos;
		vel -= pos;
		vel.normalize();
	}
	if (dosh->distFrom(this) < 500.0f && dosh->vel.y > 2.0f) {
		damage++;
	}
	pos.y = groundY;
	if (pos.y <= water->level) {
		if (!(rand() & 1)) {
			Random random;
			Vector3 splash = pos;
			int dx = random.offset();
			splash.x += dx;
			int dz = random.offset();
			splash.z += dz;
			if (map->getHeight(splash.x, splash.z, 0) <= water->level) {
				effMgr->add(5, splash, 0.2f, 0);
			}
#ifdef TARGET_PC
			Vector3 velocity(0.0f, -100.0f, 0.0f);
			waterSplash->add(splash, velocity, 50.0f);
#else
			waterSplash->add(splash, Vector3(0.0f, -100.0f, 0.0f), 50.0f);
#endif
		}
		pos.y = water->level;
	}
	Random random(0x12345678);
	rand();
	for (int i = 0; i < 10; i++) {
		Vector3 cloudPos = pos;
		scatterCloud(random, cloudPos, pos);
		clouds[i]->moveTo(cloudPos);
	}
	if (groundY > 0.0f) {
		map->moveVertex(pos.x, pos.z, -1.0f);
	}

	int fading = damage / 30;
	if (lifetime > 3600) {
		fading = 10;
	} else {
		lifetime++;
	}
	if (fading) {
		if (fading > 5) {
			fading = 10;
		}
		for (int i = 0; i < fading; i++) {
			if (clouds[i]->active) {
				clouds[i]->stateAnim.setState(&RainCloud::s_die);
			}
		}
		int active = 0;
		for (int i = 0; i < 10; i++) {
			if (clouds[i]->active) {
				active++;
			}
		}
		if (!active) {
			sun->visible = false;
			kill();
			for (int i = 0; i < 10; i++) {
				clouds[i]->kill();
			}
			sndMgr->stopFX(0x8E);
		}
	}
	simpleUpdate();
}

Volcano::Volcano(Vector3& position) : Object('disV')
{
	viewDist = 10000.0f;
	pos = position;
	terrainColour = 0;
	heat = 0;
	buildup = 1800;
	eruptionTimer = buildup;
	lifetime = 7200;
	effectScale = 0.1f;
	for (int i = 0; i < 4; i++) {
		smoke[i] = 0;
	}
	smokeMgr->add(pos, 30, 3);
	sun->visible = true;
	update();
}

static inline float horizontalDistance(Vector3& a, Vector3& b)
{
	float dx = a.x - b.x;
	float dz = a.z - b.z;
#ifdef TARGET_PC
	return std::sqrt(dx * dx + dz * dz);
#else
	return std::sqrtf(dx * dx + dz * dz);
#endif
}

void Volcano::update()
{
	int effectValue;
	float distance = horizontalDistance(pos, dosh->pos);
	if (distance < 4000.0f) {
		effectValue = distance / 130.0f;
		if (effectValue < 20) {
			effectValue = 20;
		}
		if (rand() % effectValue == 0) {
			sys->getController(0)->setRumble(1, 5);
		}
	}
	if (lifetime > 1800) {
		heat++;
	} else {
		heat--;
	}
	if (heat > 1800) {
		heat = 1800;
	}
	if (heat < 0) {
		heat = 0;
	}
	int tint = heat / 257;
	if (tint != terrainColour) {
		terrainColour = tint;
		effectValue = terrainColour + 7;
		int vertex = map->getVertex(pos.x, pos.z);
		if (vertex > 0) {
			map->colourVertex(vertex, 3, effectValue, 1);
		}
	}

	effectScale += 0.001;
	int effectMask;
	float scatter;
	if (effectScale < 3.0f) {
		effectMask = 7;
		scatter = 200.0f;
	} else {
		effectMask = 31;
		scatter = 200.0f;
	}
	if (!(rand() & effectMask)) {
		if (effectScale > 4.0f) {
			effectScale = 4.0f;
		}
		float x = rand() % (int)scatter - (int)scatter / 2;
		float z = rand() % (int)scatter - (int)scatter / 2;
		Vector2 offset(x, z);
		Vector3 effect(offset.x + pos.x, pos.y, offset.y + pos.z);
		effect.y = map->getHeight(effect.x, effect.z, 0);
		effMgr->add(15, effect, effectScale, 0);
		effMgr->add(8, effect, 2.0f * effectScale, 0);
	}

	if (lifetime > 0) {
		lifetime--;
		sndMgr->loopFX(0x8F, this);
		light.initFireLight(pos);
		lightMgr->addLight(&light);
		if (buildup) {
			buildup--;
			float angle = randomAngle();
			float s = sinf(angle);
			Vector2 offset;
			offset.x = 500.0f * -s;
			offset.y = 500.0f * cosf(angle);
			map->moveVertex(offset.x + pos.x, offset.y + pos.z, 3.0f);
			if (!buildup) {
				for (int i = 0; i < 4; i++) {
					smoke[i] = smokeMgr->add(pos, 30 + lifetime / 60, 0);
				}
				effectScale = 4.0f;
			}
		} else {
			Object* nearby[32];
			int count = objMgr->findClosest(pos, 600.0f, "****", nearby, 32);
			for (int i = 0; i < count; i++) {
				Object* other = nearby[i];
				if (other->flags2 && !(other->viewDist >= 10000.0f) && !other->held && other != this && !other->isType("rok1")) {
					Vector3 force = other->pos;
					force -= pos;
					float dist = force.length();
					if (dist > 0.0f && dist < 600.0f) {
						force.scale(5.0f * (1.0f / dist));
						force.y = (600.0f - dist) / 20.0f;
						other->applyForce(force, this);
					}
				}
			}
		}
		if (eruptionTimer) {
			eruptionTimer--;
		} else {
			Random random;
			sndMgr->playFX(0xA5, false, this);
			Object* rock = map->createObject('rok1', pos.x, pos.z);
			float angle = randomAngle();
			float sine = sinf(angle);
			float cosine = cosf(angle);
			Vector2 velocity(10.0f * -sine, 10.0f * cosine);
			rock->vel.x = velocity.x;
			rock->vel.z = velocity.y;
			rock->vel.y = 20.0f + 10.0f * ((random.next() & 65535) / 65536.0f);
			rock->pos.y += 2.0f * rock->yOffset;
			rock->Node::initGfx();
			eruptionTimer = (random.next() & 15) + 10;
		}
	} else {
		sndMgr->stopFX(0x8F);
		sun->visible = false;
		kill();
	}
	simpleUpdate();
}

Rock::Rock() : Object('rok1'), stateAnim(this)
{
	flags2 = 8;
	friction2 = 0.003f;
	friction3 = 100.0f;
	flags |= OBJ_SHADOW;
	rotation.x = 0.0f;
	rotation.y = 0.0f;
	rotation.z = 0.0f;
	rotation.w = 1.0f;
	anim = &stateAnim;
}

void Rock::initGfx(Gfx&)
{
	scale = 1.0f + (id & 255) / 64.0f;
	yOffset = 25.0f * scale;
	viewDist = 40.0f * scale;
	setRadius(yOffset);
	radius = yOffset;
}

static inline void turnRock(Quaternion& rotation, Vector3& axis, float angle)
{
	Quaternion turn;
	C_QUATRotAxisRad(&turn, &axis, angle);
	PSQUATMultiply(&turn, &rotation, &rotation);
}

void Rock::update()
{
	if (blockActive) {
		friction = 0.01f;
		if (pos.y < water->level) {
			friction *= 2.0f;
		}
		Vector3 motion(vel.x, 0.0f, vel.z);
		float length = motion.length();
		if (length > 0.001) {
			Vector3 axis;
			Vector3 direction = motion;
			direction.normalize();
			Vector3 up(0.0f, 1.0f, 0.0f);
			PSVECCrossProduct(&direction, &up, &axis);
			turnRock(rotation, axis, -length * (0.04 / scale));
			if (onGround && (flags & OBJ_ON_SCREEN) && pos.y > water->level && length > 5.0f && !(rand() & 15)) {
				effMgr->add(10, pos, scale / 2.0f, 0);
			}
		}
		stateAnim.update();
		if (mapBlockIdx == -1) {
			kill();
		}
		Object::update();
	}
}

float Rock::applyForce(Vector3 force, Object* other)
{
	float impulse = Object::applyForce(force, other);
	if (onGround) {
		float threshold = 3.0f;
		if (pos.y < water->level) {
			threshold = 1.0f;
		}
		if (impulse > threshold) {
			stateAnim.setState(&Rock::s_die);
		}
	}
	return impulse;
}

void Rock::s_die()
{
	rotation.x = 0.0f;
	rotation.y = 0.0f;
	rotation.z = 0.0f;
	rotation.w = 1.0f;
	flags &= ~OBJ_SHADOW;
	setShape('rok2', false);
	if (shape->checkLoad()) {
		stateAnim.play(0, 2.0f);
		stateAnim.setNext(&Rock::s_dead);
	}
}

void Rock::s_dead()
{
	kill();
	flags &= ~OBJ_ACTIVE;
}

static inline void rotateRock(Matrix& mtx, Quaternion& rotation)
{
	Matrix orient;
	PSMTXQuat(orient.m, &rotation);
	PSMTXConcat(mtx.m, orient.m, mtx.m);
}

void Rock::genMatrix()
{
	mtx.identity();
	mtx.translate(Vector3(pos.x, pos.y + yOffset, pos.z));
	rotateRock(mtx, rotation);
	mtx.rotate('x', -1.5705f);
	mtx.translate(Vector3(0.0f, 0.0f, -yOffset));
	mtx.scale(scale);
}

Fire::Fire(Vector3& position, Town* town) : Object('disF')
{
	flags2 = 0;
	collisionMask = 0;
	pos = position;
	smoke = smokeMgr->add(pos, 300, 3);
	flame = smokeMgr->add(pos, 300, 1);
	sun->visible = true;
	vel = town->pos;
	vel -= pos;
	if (vel.length() > 1.0f) {
		vel.normalize();
		vel.scale(1.0f);
	}
	lifetime = 5400;
	update();
}

void Fire::update()
{
	simpleUpdate();
	if (smoke >= 0) {
		smokeMgr->set(smoke, pos);
	}
	if (flame >= 0) {
		smokeMgr->set(flame, pos);
	}
	sndMgr->loopFX(0x91, this);
	lifetime--;
	if (distFrom(dosh) < 200.0f && dosh->moveSpeed > 10.0f) {
		lifetime -= 5;
	}
	if (lifetime < 0) {
		lifetime = 0;
	}
	if (!lifetime || pos.y <= water->level || smoke == -1 || flame == -1) {
		sun->visible = false;
		if (smoke >= 0) {
			smokeMgr->stop(smoke);
		}
		if (flame >= 0) {
			smokeMgr->stop(flame);
		}
		kill();
		sndMgr->stopFX(0x91);
	} else {
		light.initFireLight(pos);
		lightMgr->addLight(&light);
		if (isEvery(1)) {
			Object* nearby[32];
			float reach = 300.0f;
			int count = objMgr->findClosest(pos, reach, "****", nearby, 32);
			for (int i = 0; i < count; i++) {
				if (!nearby[i]->held) {
					nearby[i]->procEvent(EVT_FIRE);
				}
			}
		}
	}
}

Fire::~Fire()
{
}
