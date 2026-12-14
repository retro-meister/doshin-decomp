#include <math.h>
#include <stdlib.h>
#include "Kyojin/camera.hpp"
#include "Kyojin/dosh.hpp"
#include "Kyojin/disaster.hpp"
#include "Kyojin/effect.hpp"
#include "Kyojin/flock.hpp"
#include "Kyojin/game.hpp"
#include "Kyojin/hud.hpp"
#include "Kyojin/human.hpp"
#include "Kyojin/map.hpp"
#include "Kyojin/musyxmgr.hpp"
#include "Kyojin/options.hpp"
#include "Kyojin/shapemgr.hpp"
#include "Kyojin/shadow.hpp"
#include "Kyojin/sodoru.hpp"
#include "Kyojin/stats.hpp"
#include "Kyojin/stream.hpp"
#include "Kyojin/sys.hpp"
#include "Kyojin/town.hpp"
#include "Kyojin/tree.hpp"
#include "Kyojin/txtstream.hpp"
#include "Kyojin/water.hpp"

float Doshin::doshScales[17] = {
	5.0f, 8.0f, 9.0f, 10.0f, 11.0f, 12.0f, 13.0f, 14.0f, 15.0f,
	17.0f, 19.0f, 21.0f, 22.0f, 24.0f, 26.0f, 30.0f, 0.0f
};

static int doshHeights[17] = {
	10, 18, 29, 41, 52, 63, 74, 86, 102, 118, 137, 156, 174, 193, 214, 301, 301
};

static int anims[61][2] = {
	{0, 0}, {60, 0}, {105, 0}, {2, 2}, {72, 0}, {112, 0},
	{1, 1}, {71, 0}, {111, 0}, {10, 75}, {77, 0}, {105, 0},
	{11, 77}, {78, 0}, {117, 0}, {12, 78}, {79, 0}, {118, 0},
	{63, 0}, {124, 0}, {63, 0}, {68, 0}, {108, 0}, {81, 0},
	{113, 0}, {134, 0}, {8, 8}, {135, 0}, {9, 9}, {130, 48},
	{0, 59}, {0, 62}, {0, 67}, {13, 10}, {14, 11}, {16, 13},
	{20, 17}, {24, 21}, {29, 26}, {34, 31}, {39, 36}, {6, 6},
	{7, 7}, {5, 5}, {0, 54}, {0, 55}, {0, 57}, {0, 56},
	{0, 58}, {54, 39}, {82, 45}, {74, 0}, {74, 0}, {83, 46},
	{75, 0}, {75, 0}, {84, 47}, {76, 0}, {76, 0}, {97, 0},
	{102, 0},
};

#ifdef TARGET_PC
int DoshinAnimator::getSeq(int anim)
{
	return anims[anim][owner->shape->form ? 1 : 0];
}
#else
void* DoshinAnimator::getSeq(int anim)
{
	int form = owner->shape->form ? 1 : 0;
	return (void*)anims[anim][form];
}
#endif

void Doshin::updateStats(Stats* out)
{
	out->set(STAT_HEIGHT, doshHeights[heightIndex]);
	out->set(STAT_POPULATION, objMgr->numClosest(pos, 1000000.0f, "man*|wom*"));
	out->set(STAT_MONUMENTS, objMgr->numClosest(pos, 1000000.0f, "mem*|Mem*"));
	int buildings = objMgr->numClosest(pos, 1000000.0f, buildTypes);
	out->set(STAT_BUILDINGS, buildings - stats->get(STAT_MONUMENTS));
}

static inline void addDoshScale(int* heightIndex)
{
	EditValue setting("Dosh Scale", heightIndex, 1, 0, 15);
	editOverlay->values[editOverlay->num++] = setting;
}

Doshin::Doshin() : Biped('dos1'), stateAnim(this)
{
	lightFrom = lightTo = Colour::BLACK;
	lightFrame = 0;
	anim = &stateAnim;
	stateAnim.setState(&Doshin::s_waitCam);
	angry = false;
	helpingBirds = 0;
	sunsetGift = false;
	pitchLimit = 0.0f;
	morphFrame = 0;
	idleFrames = 0;
	intangibleFrames = 0;
	slideFrames = 0;
	stumblePresses = 0;
	hate = 0;
	love = 0;
	flags &= ~(OBJ_RIPPLES | OBJ_KILL_BELOW);
	flags |= OBJ_SHADOW;
	controller = sys->getController(0);
	flags2 = 2;
	speedScale = 1.0f;
	fatigueFrames = 0;
	growFrame = 0;
	heightIndex = 0;
	groundVertex = 0;
	coll[2].mass = coll[1].mass = 0.0001f;
	shock = 0;
	scale = doshScales[heightIndex];
	addDoshScale(&heightIndex);
	colour = Colour::YELLOW;
	quakeFrame = 0;
}

void Doshin::initGfx(Gfx& gfx)
{
	doshShape = shpMgr.getShape('dos1');
	jashinShape = shpMgr.getShape('dos2');
	doshShape->form = 0;
	jashinShape->form = 1;
	jashinShape->material = new Material;
	jashinShape->material->addTexture(0);
	jashinShape->material->addTexture(gfx.specTex, 8);
	jashinShape->material->mode = 6;
	jashinShape->material->flags |= 0x92;
	jashinShape->material->setSpecular(Colour::WHITE);
	light.flags |= 1;
}

void Doshin::updateCollObj()
{
	coll[0].pos = pos;
	int count;
	if (birdFlightMode != 2 && birdFlightMode != 4) {
		count = 1;
	} else {
		Vector3 left = leftHandOffset;
		count = 3;
		left += pos;
		coll[1].pos = left;
		Vector3 right = rightHandOffset;
		right += pos;
		coll[2].pos = right;
	}
	if (intangibleFrames != 0) {
		numColl = 0;
	} else {
		numColl = count;
	}
}

float Doshin::applyForce(Vector3 force, Object* other)
{
	float factor = 0.0f;
	float result = 0.0f;
	float mass = other->viewDist;
	if (mass >= viewDist) {
		if (coll[0].touching) {
			result = Object::applyForce(force, other);
			if (birdFlightMode == 2 && result >= 2.0f) {
				sndMgr->playFX(heightIndex >= 10 ? 74 : heightIndex >= 5 ? 73 : 27, false, this);
				Sodoru::trigger(31);
				stateAnim.setState(&Doshin::s_reboundStart);
			}
		} else {
			if (coll[1].touching) {
				factor = 0.001f;
			}
			if (coll[2].touching) {
				factor += -0.001;
			}
			factor *= force.length();
			turnVelocity += factor;
		}
	}
	return result;
}

void Doshin::drawMorph(Gfx& gfx)
{
	Shape* original = shape;
	float texScale = 3.0f * (morphFrame / 400.0f);
	gfx.setTexScale(texScale, texScale);
	Material mat;
	int morphAlpha = 50;
	mat.addTexture(0);
	mat.addTexture(gfx.specTex, 8);
	mat.flags |= 0x92;
	mat.zMode = 2;
	mat.alpha = morphAlpha;
	mat.type = 2;
	mat.mode = 7;
	shape = angry ? doshShape : jashinShape;
	drawShape(gfx, &mat);
	mat.mode = 8;
	shape = angry ? jashinShape : doshShape;
	drawShape(gfx, &mat);
	shadMgr->addShadow(this);
	gfx.setTexScale(3.0f, 3.0f);
	shape = original;
}

static inline void flattenView(Matrix& view, float x, float y, float z)
{
	Matrix flatten;
	PSMTXScale(flatten.m, x, y, z);
	PSMTXConcat(view.m, flatten.m, view.m);
}

