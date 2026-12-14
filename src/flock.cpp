#include <math.h>
#include <stdlib.h>
#include "Kyojin/flock.hpp"
#include "Kyojin/dosh.hpp"
#include "Kyojin/human.hpp"
#include "Kyojin/map.hpp"
#include "Kyojin/musyxmgr.hpp"
#include "Kyojin/sys.hpp"
#include "Kyojin/tree.hpp"
#include "Kyojin/txtstream.hpp"
#include "Kyojin/water.hpp"

static inline float distanceTo(Vector3& a, Vector3& b)
{
	return PSVECDistance(&a, &b);
}

static inline float planarSquare(Vector3& a, Vector3& b)
{
	float x = a.x - b.x;
	float z = a.z - b.z;
	return x * x + z * z;
}

static inline float planarDistance(Vector3& a, Vector3& b)
{
#ifdef TARGET_PC
	return std::sqrt(planarSquare(a, b));
#else
	return std::sqrtf(planarSquare(a, b));
#endif
}

static inline bool nearDosh(Vector3& at)
{
	if (distanceTo(at, dosh->pos) < 100.0f * dosh->scale && (dosh->angry || dosh->moveSpeed > 30.0f)) {
		return true;
	}
	return false;
}

inline void Bird::playFlight()
{
	if (anim) {
		float rate = speed / 5.0;
		if (speed > 0.1 && speed < 4.0f) {
			rate *= 5.0f;
		}
		if (rate < 0.1) {
			rate = 0.1f;
		}
		anim->play(0, rate);
	}
}

static inline void addBird(Tree* tree)
{
	tree->refs++;
}

static inline void removeBird(Tree* tree)
{
	tree->refs--;
}

inline void Bird::setTree(Tree* nextTree)
{
	if (tree) {
		removeBird(tree);
	}
	if ((tree = nextTree) != 0) {
		addBird(tree);
	}
}

FlockObj* FlockMgr::add(int kind, Vector3& position)
{
	switch (kind) {
	case 'bird':
		for (int i = 0; i < 32; i++) {
			if (!birds[i].type) {
				numBirds++;
				FlockObj* animal = &birds[i];
				animal->init(position, kind);
				return animal;
			}
		}
		break;
	case 'dolp':
		for (int i = 0; i < 10; i++) {
			if (!dolphins[i].type) {
				numDolphins++;
				FlockObj* animal = &dolphins[i];
				animal->init(position, kind);
				return animal;
			}
		}
		break;
	case 'fish':
		for (int i = 0; i < 16; i++) {
			if (!fish[i].type) {
				numFish++;
				FlockObj* animal = &fish[i];
				animal->init(position, kind);
				return animal;
			}
		}
		break;
	case 'anm1':
	case 'anm2':
	case 'anm3':
	case 'anm4':
	case 'anm5':
	case 'anm6':
	case 'anm7':
	case 'anm8':
	case 'anm9':
		for (int i = 0; i < 50; i++) {
			if (!cows[i].type) {
				numCows++;
				FlockObj* animal = &cows[i];
				animal->init(position, kind);
				return animal;
			}
		}
		break;
	default:
		sys->getLog(1)->printf("Bad flock type");
	}
	return 0;
}

FlockObj::FlockObj() : Object('fobj')
{
	viewDist = 1.0f;
	active = false;
	type = 0;
	speed = 0.0f;
	flags2 = 0x10;
	collisionMask = 0;
	setRadius(50.0f);
	gravity = 0.0f;
	limitDistance = false;
	maxDistance = 4000.0f;
	flags &= ~OBJ_KILL_BELOW;
	flags &= ~OBJ_VISIBLE;
}

void FlockObj::turnTo(Vector3& target, float rate)
{
	Vector3 delta = target;
	Vector3 bias = side;
	bias.scale(1.0f);
	delta += bias;
	delta -= pos;
	float length = delta.length();
	if (length > 0.01) {
		float turn;
		if (rate < 0.0f) {
			delta.scale(-1.0 / length);
			float sign = delta.dot(side);
			turn = std::fabs(delta.dot(front));
			if (sign < 0.0f) {
				turn = -turn;
			}
		} else {
			delta.scale(1.0 / length);
			turn = delta.dot(side);
			if (delta.dot(front) < 0.0f) {
				turn = 1.0f;
			}
		}
		rotY += turn * std::fabs(rate);
	}
	rotX = 0.0f;
}

