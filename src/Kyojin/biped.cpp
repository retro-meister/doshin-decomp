#include <math.h>
#include <stdlib.h>
#include "Kyojin/anim.hpp"
#include "Kyojin/biped.hpp"
#include "Kyojin/camera.hpp"
#include "Kyojin/map.hpp"

#define PI 3.141592653589793

Biped::Biped(unsigned int type) : Object(type)
{
	scale = 5.0f;
	target.x = 0.0f;
	target.y = 0.0f;
	target.z = 0.0f;
	pos.x = 0.0f;
	pos.y = 0.0f;
	pos.z = 0.0f;
	vel.x = 0.0f;
	vel.y = 0.0f;
	vel.z = 0.0f;
	front.x = 0.0f;
	front.y = 0.0f;
	front.z = 1.0f;
	side.x = 1.0f;
	side.y = 0.0f;
	side.z = 0.0f;
	moveVec.x = 0.0f;
	moveVec.y = 0.0f;
	moveVec.z = 0.0f;
	unused1D4 = -1;
	useStrideScale = 0;
	unused1E0 = 0.0f;
	strideScale = 0.0f;
	walkSpeed = 0.01f;
	turnSpeed = 0.08f;
	walkAnimSpeed = 0.03f;
	friction = 1.0f;
	friction2 = 0.0f;
	friction3 = 1000.0f;
	camFront.x = 0.0f;
	camFront.y = 0.0f;
	camFront.z = 1.0f;
	camSide.x = 1.0f;
	camSide.y = 0.0f;
	camSide.z = 0.0f;
	controller = &ctrl;
	heldObj = 0;
	mode = 1;
	waterCount = 0;
	stopped = 0;
	seed = rand();
	moveSpeed = 0.0f;
	airControl = 0;
}

void Biped::setDefaultFriction()
{
	friction = 1.0f;
	friction2 = 0.0f;
	friction3 = 1000.0f;
}

void Biped::stopWalk()
{
	controller->stickY = 0;
	controller->stickX = 0;
}

int Biped::checkWater()
{
	int res = 0;
	Vector3 s = side;
	s.scale(100.0f);
	Vector3 f = front;
	f.scale(200.0f);
	Vector3 p = pos;
	p += f;
	p += s;
	if (map->inWater(p.x, p.z)) {
		res |= 1;
	}
	p -= s;
	p -= s;
	if (map->inWater(p.x, p.z)) {
		res |= 2;
	}
	if (res) {
		if (waterCount < 10) {
			waterCount++;
		}
	} else {
		if (waterCount > 0) {
			waterCount--;
		}
	}
	return res;
}

bool Biped::faceTo(Object* obj, float rate, bool behind)
{
	Vector3 d = obj->pos;
	d -= pos;
	float dist = d.length();
	if (dist > 0.01) {
		d.scale(1.0 / dist);
		if (!behind && d.dot(front) < 0.0f) {
			return false;
		}
		float s = d.dot(side);
		rotY += s * rate;
	}
	return true;
}

float Biped::walkTo(Vector3& p, bool noWater)
{
	Vector3 d = p;
	target = d;
	d -= pos;
	d.y = 0.0f;
	float dist = d.length();
	int water = 0;
	if (!noWater) {
		water = checkWater();
	}
	if (water) {
		if (water == 3) {
			controller->stickY = 20;
		} else {
			controller->stickY = 50;
		}
		if (water & 1) {
			controller->stickX = -50;
		}
		if (water & 2) {
			controller->stickX = 50;
		}
		return dist;
	}
	if (dist > 0.01) {
		d.scale(1.0 / dist);
		float s = d.dot(side);
		if (d.dot(front) < 0.0f) {
			s = 1.0f;
		}
		controller->stickY = 50;
		controller->stickX = 50.0f * s;
	}
	return dist;
}

float Biped::walkTo(Object* obj, float radius, bool noWater)
{
	u32 z = seed;
	u32 w = seed;
	u32 value = ((z = 36969 * (z & 65535) + (z >> 16)) << 16) +
	            (w = 18000 * (w & 65535) + (w >> 16));
	u32 phase = value & 65535;
	float sample = phase;
	float ang = sample * (2.0 * PI / 65536.0);
	return walkToAt(obj, radius, ang, noWater);
}

float Biped::walkTo(Object* obj, float radius, float ang, bool noWater)
{
	float dx = 0.0f;
	float dz = 0.0f;
	if (radius > 0.0f) {
		float s = sin(ang);
		dx = radius * -s;
		float c = cos(ang);
		dz = radius * c;
	}
	Vector3 p = obj->pos;
	p.x += dx;
	p.z += dz;
	return walkTo(p, noWater);
}

float Biped::walkFrom(Vector3& p)
{
	Vector3 d = p;
	d -= pos;
	float dist = d.length();
	if (dist > 0.01) {
		d.scale(-1.0 / dist);
		float s = d.dot(side);
		if (d.dot(front) < 0.0f) {
			s = 1.0f;
		}
		controller->stickX = 50.0f * s;
	}
	controller->stickY = 90;
	return dist;
}

Vector3 Biped::getMoveVector()
{
	Vector3 s;
	Vector3 f;
	Vector3 move;
	float sx = controller->stickX;
	float sy = controller->stickY;
	switch (mode) {
	case 0:
		s = side;
		f = front;
		sy = 20.0f;
		sx = 0.0f;
		break;
	case 1:
		doshCam->view.getZAxis(camFront);
		doshCam->view.getXAxis(camSide);
		s = camSide;
		f = camFront;
		f.scale(-1.0f);
		break;
	case 2:
		s = side;
		f = front;
		break;
	}
	s.y = 0.0f;
	f.y = 0.0f;
	s.normalize();
	f.normalize();
	s.scale(sx);
	f.scale(sy);
	move = f;
	move += s;
	return move;
}

void Biped::turnTo(Vector3 dir, float mag)
{
	if (mag > 0.0f) {
		float h = mag;
		h *= 0.5f;
		float t = h;
		if (t > 1.0f) {
			t = 1.0f;
		}
		dir.scale(1.0 / mag);
		float s = dir.dot(side);
		float f = dir.dot(front);
		float r = t * (s * turnSpeed);
		if (f < -0.0) {
			r *= 1.0f + f;
		}
		if (f < 0.0f) {
			mag = -mag;
		}
		rotY += r;
		if (heldObj) {
			heldObj->rotY += r;
		}
		turn = mag * walkAnimSpeed;
	} else {
		turn = 0.0f;
	}
}

void Biped::update()
{
	unused1E0 = 0.0f;
	float base = walkSpeed;
	float mult = scale;
	float spd = base * mult;
	float fric = friction;
	if (useStrideScale) {
		spd *= strideScale;
	}
	Vector3 move;
	if (stopped) {
		move.x = 0.0f;
		move.y = 0.0f;
		move.z = 0.0f;
	} else {
		move = getMoveVector();
	}
	moveSpeed = move.length();
	if (moveSpeed > 0.0f) {
		if (!onGround && airControl) {
			vel.x = 0.0f;
			vel.z = 0.0f;
			fric = 1.0f;
		}
		if (onGround || airControl || inWater) {
			Vector3 v = move;
			v.scale(spd * fric);
			vel.x += v.x;
			vel.z += v.z;
		}
	}
	if (mode == 3) {
		moveSpeed = vel.length();
		turnTo(vel, moveSpeed);
	} else {
		turnTo(move, moveSpeed);
	}
	anim->update();
	moveVec = move;
	Object::update();
}
