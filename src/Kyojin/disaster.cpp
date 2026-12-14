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

extern "C" void C_QUATRotAxisRad(Quaternion*, Vec*, float);
extern "C" void PSQUATMultiply(Quaternion*, Quaternion*, Quaternion*);
Material Tornado::mat;
Material Rain::mat;

static inline unsigned int nextRandom(unsigned int& z, unsigned int& w)
{
	return ((z = 36969 * (z & 65535) + (z >> 16)) << 16) +
	       (w = 18000 * (w & 65535) + (w >> 16));
}

Tornado::Tornado(Town* origin, Vector3& position) : Object('disT'), stateAnim(this)
{
	town = origin;
	town->_10++;
	pos = position;
	wait = 180;
	vel.x = 1.0f;
	vel.y = 0.0f;
	vel.z = 1.0f;
	viewDist = 3000.0f;
	radius = 2000.0f;
	flags |= 0x42;
	friction2 = 0.0f;
	friction = 0.05f;
	shape->material = &mat;
	mat.mode = 3;
	mat.blend = 6;
	mat.flags = 0x12;
	mat.type = 2;
	lifetime = 0;
	char pad[8];
	float angle = rand() & 4095;
	heading = angle * 0.0015339807878856412;
	scale = 10.0f;
	damage = 0;
	flags2 = 8;
	_D4 = 0;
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
	flags &= ~8;
	if (wait) {
		wait--;
	}
	if (!wait && shape->checkLoad()) {
		stateAnim.setState(&Tornado::s_appear);
	}
}