void FlockObj::update()
{
	if (type) {
		if (limitDistance && planarDistance(dosh->pos, pos) > maxDistance && !held) {
			active = false;
		}
		if (!active || blockActive) {
			anim->update();
			vel.x = speed * sinf(rotY);
			vel.z = speed * cosf(rotY);
			if (0.0f == gravity) {
				vel.y *= 0.9;
			}
			if (mapBlockIdx == 0x40 && pos.y < -5000.0f) {
				active = false;
			}
			simpleUpdate();
			if (!active) {
				switch (type) {
				case 'bird':
					flockMgr->numBirds--;
					break;
				case 'dolp':
					flockMgr->numDolphins--;
					break;
				case 'fish':
					flockMgr->numFish--;
					break;
				case 'anm1':
				case 'anm2':
				case 'anm3':
				case 'anm4':
				case 'anm5':
				case 'anm6':
				case 'anm7':
				case 'anm8':
				case 'anm9':
					flockMgr->numCows--;
					break;
				}
				flags &= ~OBJ_VISIBLE;
				stop();
				map->removeObject(this);
				type = 0;
				flags &= ~OBJ_SAVED;
			}
		}
	}
}

Bird::Bird() : stateAnim(this)
{
	anim = &stateAnim;
	tree = 0;
	limitDistance = true;
	maxDistance = 10000.0f;
}

void Bird::stop()
{
	setTree(0);
}

void Bird::drop()
{
	if (!dosh->helpingBirds) {
		stateAnim.setState(&Bird::s_toDosh);
	}
}

float Bird::applyForce(Vector3 force, Object* other)
{
	timer = 240;
	stateAnim.setState(&Bird::s_flee);
	return Object::applyForce(force, other);
}

void Bird::s_flee()
{
#ifdef VERSION_PAL
	deadFish = false;
#endif
	if (speed < 10.0f) {
		speed += 0.2;
	}
	turnTo(dosh->pos, -0.05f);
	pos.y += 1.0f;
	if (timer-- == 0) {
		if (rand() & 1) {
			stateAnim.setState(&Bird::s_findFish);
		} else {
			stateAnim.setState(&Bird::s_nearTree);
		}
	}
	playFlight();
}

void Bird::s_rndTree()
{
	Tree* nextTree = (Tree*)objMgr->findRandom(pos, 10000.0f, "tr**");
	if (nextTree) {
		setTree(nextTree);
		timer = ((rand() & 31) + 30) * 60;
		stateAnim.setState(&Bird::s_flyTree);
	} else {
		setTree(0);
		timer = 600;
		stateAnim.setState(&Bird::s_flee);
	}
}

void Bird::s_nearTree()
{
	Tree* nextTree = (Tree*)objMgr->findClosest(pos, 5000.0f, "tr**", tree);
	if (nextTree) {
		setTree(nextTree);
		timer = ((rand() & 31) + 30) * 60;
		stateAnim.setState(&Bird::s_flyTree);
	} else {
		setTree(0);
		timer = 600;
		stateAnim.setState(&Bird::s_flee);
	}
}

void Bird::s_findFish()
{
	if (!carriedFish) {
		targetFish = (Fish*)objMgr->findRandom(pos, 5000.0f, "fish");
#ifdef VERSION_PAL
		if (targetFish) {
#else
		if (targetFish && !targetFish->held) {
#endif
			stateAnim.setState(&Bird::s_toFish);
			return;
		}
	}
	stateAnim.setState(&Bird::s_rndTree);
}

inline void Bird::approachFish()
{
	if (targetFish->groundY >= -50.0f) {
		stateAnim.setState(&Bird::s_pickup);
	} else {
		stateAnim.setState(&Bird::s_dive);
	}
}

void Bird::s_toFish()
{
	Vector3 target = targetFish->pos;
	target.y += 300.0f;
	if (target.y < 300.0f) {
		target.y = 300.0f;
	}
	if (flyTo(target) < 100.0f) {
#ifdef VERSION_PAL
		if (!targetFish->held) {
			approachFish();
		} else {
			stateAnim.setState(&Bird::s_findFish);
		}
	}
#else
		approachFish();
	}
	if (targetFish->held) {
		stateAnim.setState(&Bird::s_findFish);
	}
#endif
}

void Bird::s_pickup()
{
	gravity = -0.4f;
	stateAnim.play(0, 0.1f);
	if (onGround) {
		bool caught = catchFish();
		if (caught) {
			stateAnim.setState(&Bird::s_rndTree);
		} else {
			stateAnim.setState(&Bird::s_toFish);
		}
		gravity = 0.0f;
	}
}

