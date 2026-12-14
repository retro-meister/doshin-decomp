#include <stdlib.h>
#include "Kyojin/norty.hpp"
#include "Kyojin/town.hpp"
#include "Kyojin/human.hpp"
#include "Kyojin/dosh.hpp"
#include "Kyojin/map.hpp"
#include "Kyojin/water.hpp"
#include "Kyojin/musyxmgr.hpp"

Norty::Norty(int t, Town* h, Town* tg, Vector3& p) : Biped(t), stateAnim(this)
{
	home = h;
	target = tg;
	home->refs++;
	target->refs++;
	char buf[8];
	dead = false;
	scale = (rand() & 63) + 100;
	if (type == 'nou2') {
		scale *= 3.0f;
	}
	setRadius(0.5 * scale);
	radius = scale;
	walkSpeed = 0.0f;
	walkAnimSpeed = 0.0015f;
	turnSpeed = 0.1f;
	anim = &stateAnim;
	mode = 2;
	flags |= OBJ_SHADOW;
	flags &= ~OBJ_LANDING_FX;
	waitCount = 600;
	stateAnim.setState(&Norty::s_wait);
	timer = 5400;
	flags2 = 8;
	quiet = false;
	moveTo(p);
}

void Norty::update()
{
	if (onGround && rotX > 0.0f) {
		rotX = 0.0f;
	}
	viewDist = scale / 2.0f;
	if (pos.y < water->level - 50.0f) {
		if (!quiet) {
			sndMgr->playFX(0x9B, true, this);
		}
		vel.y -= gravity;
		if (vel.y < 1.0f) {
			vel.y += 2.0;
		}
		waterTime++;
		if (waterTime > 180 && scale > 20.0f) {
			scale *= 0.98f;
		}
	} else {
		waterTime = 0;
	}
	if (walkSpeed < 0.0007f) {
		walkSpeed += 0.000001f;
	}
	timer--;
	if (timer < 0) {
		timer = 0;
	}
	sun->visible = true;
	if (timer == 0) {
		if (!dead) {
			sndMgr->playFX(0x9D, true, this);
			home->allGive(pos, 1);
			dead = true;
		}
		stateAnim.setState(&Norty::s_die);
	}
	if (pos.y <= groundY) {
		if (!quiet) {
			sndMgr->playFX(0x9A, true, this);
		}
		vel.y += 15.0f;
	}
	if (heldObj) {
		heldObj->checkMagic();
		doShapeTick();
		shape->buildMatrices(&mtx);
		char buf[32];
		Vector3 a;
		shape->getBoneMtx(3)->getPos(a);
		Vector3 b;
		shape->getBoneMtx(7)->getPos(b);
		holdPos = a;
		holdPos += b;
		holdPos.scale(0.5f);
		heldObj->pos = holdPos;
	}
	Human::scareCloseTo(pos, 500.0f, this);
	quiet = false;
	Biped::update();
}

float Norty::applyForce(Vector3 f, Object* o)
{
	float r = Object::applyForce(f, o);
	if (o->isType("dos*|shck")) {
		sndMgr->playFX(0x9C, false, this);
		dropTree();
		if (dosh->angry) {
			if (type == 'nou1') {
				timer = 0;
			} else {
				timer -= 60;
			}
		}
	}
	if (vel.y < 15.0f) {
		vel.y += 10.0f;
	}
	return r;
}

void Norty::s_wait()
{
	if (shape->checkLoad()) {
		if (waitCount == 0) {
			if (type == 'nou2') {
				stateAnim.setState(&Norty::s_destroy1);
			} else {
				stateAnim.setState(&Norty::s_findTree);
			}
		} else {
			waitCount--;
		}
	}
}

void Norty::s_pickup()
{
	stopWalk();
	if (onGround) {
		quiet = true;
		vel.y = 0.0f;
		pos.y = groundY;
		stateAnim.play(4, 1.0f);
		stateAnim.setNext(&Norty::s_returnTree);
		if (stateAnim.mFrame > 50.0f && !heldObj) {
			Object* t = objMgr->findClosest(pos, 300.0f, 'tr**', 0);
			if (t && !t->held && t->onGround && t->pickup()) {
				heldObj = t;
				heldObj->held = true;
				t->flags2 |= 0x8000;
				seed = rand();
			}
		}
	}
}

void Norty::s_drop()
{
	stopWalk();
	stateAnim.play(5, 1.0f);
	stateAnim.setNext(&Norty::s_die);
	if (stateAnim.mFrame > 20.0f) {
		dropTree();
	}
}

void Norty::s_returnTree()
{
	if (!heldObj) {
		stateAnim.setState(&Norty::s_findTree);
	} else {
		stateAnim.play(2, 1.0f);
		if (walkTo(target, 2000.0f, true) < 200.0f) {
			stateAnim.setState(&Norty::s_drop);
		}
	}
}

void Norty::s_findTree()
{
	Object* t = objMgr->findClosest(home->pos, 5000.0f, 'tr**', 0);
	stateAnim.play(2, 1.0f);
	if (t) {
		if (walkTo(t, 0.0f, true) < 200.0f) {
			stateAnim.setState(&Norty::s_pickup);
		}
	} else {
		stateAnim.setState(&Norty::s_scare);
	}
}

void Norty::s_scare()
{
	Object* h = objMgr->findClosest(home->pos, 5000.0f, "man*|wom*", 0);
	stateAnim.play(2, 1.0f);
	if (h) {
		if (walkTo(h, 0.0f, true) < 100.0f) {
			stateAnim.setNext(&Norty::s_die);
		}
	} else {
		stateAnim.setState(&Norty::s_findTree);
	}
}

void Norty::s_destroy1()
{
	Object* b = objMgr->findClosest(home->pos, 5000.0f, buildTypes, 0);
	bool lost = true;
	if (b && walkTo(b, 0.0f, true) > 200.0f) {
		lost = false;
	}
	if (lost) {
		stateAnim.setState(&Norty::s_destroy2);
	}
	stateAnim.play(2, 1.0f);
}

void Norty::s_destroy2()
{
	Object* h = objMgr->findClosest(home->pos, 5000.0f, "man*|wom*", 0);
	bool lost = true;
	if (h && ((Human*)h)->isDead()) {
		h = 0;
	}
	if (h) {
		walkTo(h, 0.0f, true);
		lost = false;
	}
	if (lost) {
		stateAnim.setState(&Norty::s_destroy1);
	}
	stateAnim.play(2, 1.0f);
}

void Norty::s_die()
{
	char buf[8];
	sun->visible = false;
	dropTree();
	dead = true;
	stateAnim.play(2, 1.0f);
	rotY += 0.1;
	vel.y += 0.1 - gravity;
	if (pos.y > 8000.0f) {
		if (home && target) {
			home->refs--;
			target->refs--;
			home = target = 0;
		}
		kill();
	}
}