void Doshin::draw(Gfx& gfx)
{
	if (inWater && doshCam->outside && morphFrame == 0) {
		if (onScreen(gfx)) {
			gfx.loadVMapMatrix(&mtx);
			Matrix view;
			view.identity();
			flattenView(view, 0.0f, 0.001f, 0.0f);
			view.translate(Vector3(0.0f, -water->level, 0.0f));
			PSMTXConcat(view.m, mtx.m, view.m);
			gfx.loadModMatrix(&view);
			Material mat;
			mat.addTexture(0);
			mat.addTexture(gfx.whiteTex, 10);
			mat.addTexture(gfx.waterTex, 9);
			mat.mode = 25;
			mat.flags |= 0x12;
			mat.specular.set(0, 0, 0, 120);
			drawShape(gfx, &mat);
			shadMgr->addShadow(this);
		}
	} else if (morphFrame) {
		drawMorph(gfx);
	} else {
		Object::draw(gfx);
	}
}

void Doshin::checkGrow(bool animate)
{
	if (hate >= 21 || love >= 21) {
		if (doshOverlay->clearing || doshOverlay->flying) {
			return;
		}
		love = 0;
		hate = 0;
		sndMgr->playFX(26, false, this);
		doshOverlay->clearIcons();
		if (doshScales[heightIndex + 1] > 0.0f) {
			if (angry) {
				if (heightIndex >= 0 && heightIndex <= 1) {
					Sodoru::trigger(139);
				}
				if (heightIndex >= 2 && heightIndex <= 3) {
					Sodoru::trigger(140);
				}
				if (heightIndex >= 5 && heightIndex <= 6) {
					Sodoru::trigger(141);
				}
				if (heightIndex >= 8 && heightIndex <= 9) {
					Sodoru::trigger(142);
				}
				if (heightIndex >= 11 && heightIndex <= 12) {
					Sodoru::trigger(143);
				}
				if (heightIndex >= 14 && heightIndex <= 15) {
					Sodoru::trigger(144);
				}
			} else {
				if (heightIndex >= 0 && heightIndex <= 1) {
					Sodoru::trigger(133);
				}
				if (heightIndex >= 2 && heightIndex <= 3) {
					Sodoru::trigger(134);
				}
				if (heightIndex >= 5 && heightIndex <= 6) {
					Sodoru::trigger(135);
				}
				if (heightIndex >= 8 && heightIndex <= 9) {
					Sodoru::trigger(136);
				}
				if (heightIndex >= 11 && heightIndex <= 12) {
					Sodoru::trigger(137);
				}
				if (heightIndex >= 14 && heightIndex <= 15) {
					Sodoru::trigger(138);
				}
			}
			growFrame = 1;
			if (animate) {
				stateAnim.setState(&Doshin::s_growStart);
			}
			stats->add(STAT_GROW, 1);
		}
	}
}

bool Doshin::give(Vector2& from, int type, float size)
{
	bool given = doshOverlay->giveIcon(from, type, size);
	if (given) {
		switch (type) {
		case 1:
			love++;
			if (love + hate > 21) {
				hate--;
			}
			stats->add(STAT_HEARTS, 1);
			break;
		case 2:
			hate++;
			if (love + hate > 21) {
				love--;
			}
			stats->add(STAT_SKULLS, 1);
			break;
		}
	}
	return given;
}

static inline void projectOntoGround(Vector3& v, Vector3& normal)
{
	float rise = v.dot(normal);
	v.x = v.x - rise * normal.x;
	v.y = v.y - rise * normal.y;
	v.z = v.z - rise * normal.z;
}

void Doshin::checkFall()
{
	float limit = 0.8 - 0.4 * (viewDist / 100.0f);
	if (controller->held & BTN_R) {
		limit = 0.0f;
	}
	float slope = ground.normal.y;
	if (slope < limit) {
		friction = slope * (slope * (slope * slope));
		if (ground.normal.y < 0.9 * limit) {
			Vector3 slide = vel;
			projectOntoGround(slide, ground.normal);
			if (slide.y < -4.0) {
				Sodoru::trigger(29);
				stumblePresses = 0;
				stateAnim.setState(&Doshin::s_stumble);
			}
		}
		friction2 = 0.0f;
	} else {
		friction = 1.0f;
		friction2 = 0.3f;
	}
	friction3 = 20.0f;
}

static inline void finishLight(Doshin& giant, Colour& current)
{
	Colour target;
	target = giant.lightTo;
	current = target;
	giant.lightFrom = current;
	giant.lightFrame = 0;
}

static inline void getLightColour(Doshin& giant, Colour& colour)
{
	int dr, dg, db, da;
	Colour current;
	if (giant.lightFrame < 100) {
		giant.lightFrame++;
		float frac = giant.lightFrame / 100.0f;
		dr = giant.lightTo.r - giant.lightFrom.r;
		current.r = frac * dr + giant.lightFrom.r;
		dg = giant.lightTo.g - giant.lightFrom.g;
		current.g = frac * dg + giant.lightFrom.g;
		db = giant.lightTo.b - giant.lightFrom.b;
		current.b = frac * db + giant.lightFrom.b;
		da = giant.lightTo.a - giant.lightFrom.a;
		current.a = frac * da + giant.lightFrom.a;
	} else {
		finishLight(giant, current);
	}
	colour.r = current.r;
	colour.g = current.g;
	colour.b = current.b;
	colour.a = current.a;
}

static inline void setLightTarget(Doshin& giant, Colour& colour)
{
	giant.lightTo = colour;
	if (giant.lightFrame == 0) {
		giant.lightFrame = 1;
	}
}

void Doshin::updateLight()
{
	bool lit = (lightFrame > 0 || angry) || morphFrame;
	Colour red(255, 50, 50, 255);
	Colour off(0, 0, 0, 0);
	if (lit) {
		if (lightFrame <= 0) {
			if (morphFrame) {
				if (angry) {
					setLightTarget(*this, off);
				} else {
					setLightTarget(*this, red);
				}
			} else if (angry) {
				setLightTarget(*this, red);
			} else {
				setLightTarget(*this, off);
			}
		}
		Colour colour;
		float lightHeight = 100.0f;
		getLightColour(*this, colour);
		light.colour = colour;
		light.type = 2;
		light.pos = pos;
		light.pos.y += lightHeight * scale;
		light.pos.x += 10.0f;
		light.nearDist = 200.0f;
		light.farDist = 2000.0f;
#ifdef VERSION_PAL
		light.flags |= 4;
#endif
		lightMgr->addLight(&light);
	}
}

void Doshin::hitGround()
{
	if (vel.y < -10.0f) {
		sys->getController(0)->setRumble(2, 5);
		if (inWater) {
			sndMgr->playFX(heightIndex >= 10 ? 39 : heightIndex >= 5 ? 38 : 37, false, this);
		} else {
			sndMgr->playFX(heightIndex >= 10 ? 15 : heightIndex >= 5 ? 14 : 13, false, this);
		}
	}
	if (vel.y < -5.0f && map->getColourIndex(pos.x, pos.z) == 15) {
		Object* disaster = objMgr->find(disTypes, (Object*)0);
		if (!disaster) {
			map->setColourIndex(pos.x, pos.z, 14);
			Volcano* eruption = new Volcano(pos);
			niceMap->setMark(eruption, 1);
		} else {
			char name[32];
			disaster->getTypeString(name);
		}
	}
	Object::hitGround();
}