void Tornado::s_appear()
{
	flags |= 8;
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
		if (distFrom(town) > 100.0f) {
			char padSteering[4];
			Vector3 toTown = Vector3(town->pos);
			char padTown[4];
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
		if (vel.length() < 2.0f) {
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

void Tornado::s_dead()
{
	char pad[8];
	if (town) {
		town->allGive(pos, 1);
		town->_10--;
		town = 0;
	}
	sndMgr->stopFX(0x92);
	flags &= ~8;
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
	flags |= 0x302;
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
	flags &= ~8;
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
	town->_10++;
	pos = position;
	friction2 = 0.0f;
	friction = 0.05f;
	flags &= ~0xC00;
	damage = 0;
	lifetime = 0;
	for (int i = 0; i < 10; i++) {
		clouds[i] = new RainCloud;
	}
	update();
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
			char padUpper[12];
			unsigned int w = rand();
			unsigned int z = w;
			Vector3 splash = pos;
			char padSplash[16];
			splash.x += (int)(nextRandom(z, w) & 255) - 128;
			splash.z += (int)(nextRandom(z, w) & 255) - 128;
			if (map->getHeight(splash.x, splash.z, 0) <= water->level) {
				effMgr->add(5, splash, 0.2f, 0);
			}
			waterSplash->add(splash, Vector3(0.0f, -100.0f, 0.0f), 50.0f);
			struct SplashVelocityPadding {
				SplashVelocityPadding() {}
				char pad[28];
			};
			(void)SplashVelocityPadding();
		}
		pos.y = water->level;
	}
	unsigned int w = 0x12345678;
	unsigned int z = 0x12345678;
	rand();
	for (int i = 0; i < 10; i++) {
		Vector3 cloudPos = pos;
		cloudPos.x += (int)(nextRandom(z, w) & 255) - 128;
		cloudPos.z += (int)(nextRandom(z, w) & 255) - 128;
		cloudPos.y = pos.y;
		cloudPos.y += 200.0f;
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
	char pad[16];
	viewDist = 10000.0f;
	pos = position;
	terrainColour = 0;
	heat = 0;
	buildup = 1800;
	eruptionTimer = buildup;
	lifetime = 7200;
	effectScale = 0.1f;
	smoke[0] = 0;
	smoke[1] = 0;
	smoke[2] = 0;
	smoke[3] = 0;
	smokeMgr->add(pos, 30, 3);
	sun->visible = true;
	update();
}

static inline float horizontalDistance(Vector3& a, Vector3& b)
{
	float dx = a.x - b.x;
	float dz = a.z - b.z;
	return std::sqrtf(dx * dx + dz * dz);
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
		char padEffect[8];
		Vector3 effect(x + pos.x, pos.y, z + pos.z);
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
			float sample = rand() & 4095;
			float angle = sample * 0.0015339807878856412;
			float s = sinf(angle);
			float x = 500.0f * -s;
			float z = 500.0f * cosf(angle);
			map->moveVertex(x + pos.x, z + pos.z, 3.0f);
			if (!buildup) {
				for (int i = 0; i < 4; i++) {
					smoke[i] = smokeMgr->add(pos, 30 + lifetime / 60, 0);
				}
				effectScale = 4.0f;
			}
		} else {
			char padNearby[8];
			Object* nearby[32];
			int count = objMgr->findClosest(pos, 600.0f, "****", nearby, 32);
			for (int i = 0; i < count; i++) {
				Object* other = nearby[i];
				if (other->flags2 && !(other->viewDist >= 10000.0f) && !other->held && other != this && !other->isType("rok1")) {
					Vector3 force = other->pos;
					char padForce[16];
					force -= pos;
					float dist = force.length();
					if (dist > 0.0f && dist < 600.0f) {
						force.scale(5.0f * (1.0f / dist));
						force.y = (600.0f - dist) / 20.0f;
						other->applyForce(force, this);
						struct EruptionForcePadding {
							EruptionForcePadding() {}
							char pad[32];
						};
						(void)EruptionForcePadding();
					}
				}
			}
		}
		if (eruptionTimer) {
			eruptionTimer--;
		} else {
			unsigned int w = rand();
			unsigned int z = w;
			sndMgr->playFX(0xA5, false, this);
			Object* rock = map->createObject('rok1', pos.x, pos.z);
			float sample = rand() & 4095;
			float angle = sample * 0.0015339807878856412;
			float x = sinf(angle);
			float vz = cosf(angle);
			rock->vel.x = 10.0f * -x;
			rock->vel.z = 10.0f * vz;
			rock->vel.y = 20.0f + 10.0f * ((nextRandom(z, w) & 65535) / 65536.0f);
			rock->pos.y += 2.0f * rock->yOffset;
			rock->Node::initGfx();
			eruptionTimer = (nextRandom(z, w) & 15) + 10;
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
	flags |= 0x20;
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

void Rock::update()
{
	if (_F3) {
		friction = 0.01f;
		if (pos.y < water->level) {
			friction *= 2.0f;
		}
		float motionX = vel.x;
		float motionZ = vel.z;
		Vector3 motion(motionX, 0.0f, motionZ);
		char padMotion[4];
		float length = motion.length();
		if (length > 0.001) {
			Vector3 axis;
			Vector3 direction = motion;
			direction.normalize();
			Vector3 up(0.0f, 1.0f, 0.0f);
			PSVECCrossProduct(&direction, &up, &axis);
			char padTurn[4];
			Quaternion turn;
			C_QUATRotAxisRad(&turn, &axis, -length * (0.04 / scale));
			PSQUATMultiply(&turn, &rotation, &rotation);
			if (onGround && (flags & 0x10) && pos.y > water->level && length > 5.0f && !(rand() & 15)) {
				effMgr->add(10, pos, scale / 2.0f, 0);
			}
		}
		stateAnim.update();
		if (_C8 == -1) {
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
	flags &= ~0x20;
	setShape('rok2', false);
	if (shape->checkLoad()) {
		stateAnim.play(0, 2.0f);
		stateAnim.setNext(&Rock::s_dead);
	}
}

void Rock::s_dead()
{
	kill();
	flags &= ~8;
}

void Rock::genMatrix()
{
	char padUpper[24];
	Matrix trans;
	Matrix orient;
	Matrix tilt;
	Matrix offset;
	Matrix size;
	char padLower[16];
	mtx.identity();
	float height = pos.y + yOffset;
	PSMTXTrans(trans.m, pos.x, height, pos.z);
	PSMTXConcat(mtx.m, trans.m, mtx.m);
	PSMTXQuat(orient.m, &rotation);
	PSMTXConcat(mtx.m, orient.m, mtx.m);
	PSMTXRotRad(tilt.m, 'x', -1.5705f);
	PSMTXConcat(mtx.m, tilt.m, mtx.m);
	float shiftZ = -yOffset;
	float shiftY = 0.0f;
	float shiftX = shiftY;
	PSMTXTrans(offset.m, shiftX, shiftY, shiftZ);
	PSMTXConcat(mtx.m, offset.m, mtx.m);
	PSMTXScale(size.m, scale, scale, scale);
	PSMTXConcat(mtx.m, size.m, mtx.m);
}

Fire::Fire(Vector3& position, Town* town) : Object('disF')
{
	flags2 = 0;
	_D4 = 0;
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
					nearby[i]->procEvent(3);
				}
			}
		}
	}
}

Fire::~Fire()
{
}