void Bird::s_dive()
{
	gravity = -0.4f;
	stateAnim.play(0, 0.1f);
	if (rotX < 1.5707963267948966) {
		rotX += 0.05;
	}
	if (pos.y < water->level - 50.0f || onGround) {
		if (catchFish()) {
			stateAnim.setState(&Bird::s_rndTree);
		} else {
			stateAnim.setState(&Bird::s_toFish);
		}
		rotX = 0.0f;
		gravity = 0.0f;
	}
}

bool Bird::catchFish()
{
	if (!targetFish->held) {
		Vector3& fishPos = targetFish->pos;
		float catchRadius = 70.0f;
		float distance = planarDistance(pos, fishPos);
		if (distance < catchRadius) {
			carriedFish = targetFish;
			carriedFish->held = true;
			return true;
		}
	}
	return false;
}

void Bird::update()
{
	if (carriedFish) {
		carriedFish->pos = pos;
		carriedFish->pos.y -= 7.0f * scale;
		carriedFish->vel.y = 0.0f;
		carriedFish->rotY = rotY;
	}
	FlockObj::update();
}

void Bird::s_flyTree()
{
	if (!tree) {
		timer = 240;
		stateAnim.setState(&Bird::s_flee);
	} else if (!tree->isGenki()) {
		stateAnim.setState(&Bird::s_rndTree);
	} else {
#ifdef TARGET_PC
		Vector3 target = tree->bushPos();
		if (flyTo(target) < 50.0f) {
#else
		if (flyTo(tree->bushPos()) < 50.0f) {
#endif
			if (carriedFish) {
#ifdef VERSION_PAL
				deadFish = carriedFish->shapeId == 'fis0';
#endif
				carriedFish->held = false;
				carriedFish->active = false;
				carriedFish = 0;
			}
#ifdef VERSION_PAL
			if (tree->held && deadFish) {
				Vector3 spawn = tree->bushPos();
				Human* person = Human::create((rand() & 1) ? 'mang' : 'womg', spawn.x, spawn.z);
				if (person) {
					person->pos.y = spawn.y;
				}
				deadFish = false;
			}
#endif
			if (timer-- == 0 || !tree->isGenki()) {
#ifdef VERSION_PAL
				deadFish = false;
#endif
				if (rand() & 1) {
					stateAnim.setState(&Bird::s_findFish);
				} else {
					stateAnim.setState(&Bird::s_rndTree);
				}
			}
		}
	}
}

void Bird::s_toDosh()
{
	if (flyTo(dosh->birdHelpPos) < 20.0f) {
		dosh->helpingBirds++;
		timer = 0;
		stateAnim.setState(&Bird::s_helpDosh);
	}
	if (dosh->angry) {
		timer = 240;
		stateAnim.setState(&Bird::s_flee);
	}
	playFlight();
}

void Bird::s_helpDosh()
{
	bool done = false;
	if (timer++ > 3600) {
		done = true;
	}
	pos = dosh->birdHelpPos;
	Vector3 offset = dosh->vel;
	offset.scale(4.0f);
	if (offset.y < 0.0f) {
		offset.y = 0.0f;
	}
	pos += offset;
	rotY = dosh->rotY;
	if (dosh->birdFlightMode == 1) {
		speed = 2.0f;
	} else {
		speed = 1.0f;
	}
	dosh->airControl = true;
	if (dosh->angry) {
		done = true;
	}
	if (done) {
		if (!dosh->angry) {
			dosh->airControl = false;
		}
		if (dosh->helpingBirds) {
			dosh->helpingBirds--;
		}
		timer = 240;
		stateAnim.setState(&Bird::s_flee);
	}
	playFlight();
}

static inline float clampClimb(float climb)
{
	if (climb > 3.0f) {
		climb = 3.0f;
	}
	if (climb < -3.0f) {
		climb = -3.0f;
	}
	return climb;
}

float Bird::flyTo(Vector3& target)
{
	float distance = distanceTo(target, pos);
	float horizontal = planarDistance(pos, target);
	float rate = distance / 1000.0f;
	if (rate > 0.03) {
		rate = 0.03f;
	}
	turnTo(target, rate);

	float altitude = target.y;
	if (altitude - groundY < 100.0f) {
		altitude = 100.0f + groundY;
	}
	if (altitude < 0.0f) {
		altitude = 0.0f;
	}
	altitude += horizontal / 5.0f;
	if (altitude > 3000.0f) {
		altitude = 3000.0f;
	}
	float climb = (altitude - pos.y) / 100.0f;
	pos.y += clampClimb(climb);

	float targetSpeed = distance / 50.0f;
	if (targetSpeed > 5.0f) {
		targetSpeed = 5.0f;
	}
	if (speed > targetSpeed) {
		speed -= 0.1;
	}
	if (speed < targetSpeed) {
		speed += 0.1;
	}
	if (nearDosh(pos)) {
		timer = 240;
		stateAnim.setState(&Bird::s_flee);
	}
	playFlight();
	return distance;
}

void Bird::init(Vector3& position, int)
{
	active = true;
	timer = 0;
	type = 'bird';
	flags |= OBJ_VISIBLE;
	yOffset = 10.0f;
	rotY = (float)(rand() & 4095) * 0.0015339807878856412;
	setShape(type, false);
	scale = 5.0f;
#ifdef VERSION_PAL
	deadFish = false;
#endif
	carriedFish = 0;
	targetFish = 0;
	timer = 180;
	stateAnim.setState(&Bird::s_flee);
	moveTo(position);
}

Dolphin::Dolphin()
{
	limitDistance = false;
}

void Dolphin::init(Vector3& position, int kind)
{
	Fish::init(position, kind);
	flags |= OBJ_SAVED;
}

Fish::Fish() : stateAnim(this)
{
	anim = &stateAnim;
	limitDistance = true;
	maxDistance = 4000.0f;
}

void Fish::init(Vector3& position, int kind)
{
	active = true;
	type = kind;
	flags |= OBJ_VISIBLE;
#ifdef VERSION_PAL
	const int fishModels = 6;
	scale = 4.0f + (rand() & 127) / 127.0f;
#else
	const int fishModels = 5;
	scale = 2.0f + (rand() & 255) / 80.0f;
#endif
	yOffset = 6.0f * scale;
	radius = 12.0f * scale;

	unsigned int model;
	switch (kind) {
	case 'fish':
		model = ('fis0' & ~0xff) | (rand() % fishModels + '1');
		break;
	case 'dolp':
		model = 'fis7';
		break;
	default:
		sys->getLog(1)->printf("Bad fish");
	}
	setShape(model, false);
	rotY = (float)(rand() & 4095) * 0.0015339807878856412;
	timer = 0;
	fleeSpeed = 3.0f;
	fleeFrom = position;
	fleeTime = 300;
	stateAnim.setState(&Fish::s_flee);
	moveTo(position);
}

#ifdef VERSION_PAL
void Fish::beEaten()
{
	flags &= ~OBJ_SAVED;
	collisionMask = 0;
	speed = 0.0f;
	setShape('fis0', false);
	yOffset = 0.0f;
	stateAnim.setState(&Fish::s_beDead);
}

void Fish::s_beDead()
{
	if (pos.y > water->level) {
		gravity = -0.8f;
		return;
	}
	gravity = -0.08f;
	if (vel.y < -1.0f) {
		vel.y = -1.0f;
	}
}
#endif

void Fish::s_flee()
{
	timer++;
	if (!checkFlee(false) && timer > fleeTime) {
		stateAnim.setState(&Fish::s_startTurn);
	} else {
		turnTo(fleeFrom, -0.05f);
		doSwim(0.0f, fleeSpeed);
	}
}

bool Fish::checkFlee(bool checkDosh)
{
	Vector3 ahead;
	ahead = front;
	ahead.scale(600.0f);
	ahead += pos;
	float height = map->getHeight(ahead.x, ahead.z, 0);
	if (height > water->level - 50.0f) {
		fleeTime = 60;
		fleeSpeed = 3.0f;
		fleeFrom = ahead;
		return true;
	}
	if (checkDosh) {
		if (nearDosh(pos)) {
			fleeTime = 120;
			fleeSpeed = 6.0f;
			fleeFrom = dosh->pos;
			return true;
		}
	}
	return false;
}

void Fish::doSwim(float turn, float goal)
{
	gravity = 0.0f;
	if (checkFlee(true)) {
		timer = 0;
		stateAnim.setState(&Fish::s_flee);
	}
	rotY += turn;
	if (speed < goal) {
		speed += 0.05;
	} else if (speed > goal) {
		speed -= 0.05;
	}
	anim->play(0, speed / 5.0f);
	int depth = pos.y - water->level;
	if (depth > 0) {
		stateAnim.setState(&Fish::s_onGnd);
	} else if (depth > -50) {
		pos.y -= 0.2;
	}
}

void Fish::s_onGnd()
{
	if (pos.y > water->level) {
		gravity = -0.8f;
#ifdef VERSION_PAL
		speed = 0.1f;
#else
		speed = 0.5f;
#endif
		anim->play(0, 2.0f);
		if (onGround && !(rand() & 7)) {
			vel.y = 5.0f;
			rotY += 0.1 * ((float)(rand() & 4095) * 0.0015339807878856412 - 3.141592653589793);
		}
	} else {
		gravity = 0.0f;
		fleeTime = 120;
		fleeSpeed = 4.0f;
		fleeFrom = pos;
		stateAnim.setState(&Fish::s_flee);
	}
}

void Fish::s_startTurn()
{
	timer = (rand() & 127) + 50;
	turnSpeed = 0.01 * ((float)(rand() & 4095) * 0.0015339807878856412 - 3.141592653589793);
	climbSpeed = ((rand() & 255) - 127) / 256.0f;
	if (pos.y > water->level - 50.0f) {
		climbSpeed = -std::fabs(climbSpeed);
	}
	stateAnim.setState(&Fish::s_turn);
}

void Fish::s_straight()
{
	int choice = rand();
	float height = pos.y - water->level;
	if (!(choice & 4095) && height < -50.0f && height > -300.0f) {
		stateAnim.setState(&Fish::s_findFlower);
	} else if (!(choice & 255)) {
		stateAnim.setState(&Fish::s_startTurn);
	} else {
		doSwim(0.0f, 1.0f);
	}
}

void Fish::s_findFlower()
{
	Object* flower = objMgr->findClosest(pos, 2000.0f, 'flo3', 0);
	if (flower) {
		turnTo(flower->pos, 0.05f);
		doSwim(0.0f, 1.0f);
		if (planarDistance(pos, flower->pos) > 100.0f) {
			return;
		}
	}
	stateAnim.setState(&Fish::s_jump);
}

void Fish::s_jump()
{
	gravity = -0.8f;
	vel.y -= -1.6;
	if (pos.y > water->level) {
		stateAnim.setState(&Fish::s_jumpEnd);
	}
	rotX -= 0.1;
}

void Fish::s_jumpEnd()
{
	if (pos.y < water->level) {
		Object* flower = objMgr->findClosest(pos, 100.0f, 'flo3', 0);
		if (flower) {
			flower->kill();
			Human* person = Human::create((rand() & 1) ? 'manb' : 'womb', pos.x, pos.z);
			if (person) {
				person->pos.y = water->level;
			}
		}
		rotX = 0.0f;
		vel.y *= 0.7;
		stateAnim.setState(&Fish::s_straight);
	} else {
		rotX += 0.1;
	}
}

void Fish::s_turn()
{
	float goal = 4.0f;
	pos.y += climbSpeed;
	timer--;
	if (timer <= 0) {
		stateAnim.setState(&Fish::s_straight);
	} else {
		doSwim(turnSpeed, goal);
	}
}

Cow::Cow() : stateAnim(this)
{
	anim = &stateAnim;
	limitDistance = false;
	maxDistance = 4000.0f;
	flags |= OBJ_SHADOW;
}

void Cow::update()
{
	if (blockActive) {
		FlockObj::update();
		if (onGround) {
			rotX = 0.0f;
		}
	}
}

float Cow::applyForce(Vector3 force, Object* other)
{
	if (!fleeTime) {
		fleeFrom = pos;
		fleeTime = 360;
		stateAnim.setState(&Cow::s_flee);
	}
	return Object::applyForce(force, other);
}

void Cow::init(Vector3& position, int kind)
{
	collisionMask |= 2;
	active = true;
	fullScale = 3.0f + (rand() & 255) / 256.0f;
	animSpeed = 1.0f;
	scale = fullScale;
	type = kind;
	setShape(type, false);
	switch (kind) {
	case 'anm3':
		canRun = true;
		animSpeed = 2.0f;
		break;
	case 'anm2':
		canRun = true;
		break;
	case 'anm1':
	case 'anm4':
	case 'anm5':
	case 'anm6':
	case 'anm7':
	case 'anm8':
	case 'anm9':
		canRun = false;
		break;
	}
	flags |= OBJ_SAVED;
	flags |= OBJ_VISIBLE;
	rotY = (float)(rand() & 4095) * 0.0015339807878856412;
	gravity = -0.8f;
	moveTo(position);
	stateAnim.setState(&Cow::s_wait);
	walkTurn = 0.0f;
	fleeTime = 0;
	fleeFrom = position;
	yOffset = 0.0f;
	setRadius(15.0f * fullScale);
	radius = 20.0f * fullScale;
}

void Cow::doWalk(float goal)
{
	if (held) {
		stateAnim.play(0, 1.0f);
		speed = 0.0f;
	} else if (pos.y < water->level - 10.0f) {
		stateAnim.play(1, 0.2f);
		speed = 0.5f;
		vel.y -= 1.1 * gravity;
		if (vel.y < 0.0f) {
			vel.y *= 0.8;
		}
	} else {
		float turn = walkTurn;
		if (speed > 0.0f) {
			Vector3 step = front;
			step.scale(200.0f);
			step += pos;
			float height = map->getHeight(step.x, step.z, 0);
			if (std::fabs(height - pos.y) > 30.0f || height <= water->level) {
				turn = 0.01f;
				fleeFrom = step;
			} else if (!fleeTime) {
				Object* other = objMgr->findClosest(step, 300.0f, "****", this);
				if (other) {
					turnTo(other->pos, 0.02 * -speed);
				}
			}
		}
		if (nearDosh(pos) && !fleeTime) {
			fleeFrom = dosh->pos;
			fleeTime = 300;
			stateAnim.setState(&Cow::s_flee);
			switch (type) {
			case 'anm1':
				sndMgr->playFX(0xAD, true, this);
				break;
			case 'anm2':
				sndMgr->playFX(0xAE, true, this);
				break;
			}
		}
		if (speed < goal) {
			speed += 0.05;
		} else if (speed > goal) {
			speed -= 0.02;
		}
		if (0.0f == goal && speed < 0.1) {
			speed = 0.0f;
		}
		if (speed > 0.0f) {
			if (speed > 2.0f && canRun) {
				anim->play(2, speed / 4.0f * animSpeed);
			} else {
				anim->play(1, speed * animSpeed);
			}
			rotY += turn;
		} else {
			anim->play(0, 1.0f);
		}
	}
}

void Cow::s_wait()
{
	if (shape && shape->checkLoad()) {
		stateAnim.setState(&Cow::s_grow);
	}
}

void Cow::s_grow()
{
	anim->play(0, 1.0f);
	speed = 0.0f;
	if (scale >= fullScale) {
		stateAnim.setState(&Cow::s_walk);
	} else {
		scale += 0.01f;
	}
}

void Cow::s_beEaten()
{
	flags &= ~OBJ_SAVED;
	collisionMask = 0;
	speed = 0.0f;
	stateAnim.play(0, 2.0f);
	yOffset -= 0.05;
	if (yOffset < -100.0f) {
		active = false;
	}
}

bool Cow::pickup()
{
	return (bool)(flags & OBJ_SAVED);
}

void Cow::s_flee()
{
	if (fleeTime) {
		fleeTime--;
	}
	if (!fleeTime) {
		stateAnim.setState(&Cow::s_idle);
	} else {
		walkTurn = 0.0f;
		turnTo(fleeFrom, 0.01 * -speed);
		if (canRun) {
			doWalk(scale);
		} else {
			doWalk(1.0f);
		}
	}
}

void Cow::s_idle()
{
	doWalk(0.0f);
	if (!(rand() & 2047)) {
		walkTurn = 0.01 * ((rand() & 255) / 256.0f - 0.5);
		stateAnim.setState(&Cow::s_walk);
	}
}

void Cow::s_walk()
{
	doWalk(0.5f);
	if (!(rand() & 2047)) {
		stateAnim.setState(&Cow::s_idle);
	}
}

static void fleeCow(Cow* cow)
{
	cow->stateAnim.setState(&Cow::s_flee);
}

void Cow::procEvent(int event)
{
	if (type) {
		switch (event) {
		case EVT_FIRE:
			if (!fleeTime) {
				fleeFrom = pos;
				fleeTime = 360;
				stateAnim.setState(&Cow::s_flee);
			}
			break;
		case EVT_DAY_END:
			if (!objMgr->findClosest(pos, 5000.0f, "Town", 0)) {
				flags &= ~OBJ_SAVED;
			}
			break;
		}
	}
}