void Doshin::checkNA()
{
	Object* nearby[32];
	int count = objMgr->findClosest(pos, 2000.0f, "****", nearby, 32);
	for (int i = 0; i < count; i++) {
		Object* object = nearby[i];
		if (object->isType('Town')) {
			Town* town = (Town*)object;
			Sodoru::trigger(11);
			if (town->stages[0] > 1) {
				Sodoru::trigger(43);
			}
			if (town->numTribes > 1) {
				Sodoru::trigger(50);
			}
			if (sun->visible && objMgr->numClosest(pos, 1000.0f, "shck") != 0) {
				Sodoru::trigger(67);
			}
		} else if (object->isType("dis*|nou*")) {
			switch (object->type) {
			case 'disT':
				Sodoru::trigger(60);
				break;
			case 'disV':
				Sodoru::trigger(62);
				break;
			case 'disR':
				Sodoru::trigger(64);
				break;
			case 'disF':
				Sodoru::trigger(61);
				break;
			case 'nou1':
				Sodoru::trigger(63);
				break;
			case 'nou2':
				Sodoru::trigger(65);
				break;
			case 'disU':
				break;
			}
		}
	}
	count = objMgr->findClosest(pos, 500.0f, "****", nearby, 32);
	for (int i = 0; i < count; i++) {
		Object* object = nearby[i];
		if (object->isType('tr**')) {
			Sodoru::trigger(8);
		} else if (object->isType('flo2')) {
			Sodoru::trigger(37);
		} else if (object->isType('rok*')) {
			Sodoru::trigger(66);
		} else if (object->isType('spos')) {
			Sodoru::trigger(12);
		}
	}
	if (map->isGrass(pos.x, pos.z)) {
		Sodoru::trigger(46);
	} else {
		Sodoru::trigger(7);
	}
	if (pos.y > 1000.0f) {
		Sodoru::trigger(10);
	}
	if (map->getColourIndex(pos.x, pos.z) == 15) {
		Sodoru::trigger(54);
	}
	if (sun->lunchTime) {
		Sodoru::trigger(52);
	}
	float minutes = sun->timeInSeconds() / 60.0f;
#ifdef VERSION_PAL
	if (minutes >= 29.15) {
#else
	if (minutes >= 29.25) {
#endif
		Sodoru::trigger(2);
	}
	if (minutes > 29.66) {
		Sodoru::trigger(3);
	}
	if (minutes > 29.9) {
		if (angry) {
			Sodoru::trigger(148);
		} else {
			Sodoru::trigger(147);
		}
	}
}

static inline void offsetSpawn(float radius, float& dx, float& dz)
{
	float angle = 0.0015339807878856412 * (float)(rand() & 4095);
	float s = sinf(angle);
	float c = cosf(angle);
	dx = radius * -s;
	dz = radius * c;
}

static inline void bonePosition(Shape* shape, int bone, Vector3& pos)
{
	Matrix* mtx = shape->getBoneMtx(bone);
	mtx->getPos(pos);
}

static inline void splashHand(Doshin& giant, Vector3& hand, float splash, float dropSize)
{
	if (hand.y < 0.0f && hand.y > -splash) {
		if (giant.birdFlightMode == 5) {
			effMgr->add(5, hand, dropSize, 0);
		}
		waterSplash->add(hand, giant.moveVec, splash);
	}
}

static inline void updateSpeed(Doshin& giant)
{
	float stride;
	float growth = (giant.scale - 5.0) / 25.0;
	stride = 0.01 + -0.004 * growth;
	float turn = 0.08 + -0.04 * growth;
	float run = 3.0f * stride;
	giant.walkSpeed = stride * giant.speedScale;
	giant.turnSpeed = turn * giant.speedScale;
	giant.walkAnimSpeed = run * giant.speedScale;
}

void Doshin::update()
{
	niceMap->addIcon(angry ? 1 : 0, pos, rotY);
	int cameraMode = doshCam->currentMode;
	if (cameraMode != CAM_FOLLOW && cameraMode != CAM_GROW && cameraMode != CAM_INTRO) {
		return;
	}
	if (sun->night && birdFlightMode != 3) {
		doshCam->setMode(CAM_SUNSET, this);
		stateAnim.setState(&Doshin::s_die);
	}
	if (sun->lunchTime) {
		Sodoru::trigger(70);
		if (!sunsetGift) {
#ifdef VERSION_PAL
			if (objMgr->numObjects(buildTypes) >= 200 || objMgr->numObjects(stage4Types) > 10) {
#else
			if (objMgr->numObjects(buildTypes) >= 200) {
#endif
				quakeFrame = 1;
			}
			Vector3 gift = pos;
			gift.x += 2000.0 * ((float)(rand() & 255) / 256.0f - 0.5);
			gift.z += 2000.0 * ((float)(rand() & 255) / 256.0f - 0.5);
			gift.y += 5000.0f;
			int kind = 'box1';
			if (!objMgr->find("man*|wom*", (Object*)0)) {
				kind = 'box5';
			}
			if (!objMgr->find("tr**", (Object*)0)) {
				kind = 'box2';
			}
			Object* box = map->createObject(kind, gift.x, gift.z);
			if (box) {
				box->pos.y = gift.y;
			}
			Sodoru::trigger(44);
			sunsetGift = true;
		}
	}
	if (quakeFrame != 0) {
		sun->visible = true;
		quakeFrame++;
		if (quakeFrame > 300) {
			objMgr->procEvent(EVT_EARTHQUAKE);
		}
		if (quakeFrame > 600) {
			quakeFrame = 0;
			sun->visible = false;
		}
	}
	if (growFrame) {
		float nextSize = doshScales[heightIndex + 1];
		float size = doshScales[heightIndex];
		float growth = (nextSize - size) / 180.0f;
		scale += growth;
		growFrame++;
		if (growFrame > 180) {
			heightIndex++;
			growFrame = 0;
		}
	} else {
		scale = doshScales[heightIndex];
	}
	if (isEvery(5) || sun->visible) {
		checkNA();
	}
	collTimer = 1;
	viewDist = 2.0f * (scale * scale);
	collRadius = 40.0f * scale;
	coll[0].setCylinder(collRadius / 3.0f, collRadius);
	float handSize = 10.0f * scale;
	coll[1].setCylinder(handSize, handSize);
	coll[2].setCylinder(handSize, handSize);
	groundVertex = map->getVertexIndex(pos.x, pos.z);
	if (intangibleFrames) {
		intangibleFrames--;
	}
	if (sun->timeInSeconds() > 1800.0f) {
		stopped = true;
	}
	if (groundVertex == -1) {
		stateAnim.setState(&Doshin::s_suicide);
	}
	if (pitchLimit > 0.0f) {
		Vector3 tangent = front;
		projectOntoGround(tangent, ground.normal);
		float pitch = 1.5707963267948966 * -tangent.y;
		if (pitch > pitchLimit) {
			pitch = pitchLimit;
		}
		if (pitch < -pitchLimit) {
			pitch = -pitchLimit;
		}
		rotX += 0.1 * (pitch - rotX);
	} else {
		rotX = 0.0f;
	}
	if (flockMgr->numFish < 16) {
		float dx, dz;
		offsetSpawn(4000.0f, dx, dz);
		Vector3 spawn = pos;
		spawn.x += dx;
		spawn.z += dz;
		spawn.y = map->getHeight(spawn.x, spawn.z, 0);
		if (spawn.y < -100.0f) {
			flockMgr->add('fish', spawn);
		}
	}
	if (flockMgr->numBirds < 32 && (rand() & 3) == 0) {
		float dx, dz;
		offsetSpawn(5000.0f, dx, dz);
		Vector3 spawn = pos;
		spawn.x += dx;
		spawn.z += dz;
		Tree* tree = (Tree*)objMgr->findClosest(spawn, 1000.0f, 'tr**', 0);
		if (tree) {
			spawn = tree->bushPos();
			if (spawn.y > water->level) {
				flockMgr->add('bird', spawn);
			}
		}
	}
	if (std::fabs(turnVelocity) > 0.0f) {
		float limit = 0.2f;
		if (turnVelocity > limit) {
			turnVelocity = limit;
		}
		if (turnVelocity < -limit) {
			turnVelocity = -limit;
		}
		rotY += turnVelocity;
		turnVelocity *= 0.8;
		if (std::fabs(turnVelocity) < 0.05) {
			turnVelocity = 0.0f;
		}
	}
	if (shape->hasAnim()) {
		if (angry) {
			bonePosition(shape, 31, leftHand);
		} else {
			bonePosition(shape, 28, leftHand);
		}
		bonePosition(shape, 17, rightHand);
		bonePosition(shape, 38, leftFoot);
		bonePosition(shape, 34, rightFoot);
		bonePosition(shape, 7, birdHelpPos);
		grabPos = leftHand;
		grabPos += rightHand;
		grabPos.scale(0.5f);
		leftHandOffset = leftHand;
		leftHandOffset -= pos;
		rightHandOffset = rightHand;
		rightHandOffset -= pos;
	}
	if (heldObj) {
		Vector3 carry = grabPos;
		heldObj->moveTo(carry);
		heldObj->vel.y = 0.0f;
	}
	float pace = 1.0f;
	float waterHeight = water->level;
	if (pos.y < waterHeight) {
		float head = birdHelpPos.y - waterHeight;
		float feet = pos.y - waterHeight;
		float height = head - feet;
		pace = head / height;
		pace = 1.0 - 0.5 * (1.0 - pace);
		if (pace > 1.0f) {
			pace = 1.0f;
		}
		if (pace < 0.5) {
			pace = 0.5f;
		}
		float splash = 10.0f * scale;
		float dropSize = scale / 10.0f;
		Vector3 surface = pos;
		surface.y = leftHand.y;
		float leftY = surface.y;
		if (leftY < 0.0f && birdHelpPos.y > 0.0f) {
			waterSplash->add(birdHelpPos, moveVec, 2.0f * splash);
		}
		if (leftY > 0.0f && leftFoot.y < 0.0f) {
			waterSplash->add(leftFoot, moveVec, splash);
		}
		if (leftY > 0.0f && rightFoot.y < 0.0f) {
			waterSplash->add(rightFoot, moveVec, splash);
		}
		splashHand(*this, leftHand, splash, dropSize);
		splashHand(*this, rightHand, splash, dropSize);
		if (vel.length() > 10.0f && birdHelpPos.y > 0.0f && (rand() & 1)) {
			Vector3 spray = pos;
			spray.x += (rand() & 31) - 15;
			spray.z += (rand() & 31) - 15;
			effMgr->add(5, spray, dropSize, 0);
		}
	}
	if (fatigueFrames) {
		fatigueFrames++;
		float fatigue = fatigueFrames / 1200.0f;
		speedScale = 1.0 - fatigue;
		if (speedScale > 1.0f) {
			speedScale = 1.0f;
		}
		if (speedScale < 0.1) {
			speedScale = 0.0f;
		}
	} else {
		speedScale = pace;
	}
	updateSpeed(*this);
	if (angry) {
		Sodoru::trigger(4);
		walkSpeed *= 1.2f;
		walkAnimSpeed *= 1.2f;
	}
	birdFlightMode = 0;
	if (morphFrame) {
		morphFrame--;
		if (morphFrame == 0) {
			angry = !angry;
			shape = angry ? jashinShape : doshShape;
			airControl = angry;
		}
	}
	Biped::update();
	if (pos.y > 5000.0f) {
		pos.y = 5000.0f;
	}
	if (pos.y < 0.0f) {
		stats->add(STAT_INWATER, 1);
	}
	updateLight();
}

static inline void tryMagic(Doshin& giant)
{
	if (!giant.heldObj && (giant.controller->held & (BTN_X | BTN_Y))) {
		giant.stateAnim.setState(&Doshin::s_magic);
	}
}

static inline void tryJump(Doshin& giant)
{
	if (giant.controller->buttons & BTN_B) {
		Sodoru::trigger(24);
		int sound;
		if (giant.heightIndex >= 10) {
			sound = 12;
		} else if (giant.heightIndex >= 5) {
			sound = 10;
		} else {
			sound = 11;
		}
		sndMgr->playFX(sound, false, &giant);
		giant.stateAnim.setState(&Doshin::s_jumpStart);
		stats->add(STAT_JUMP, 1);
	}
}

static inline void tryPickup(Doshin& giant);

static inline int carryAnim(Doshin& giant, int seq)
{
	if (giant.heldObj) {
		if (giant.heavy) {
			seq += 2;
		} else {
			seq++;
		}
	}
	return seq;
}

void Doshin::s_waitCam()
{
	pitchLimit = 0.0f;
	rotY = 0.0f;
	mode = 0;
	setDefaultFriction();
	birdFlightMode = 2;
	useStrideScale = 0;
	stateAnim.play(carryAnim(*this, 6), 1.0f);
	stateAnim.mSpeed = turn;
	int cameraMode = doshCam->currentMode;
	if (cameraMode == 1) {
		stateAnim.setState(&Doshin::s_stand);
	}
}

void Doshin::s_suicide()
{
	sndMgr->playFX(44, false, this);
	stopped = true;
	releaseHold(true);
	stateAnim.play(33, 1.0f);
	if (pos.y < -2000.0f) {
		currGameMode->procEvent(GAME_OVER);
	}
	currGameMode->procEvent(GAME_NO_PAUSE);
	stateAnim.setState(0);
}

static inline bool tryMorph(Doshin& giant)
{
	if ((giant.controller->buttons & BTN_L) && !giant.heldObj && !giant.morphFrame) {
		giant.morphFrame = 100;
		sun->jashinMode = giant.angry ^ 1;
		if (giant.angry) {
			Sodoru::trigger(39);
			int sound;
			if (giant.heightIndex >= 10) {
				sound = 72;
			} else if (giant.heightIndex >= 5) {
				sound = 71;
			} else {
				sound = 25;
			}
			sndMgr->playFX(sound, false, &giant);
		} else {
			Sodoru::trigger(38);
			sndMgr->playFX(giant.heightIndex >= 10 ? 70 : giant.heightIndex >= 5 ? 69 : 24, false, &giant);
		}
		return true;
	}
	return false;
}

void Doshin::s_stand()
{
	pitchLimit = 0.0f;
	mode = 1;
	setDefaultFriction();
	stopped = false;
	birdFlightMode = 4;
	useStrideScale = 0;
	int seq = 0;
	if (std::fabs(turn) > 0.0f) {
		walkSound = 0;
		stateAnim.setState(&Doshin::s_walk);
		seq = carryAnim(*this, 3);
		stateAnim.play(seq, 1.0f);
		return;
	}
	if (heldObj) {
		if (heavy) {
			seq = 2;
		} else {
			seq = 1;
		}
	}
	stateAnim.play(seq, 1.0f);
	stateAnim.mSpeed = 0.5f;
	if (!(sun->timeInSeconds() >= 1770.0)) {
		idleFrames++;
		if (idleFrames > 1800 && !heldObj && heightIndex <= 10 && map->isLevel(pos, 60.0f * scale, 50.0f) &&
		    !objMgr->findClosest(pos, 3000.0f, 'Town', 0)) {
			stateAnim.setState(&Doshin::s_sitdown);
		}
		if (tryMorph(*this)) {
			stateAnim.setState(&Doshin::s_transform);
			return;
		}
		checkFall();
		checkGrow(!heldObj);
		tryJump(*this);
		tryMagic(*this);
		if (morphFrame) {
			return;
		}
		if (!angry) {
			if ((controller->buttons & BTN_A) && !heldObj) {
				tryPickup(*this);
			}
			if (heldObj) {
				bool drop = false;
				if (gameOptions.subtitles == 0) {
					if (getMoveVector().length() == 0.0f) {
						drop = !(controller->held & BTN_A);
					}
				} else {
					bool pressed = controller->buttons & BTN_A;
					drop = pressed;
				}
				if (drop) {
					stateAnim.setState(&Doshin::s_drop);
				}
			}
		} else if (controller->buttons & BTN_A) {
			stateAnim.setState(&Doshin::s_hitStart);
		}
		if (controller->buttons == 0x30 && !heldObj) {
			slideFrames = 0;
			stateAnim.setState(&Doshin::s_slide);
		}
	} else if (fatigueFrames == 0) {
		fatigueFrames = 1;
	}
}

static inline void playStep(Doshin& giant, int sound)
{
	if (giant.heightIndex >= 10) {
		sys->getController(0)->setRumble(2, 4);
	}
	sndMgr->playFX(sound, true, &giant);
	stats->add(STAT_WALK, 1);
}

static inline int walkStep(Animator& anim)
{
	int frame = anim.mFrame;
	int step = 0;
	if (frame > 60 && frame < 70) {
		step = 1;
	}
	if (frame > 110 && frame < 120) {
		step = 2;
	}
	return step;
}

void Doshin::s_walk()
{
	birdFlightMode = 2;
	idleFrames = 0;
	int seq;
	if (std::fabs(turn) >= 1.2f) {
		seq = 6;
		if (heldObj) {
			if (heavy) {
				seq = 8;
			} else {
				seq = 7;
			}
		}
		stateAnim.setAnim(seq);
	} else {
		collisionMask &= ~0x100;
		seq = 3;
		if (heldObj) {
			if (heavy) {
				seq = 5;
			} else {
				seq = 4;
			}
		}
		stateAnim.setAnim(seq);
		stats->add(STAT_SLOWSTEPS, 1);
		Sodoru::trigger(81);
	}
	stateAnim.mSpeed = turn;
	if (!slowTime()) {
		tryMorph(*this);
		tryJump(*this);
		checkFall();
		tryMagic(*this);
		checkGrow(false);
		if (angry && !morphFrame && (controller->buttons & BTN_A)) {
			stateAnim.setState(&Doshin::s_punchStart);
		}
	} else if (fatigueFrames == 0) {
		fatigueFrames = 1;
	}
	collisionMask |= 0x100;
	if (turn == 0.0f) {
		stateAnim.setState(&Doshin::s_stand);
	} else {
		int rightStep, leftStep;
		if (inWater) {
			rightStep = heightIndex >= 10 ? 36 : heightIndex >= 5 ? 35 : 34;
			leftStep = heightIndex >= 10 ? 66 : heightIndex >= 5 ? 65 : 64;
		} else if (angry) {
			rightStep = heightIndex >= 10 ? 9 : heightIndex >= 5 ? 8 : 7;
			leftStep = heightIndex >= 10 ? 63 : heightIndex >= 5 ? 62 : 61;
		} else {
			rightStep = heightIndex >= 10 ? 6 : heightIndex >= 5 ? 5 : 4;
			leftStep = heightIndex >= 10 ? 60 : heightIndex >= 5 ? 59 : 58;
		}
		int step = walkStep(stateAnim);
		if (step != walkSound) {
			walkSound = step;
			switch (walkSound) {
			case 1:
				playStep(*this, leftStep);
				break;
			case 2:
				playStep(*this, rightStep);
				break;
			}
		}
	}
}

bool Doshin::slowTime()
{
	return sun->timeInSeconds() >= 1770.0;
}

void Doshin::s_die()
{
	birdFlightMode = 3;
	releaseHold(true);
	stateAnim.play(49, 1.0f);
}

static void setDoshinTerrainState(Doshin& giant, bool finishAnimation)
{
	if (finishAnimation) {
		giant.stateAnim.setNext(&Doshin::s_magic);
	} else {
		giant.stateAnim.setState(&Doshin::s_magic);
	}
}

void Doshin::s_reboundStart()
{
	stopped = true;
	stateAnim.play(carryAnim(*this, 50), 1.0f);
	stateAnim.setNext(&Doshin::s_reboundLoop);
}

void Doshin::s_reboundLoop()
{
	stopped = true;
	Vector3 rebound = front;
	rebound.scale(-2.0f);
	vel += rebound;
	stateAnim.play(carryAnim(*this, 53), 1.0f);
	stateAnim.setNext(&Doshin::s_reboundEnd);
}

void Doshin::s_reboundEnd()
{
	stateAnim.play(carryAnim(*this, 56), 1.0f);
	stateAnim.setNext(&Doshin::s_stand);
}

void Doshin::s_magic()
{
	if (turn == 0.0f) {
		stateAnim.play(26, 1.0f);
		stateAnim.mSpeed = 1.0f;
	} else {
		stateAnim.play(28, 1.0f);
		stateAnim.mSpeed = turn;
	}
	tryMorph(*this);
	checkFall();
	checkGrow(false);
	Vector3 effectPos = grabPos;
	effectPos.y = map->getHeight(effectPos.x, effectPos.z, 0);
	float step = 0.2f;
	float reachPerScale = 60.0f;
	float minReach = 600.0f;
	bool up = controller->held & BTN_X;
	bool down = controller->held & BTN_Y;
	bool raise = up;
	bool lower = down;
#ifdef VERSION_PAL
	if (sun->timeInSeconds() >= 1770.0) {
		raise = lower = false;
	}
#endif
	if (raise && lower && heightIndex >= 4) {
		float reach = reachPerScale * scale;
		if (reach < minReach) {
			reach = minReach;
		}
		map->flattenRadius(grabPos.x, pos.y, grabPos.z, reach, scale / 5.0f);
		effMgr->update(12, effectPos, this, scale);
		effMgr->update(13, effectPos, this, scale);
		sndMgr->playFX(115, false, this);
		sndMgr->playFX(116, false, this);
	} else if (lower) {
		float z = grabPos.z;
		float x = grabPos.x;
		map->moveRadius(x, z, -step * scale, scale * scale);
		effMgr->update(12, effectPos, this, scale);
		stats->add(STAT_LOWER, 1);
		sndMgr->playFX(116, false, this);
	} else if (raise) {
		float z = grabPos.z;
		float x = grabPos.x;
		map->moveRadius(x, z, step * scale, scale * scale);
		effMgr->update(13, effectPos, this, scale);
		stats->add(STAT_RAISE, 1);
		sndMgr->playFX(115, false, this);
	} else {
		stateAnim.setState(&Doshin::s_stand);
	}
}

static float normalJumpStride();

void Doshin::s_jumpStart()
{
	stateAnim.play(carryAnim(*this, 9), 2.0f);
	stateAnim.setNext(&Doshin::s_jumpDo);
	useStrideScale = 1;
	if (helpingBirds) {
		strideScale = 4.0f;
	} else if (airControl) {
		strideScale = 2.0f;
	} else {
		strideScale = normalJumpStride();
	}
}

void Doshin::s_jumpDo()
{
	stateAnim.play(carryAnim(*this, 12), 1.0f);
	float jump = 10.0f + scale;
	if (controller->held & BTN_B) {
		jump += airControl ? 15 : 10;
	}
	vel.y += jump * -gravity;
	stateAnim.setState(&Doshin::s_jumpLoop);
}

void Doshin::s_jumpLoop()
{
	birdFlightMode = 1;
	stats->add(STAT_FLY, 1);
	stateAnim.play(carryAnim(*this, 12), 1.0f);
	if (controller->held & BTN_B) {
		stateAnim.mSpeed = 1.0f;
		if (airControl || helpingBirds) {
			vel.y -= 0.7 * gravity;
		}
		if (helpingBirds && vel.y < 0.0f) {
			vel.y = 0.0f;
		}
	} else {
		stateAnim.mSpeed = 0.0f;
	}
	if ((controller->buttons & BTN_L) && !heldObj && !morphFrame) {
		morphFrame = 100;
		sun->jashinMode = angry ^ 1;
		if (angry) {
			Sodoru::trigger(39);
			sndMgr->playFX(heightIndex >= 10 ? 72 : heightIndex >= 5 ? 71 : 25, false, this);
		} else {
			Sodoru::trigger(38);
			sndMgr->playFX(heightIndex >= 10 ? 70 : heightIndex >= 5 ? 69 : 24, false, this);
		}
	}
	if (onGround) {
		stateAnim.setState(&Doshin::s_jumpEnd);
	}
}

void Doshin::s_jumpEnd()
{
	stopped = true;
	if (stateAnim.mFrame < 20.0f) {
		float z = pos.z;
		float x = pos.x;
		map->moveRadius(x, z, -0.5f * scale, scale * scale);
	}
	stateAnim.play(carryAnim(*this, 15), 1.0f);
	stateAnim.setNext(&Doshin::s_stand);
}

void Doshin::s_pullStart()
{
	useStrideScale = 1;
	float groundHeight = map->getHeight(grabPos.x, grabPos.z, 0);
	if (pos.y - groundHeight > 20.0f) {
		stateAnim.setState(&Doshin::s_pullCancel);
	} else {
		int vertex = map->getVertexIndex(grabPos.x, grabPos.z);
		if (map->getTreasure(vertex)) {
			map->clearTreasure(vertex);
			Object* box = map->createObject('boxS', grabPos.x, grabPos.z);
			if (box) {
				Sodoru::trigger(95);
				sndMgr->playFX(118, false, 0);
				box->vel = front;
				box->vel.scale(2.0f);
				box->vel.y = 20.0f;
				box->pos += box->vel;
			}
		}
		stateAnim.setState(&Doshin::s_pullLoop);
	}
	stateAnim.eventTick();
}

void Doshin::s_pullLoop()
{
	if ((stateAnim.mFrame > 20.0f) & (stateAnim.mFrame < 40.0f)) {
		Vector3 direction(getMoveVector());
		float pull = -(direction.dot(front) / 100.0f);
		if (pull > 0.0f) {
			if (pull > 1.0f) {
				pull = 1.0f;
			}
			float z = grabPos.z;
			float x = grabPos.x;
			map->moveRadius(x, z, pull * scale, scale * scale);
			sndMgr->playFX(56, false, this);
		}
	}
	stateAnim.play(19, 1.0f);
	if (!(controller->held & BTN_A)) {
		stateAnim.setNext(&Doshin::s_pullCancel);
	}
}

static float normalJumpStride()
{
	return 0.5f;
}

void Doshin::s_pullCancel()
{
	stateAnim.start(18, -1.0f);
	stateAnim.setState(&Doshin::s_pullEnd);
}

void Doshin::s_pullEnd()
{
	stateAnim.play(18, -1.0f);
	stateAnim.setNext(&Doshin::s_stand);
}

void Doshin::s_pickupWater()
{
	stopped = true;
	facePickup(false);
	stateAnim.play(23, -1.0f);
	stateAnim.setNext(&Doshin::s_pickupWaterGrab);
}

static inline bool inReach(Doshin& giant, Object* object)
{
	float reach = 60.0f * giant.scale;
	if (giant.grabPos.y - object->pos.y <= object->coll[0].height &&
	    PSVECDistance(&object->pos, &giant.grabPos) <= reach + object->coll[0].radius) {
		return true;
	}
	return false;
}

static inline bool canLift(Doshin& giant, Object* object)
{
	if (giant.viewDist >= object->viewDist || object->isType("spos")) {
		return true;
	}
	return false;
}

void Doshin::s_pickupWaterGrab()
{
	stopped = true;
	Object* object = findPickup(grabPos);
	if (object) {
		if (inReach(*this, object)) {
			if (canLift(*this, object)) {
				pickup(object);
			}
		}
	}
	if (heldObj) {
		stateAnim.setState(&Doshin::s_stand);
		((Animator*)&stateAnim)->update();
	} else {
		stateAnim.start(23, 1.0f);
		stateAnim.setState(&Doshin::s_pickupWaterCancel);
	}
}

void Doshin::s_pickupWaterCancel()
{
	stopped = true;
	stateAnim.setNext(&Doshin::s_stand);
}

static inline float distanceTo(Vector3& to, Vector3& from)
{
	return PSVECDistance(&from, &to);
}

Object* Doshin::findPickup(Vector3& from)
{
	Object* nearby[32];
	Object* closest = 0;
	float minDist = 300.0f;
	int count = objMgr->findClosest(from, minDist, "****", nearby, 32);
	for (int i = 0; i < count; i++) {
		Object* object = nearby[i];
		if (object != this && object->flags2 != 0) {
			float distance = distanceTo(object->pos, from);
			if (distance < minDist) {
				minDist = distance;
				closest = object;
			}
		}
	}
	return closest;
}

static inline void limitStep(Vector3& step, float maxStep)
{
	float length = step.length();
	if (length > maxStep) {
		step.normalize();
		step.scale(maxStep);
	}
}

Object* Doshin::facePickup(bool move)
{
	Vector3 reach = front;
	reach.scale(30.0f * scale);
	reach += pos;
	Object* object = findPickup(reach);
	if (object && faceTo(object, 0.05f, false) && move) {
		Vector3 delta = object->pos;
		delta -= grabPos;
		delta.y = 0.0f;
		limitStep(delta, 3.0f);
		pos += delta;
	}
	return object;
}

void Doshin::s_pickupCant()
{
	stateAnim.play(59, 1.0f);
	if (!(controller->held & BTN_A)) {
		stateAnim.setState(&Doshin::s_pickupCantEnd);
	}
}

void Doshin::s_pickupCantEnd()
{
	stateAnim.play(60, 1.0f);
	stateAnim.setNext(&Doshin::s_stand);
}

static inline void tryPickup(Doshin& giant)
{
	Object* object = giant.facePickup(true);
	if (object) {
		float helpY = giant.birdHelpPos.y;
		float groundY = giant.pos.y;
		float pickupHeight = (helpY + groundY) / 2.0f;
		if (std::fabs(object->pos.y - pickupHeight) < 100.0f && pickupHeight <= water->level) {
			giant.stateAnim.setState(&Doshin::s_pickupWater);
			return;
		}
	}
	giant.stateAnim.state = &Doshin::s_pickupGnd;
}

void Doshin::s_pickupGnd()
{
	stopped = true;
	stateAnim.play(20, 1.0f);
	if (!(controller->held & BTN_A)) {
		stateAnim.mSpeed = -1.0f;
		stateAnim.setNext(&Doshin::s_stand);
	} else {
		facePickup(true);
		stateAnim.setNext(&Doshin::s_pickupGrab);
	}
}

void Doshin::s_pickupCancel()
{
	stopped = true;
	releaseHold(false);
	stateAnim.play(20, -1.0f);
	stateAnim.setNext(&Doshin::s_stand);
}

void Doshin::pickup(Object* object)
{
	if (heldObj) {
		return;
	}
	if (object) {
		sys->getLog(0)->printf("Pickup:\n");
		object->printInfo();
		if (object->isType("man*|wom*")) {
			stats->add(STAT_HOLDHUMAN, 1);
		}
		if (object->isType("tr**")) {
			stats->add(STAT_HOLDTREE, 1);
			Sodoru::trigger(35);
		}
		if (object->isType("flo2")) {
			sndMgr->playFX(161, false, this);
		}
		if (object->isType("spos")) {
			sndMgr->playFX(181, false, this);
		}
		if (!object->pickup()) {
			object = 0;
		}
	}
	heldObj = object;
	if (heldObj) {
		heldObj->refs++;
		heldObj->held = true;
		heldObj->flags2 |= 0x8000;
		sndMgr->playFX(heightIndex >= 10 ? 80 : heightIndex >= 5 ? 79 : 51, false, this);
		float heldMass = heldObj->viewDist;
		heavy = viewDist < 2.0f * heldMass;
	}
}

void Doshin::s_pickupGrab()
{
	stopped = true;
	Object* object = findPickup(grabPos);
	if (object) {
		bool tooHeavy = false;
		if (inReach(*this, object)) {
			if (canLift(*this, object)) {
				pickup(object);
			} else {
				tooHeavy = true;
			}
		}
		if (tooHeavy) {
			sndMgr->playFX(heightIndex >= 10 ? 82 : heightIndex >= 5 ? 81 : 52, false, this);
			Sodoru::trigger(27);
			stateAnim.setState(&Doshin::s_pickupCant);
			stateAnim.eventTick();
			return;
		}
	}
	if (!heldObj) {
		sndMgr->playFX(heightIndex >= 10 ? 88 : heightIndex >= 5 ? 87 : 55, false, this);
		Sodoru::trigger(23);
		stateAnim.setState(&Doshin::s_pullStart);
		stateAnim.eventTick();
	} else {
		if (heavy) {
			stateAnim.play(22, 1.0f);
		} else {
			stateAnim.play(21, 1.0f);
		}
		stateAnim.setNext(&Doshin::s_stand);
		if (!(controller->held & BTN_A)) {
			if (getMoveVector().length() == 0.0f) {
				stateAnim.mSpeed = -1.0f;
				stateAnim.setNext(&Doshin::s_pickupCancel);
			}
		}
	}
}

void Doshin::releaseHold(bool throwObject)
{
	if (heldObj) {
		if (!throwObject) {
			if (heldObj->isType("flo2")) {
				sndMgr->playFX(162, false, this);
			}
			if (heldObj->isType("spos")) {
				sndMgr->playFX(182, false, this);
			}
		}
		if (heldObj->isType("tr**")) {
			Sodoru::trigger(34);
		}
		if (throwObject) {
			sndMgr->playFX(53, false, this);
			Vector3 toss = front;
			float lift = 10.0f;
			toss.scale(5.0f);
			toss.y += lift;
			heldObj->vel = toss;
		}
		heldObj->held = false;
		heldObj->flags2 &= ~0x8000;
		heldObj->refs--;
		heldObj->drop();
		heldObj = 0;
		intangibleFrames = 30;
	}
}

void Doshin::s_drop()
{
	if (heldObj) {
		stopped = true;
		useStrideScale = 1;
		if (heavy) {
			stateAnim.play(24, 1.0f);
		} else {
			stateAnim.play(23, 1.0f);
		}
		if (stateAnim.mFrame > 40.0f) {
			releaseHold(true);
		}
	}
	stateAnim.setNext(&Doshin::s_stand);
}

void Doshin::checkCrush()
{
	float reach = 60.0f * scale;
	Human::scareCloseTo(grabPos, reach, this);
	Object* nearby[32];
	int count = objMgr->findClosest(grabPos, reach, "****", nearby, 32);
	Object* object;
	for (int i = 0; i < count; i++) {
		object = nearby[i];
		if (object != this) {
			float strength = 1.0 - PSVECDistance(&grabPos, &object->pos) / reach;
			if (strength > 0.0f) {
				object->applyForce(Vector3(0.0f, 30.0f * strength, 0.0f), this);
			}
		}
	}
	if (reach < 400.0f) {
		reach = 400.0f;
	}
	map->flattenRadius(grabPos.x, grabPos.y, grabPos.z, reach, 10.0f * scale);
}

void Doshin::s_hitStart()
{
	stopped = true;
	stateAnim.play(30, 1.0f);
	stateAnim.setNext(&Doshin::s_hitLoop);
}

void Doshin::s_hitLoop()
{
	stateAnim.play(31, 1.0f);
	stateAnim.setNext(&Doshin::s_hitEnd);
}

void Doshin::s_hitEnd()
{
	sndMgr->playFX(heightIndex >= 10 ? 20 : heightIndex >= 5 ? 19 : 18, false, this);
	sys->getController(0)->setRumble(3, 5);
	if (grabPos.y < water->level) {
		effMgr->add(5, grabPos, 0.3 * scale, 0);
	} else {
		effMgr->add(8, grabPos, 0.3 * scale, 0);
	}
	checkCrush();
	stateAnim.play(32, 1.0f);
	stateAnim.setNext(&Doshin::s_stand);
	stateAnim.setState(0);
}

void Doshin::s_stumble()
{
	stopped = true;
	releaseHold(true);
	stateAnim.play(33, 1.0f);
	if (controller->buttons & (BTN_STICK_LEFT | BTN_STICK_RIGHT | BTN_STICK_UP | BTN_STICK_DOWN)) {
		stumblePresses++;
	}
	if (stumblePresses > 3) {
		friction = 0.2f;
		stateAnim.setNext(&Doshin::s_stumbleAvoid);
		if (angry) {
			Sodoru::trigger(131);
		} else {
			Sodoru::trigger(127);
		}
	} else {
		friction = 1.0f;
		stateAnim.setNext(&Doshin::s_stumbleFallS);
		if (angry) {
			Sodoru::trigger(132);
		} else {
			Sodoru::trigger(128);
		}
	}
}

void Doshin::s_stumbleAvoid()
{
	stats->add(STAT_AVOIDFALLDOWN, 1);
	stateAnim.setState(&Doshin::s_stand);
}

void Doshin::s_stumbleFallS()
{
	stats->add(STAT_FALLDOWN, 1);
	stateAnim.setState(&Doshin::s_stumbleFall);
}

void Doshin::s_stumbleFall()
{
	if (friction > 0.1) {
		friction -= 0.04;
	}
	if (pitchLimit < 1.5707963267948966) {
		pitchLimit += 0.02;
	}
	stateAnim.play(34, 1.0f);
	stateAnim.setNext(&Doshin::s_fallStart);
}

void Doshin::s_slide()
{
	stateAnim.play(38, 1.0f);
	mode = 3;
	if ((int)stateAnim.mFrame == 50) {
		sndMgr->playFX(48, false, this);
	}
	if (stateAnim.mFrame > 20.0f && stateAnim.mFrame < 60.0f && vel.length() < 2.0f) {
		Vector3 push = front;
		push.scale(2.0f);
		vel += push;
	}
	if (stateAnim.mFrame > 60.0f) {
		stateAnim.mSpeed = 0.0f;
		if (controller->held & BTN_B) {
			if (vel.length() > 2.0f) {
				slideFrames++;
			}
			friction2 = 0.02f;
			friction3 = 0.1f;
			friction = 0.04f;
			if (pos.y < 0.0f) {
				friction3 *= 10.0f;
				friction *= 10.0f;
			}
			pitchLimit = 1.5707964f;
		} else {
			if (slideFrames > stats->get(STAT_HIPSLIDE)) {
				stats->set(STAT_HIPSLIDE, slideFrames);
			}
			stateAnim.setState(&Doshin::s_sitdownEnd);
		}
	} else {
		stopped = true;
	}
}

void Doshin::s_sitdown()
{
	stopped = true;
	releaseHold(true);
	Vector3 seat = side;
	Vector3 back = front;
	seat.scale(40.0f * scale);
	back.scale(-80.0f * scale);
	seat += back;
	seat += pos;
	stateAnim.play(38, 1.0f);
	if ((int)stateAnim.mFrame == 50) {
		sndMgr->playFX(48, false, this);
	}
	if (stateAnim.mFrame > 60.0f) {
		float currentHeight = map->getHeight(pos.x, pos.z, 0);
		float seatHeight = map->getHeight(seat.x, seat.z, 0);
		float drop = std::fabs(seatHeight - currentHeight);
		Object* obstacle = objMgr->findClosest(seat, 60.0f * scale, '****', this);
		if (drop < 20.0f && !obstacle) {
			stateAnim.setNext(&Doshin::s_sleep);
			sndMgr->playFX(49, false, this);
		} else {
			stateAnim.mSpeed = 0.0f;
			if (getMoveVector().length() > 10.0f) {
				stateAnim.setState(&Doshin::s_sitdownEnd);
			}
		}
	}
}

void Doshin::s_sitdownEnd()
{
	friction += 0.01;
	friction3 += 0.1;
	stateAnim.play(38, -1.0f);
	stateAnim.setNext(&Doshin::s_stand);
	idleFrames = 0;
}

void Doshin::s_sleep()
{
	checkGrow(false);
	stats->add(STAT_SLEEP, 1);
	if (pos.y < water->level) {
		Sodoru::trigger(80);
	} else {
		Sodoru::trigger(79);
	}
	Vector3 head = birdHelpPos;
	head.y -= 10.0f * scale;
	effMgr->update(7, head, this, 1.0f);
	stateAnim.play(39, 1.0f);
	sndMgr->playFX(heightIndex >= 10 ? 33 : heightIndex >= 5 ? 32 : 31, false, this);
	if (getMoveVector().length() > 10.0f || objMgr->findClosest(pos, 3000.0f, 'Town', 0)) {
		stateAnim.setNext(&Doshin::s_sleepEnd);
	}
}

void Doshin::s_sleepEnd()
{
	if (stateAnim.mFrame == 0.0f) {
		sndMgr->playFX(heightIndex >= 10 ? 78 : heightIndex >= 5 ? 77 : 50, false, this);
	}
	stateAnim.play(40, 1.0f);
	stateAnim.setNext(&Doshin::s_stand);
	idleFrames = 0;
}

void Doshin::s_fallStart()
{
	stopped = true;
	pitchLimit = 0.7853982f;
	stateAnim.play(35, 1.0f);
	stateAnim.setNext(&Doshin::s_fallLoop);
	if (stateAnim.mFrame == 60.0f) {
		if (inWater) {
			sndMgr->playFX(45, false, this);
		} else {
			sndMgr->playFX(heightIndex >= 10 ? 29 : heightIndex >= 5 ? 29 : 29, false, this);
		}
	}
}

void Doshin::s_fallLoop()
{
	stateAnim.play(36, 1.0f);
	stateAnim.setNext(&Doshin::s_fallEnd);
}

void Doshin::s_fallEnd()
{
	if (friction < 1.0f) {
		friction += 0.01;
	}
	if (pitchLimit > 0.0f) {
		pitchLimit -= 0.02;
	}
	stateAnim.play(37, 1.0f);
	stateAnim.setNext(&Doshin::s_stand);
}

void Doshin::s_transform()
{
	stopped = true;
	stateAnim.play(29, 1.0f);
	stateAnim.setNext(&Doshin::s_stand);
}

void Doshin::s_growStart()
{
	stopped = true;
	releaseHold(true);
	stateAnim.play(41, 1.0f);
	stateAnim.setNext(&Doshin::s_growLoop);
	doshCam->setMode(CAM_GROW, this);
}

void Doshin::s_growLoop()
{
	stateAnim.play(42, 1.0f);
	stateAnim.setNext(&Doshin::s_growEnd);
}

void Doshin::s_growEnd()
{
	stateAnim.play(43, 1.0f);
	stateAnim.setNext(&Doshin::s_stand);
}

void Doshin::s_punchStart()
{
	stopped = true;
	releaseHold(true);
	stateAnim.play(44, 1.0f);
	stateAnim.setNext(&Doshin::s_punch1);
	if (!shock) {
		shock = new DoshShock(collRadius);
		shock->pos = rightHand;
		map->updateObject(shock);
	}
	if (shock) {
		shock->pos = rightHand;
	}
}

void Doshin::s_punch1()
{
	if (shock) {
		shock->pos = rightHand;
	}
	if (stateAnim.mFrame > 30.0f && shock) {
		sndMgr->playFX(144, true, this);
		sys->getController(0)->setRumble(3, 5);
		shock->extraParticles = false;
		shock->vel = front;
		shock->vel.scale(shock->collRadius / 10.0f);
		shock = 0;
	}
	birdFlightMode = 5;
	stateAnim.play(45, 1.0f);
	stateAnim.setNext(&Doshin::s_punch1End);
}

void Doshin::s_punch2()
{
	if (shock) {
		shock->pos = leftHand;
	}
	if (stateAnim.mFrame > 30.0f && shock) {
		sndMgr->playFX(144, true, this);
		sys->getController(0)->setRumble(3, 5);
		shock->extraParticles = false;
		shock->vel = front;
		shock->vel.scale(shock->collRadius / 10.0f);
		shock = 0;
	}
	birdFlightMode = 5;
	stateAnim.play(47, 1.0f);
	stateAnim.setNext(&Doshin::s_punch2End);
}

void Doshin::s_punch1End()
{
	if (shock) {
		sndMgr->playFX(144, true, this);
		sys->getController(0)->setRumble(3, 5);
		shock->extraParticles = false;
		shock->vel = front;
		shock->vel.scale(shock->collRadius / 10.0f);
		shock = 0;
	}
	if (controller->held & BTN_A) {
		if (!shock) {
			shock = new DoshShock(collRadius);
			shock->pos = leftHand;
			map->updateObject(shock);
		}
		stateAnim.setState(&Doshin::s_punch2);
		s_punch2();
	} else {
		stateAnim.play(46, 1.0f);
		stateAnim.setNext(&Doshin::s_stand);
		stateAnim.setState(0);
	}
}

void Doshin::s_punch2End()
{
	if (shock) {
		sndMgr->playFX(144, true, this);
		sys->getController(0)->setRumble(3, 5);
		shock->extraParticles = false;
		shock->vel = front;
		shock->vel.scale(shock->collRadius / 10.0f);
		shock = 0;
	}
	if (controller->held & BTN_A) {
		if (!shock) {
			shock = new DoshShock(collRadius);
			shock->pos = rightHand;
			map->updateObject(shock);
		}
		stateAnim.setState(&Doshin::s_punch1);
		s_punch1();
	} else {
		stateAnim.play(48, 1.0f);
		stateAnim.setNext(&Doshin::s_stand);
		stateAnim.setState(0);
	}
}

void Doshin::procEvent(int event)
{
	if (event == EVT_DAY_END) {
		heightIndex = 0;
		hate = 0;
		love = 0;
		angry = false;
		sunsetGift = false;
	}
}

void Doshin::load(Stream* file)
{
	int tag;
	while ((tag = file->readInt()) != 0) {
		switch (tag) {
		case 'DCAM':
			doshCam->pitch = file->readFloat();
			doshCam->yaw = file->readFloat();
			doshCam->distance = file->readFloat();
			doshCam->wantedPitch = doshCam->pitch;
			doshCam->wantedYaw = doshCam->yaw;
			doshCam->wantedDistance = doshCam->distance;
			break;
		case 'SCAL':
			heightIndex = file->readInt();
			break;
		case 'LOVE':
			love = file->readInt();
			hate = file->readInt();
			doshOverlay->setIcons(love, hate);
			break;
		case 'SBAD':
			morphFrame = 1;
			sun->jashinMode = true;
			sun->fade14C = 1.0f;
			break;
		case 'NBOX':
			sunsetGift = true;
			break;
		}
	}
}

void Doshin::save(Stream* file)
{
	file->writeInt('DCAM');
	file->writeFloat(doshCam->pitch);
	file->writeFloat(doshCam->yaw);
	file->writeFloat(doshCam->distance);
	file->writeInt('SCAL');
	file->writeInt(heightIndex);
	file->writeInt('LOVE');
	file->writeInt(love);
	file->writeInt(hate);
	if (angry) {
		file->writeInt('SBAD');
	}
	if (sunsetGift) {
		file->writeInt('NBOX');
	}
	file->writeInt(0);
}

DoshStartObject::DoshStartObject() : Object('spos')
{
	flags2 = 1;
	flags |= OBJ_SHADOW;
	flags &= ~OBJ_KILL_BELOW;
	friction = 1.0f;
}

void DoshStartObject::procEvent(int event)
{
	if (event == EVT_SAVE) {
		pos = startPos;
		mapBlockIdx = 0;
	}
}

void DoshStartObject::update()
{
	if (blockActive) {
		Object::update();
	}
#ifdef VERSION_PAL
	if (mapBlockIdx != 64 && onGround) {
#else
	if (mapBlockIdx != 64) {
#endif
		startPos = pos;
	}
	if (pos.y < -10000.0f) {
		pos = startPos;
		pos.y += 5000.0f;
	}
}

Vector3 DoshStartObject::getStartPos()
{
	Vector3 p(0.0f, 0.0f, 0.0f);
	p -= pos;
	p.normalize();
	p.scale(200.0f);
	p += pos;
	return p;
}
