#include <math.h>
#include <stdlib.h>
#include "Kyojin/camera.hpp"
#include "Kyojin/dosh.hpp"
#include "Kyojin/game.hpp"
#include "Kyojin/gamemode.hpp"
#include "Kyojin/gfx.hpp"
#include "Kyojin/human.hpp"
#include "Kyojin/map.hpp"
#include "Kyojin/musyxmgr.hpp"
#include "Kyojin/hud.hpp"
#include "Kyojin/smoke.hpp"
#include "Kyojin/statsoverlay.hpp"
#include "Kyojin/sys.hpp"
#include "Kyojin/texture.hpp"
#include "Kyojin/water.hpp"

Texture* DoshShock::tex;

DoshCamera::DoshCamera()
{
	wantedPitch = pitch = 0.0f;
	wantedYaw = yaw = 3.1415927f;
	wantedDistance = distance = 1000.0f;
	defaultMode = currentMode = CAM_FOLLOW;
	holdFrames = townIndex = 0;
	sweep = tilt = sweepSpeed = 0.0f;
	subject = defaultFocus = 0;
	modeFrames = 0;
	mode = 0;
	outside = false;
}

void DoshCamera::setDefaultMode(int nextMode, Object* nextFocus)
{
	defaultMode = nextMode;
	defaultFocus = nextFocus;
}

void DoshCamera::setMode(int nextMode, Object* nextFocus)
{
	if (nextMode != currentMode) {
		holdFrames = townIndex = 0;
		sweep = tilt = sweepSpeed = 0.0f;
		currentMode = nextMode;
		subject = nextFocus;
		modeFrames = 0;
		if (currentMode == CAM_TOWN_TOUR) {
			townCount = objMgr->find('Town', towns, 32);
		}
	}
}

static inline float stickDelta(const int& axis)
{
	return axis / 4000.0f;
}

static inline void resetMode(DoshCamera* camera)
{
	camera->setMode(camera->defaultMode, camera->defaultFocus);
}

static inline void setVector(Vector3& v, float x, float y, float z)
{
	v.x = x;
	v.y = y;
	v.z = z;
}

static inline void rotateAxis(Matrix& matrix, Vector3& axis, float angle, Matrix& rotation)
{
	PSMTXRotAxisRad(rotation.m, &axis, angle);
	PSMTXConcat(matrix.m, rotation.m, matrix.m);
}

static inline void applyView(Camera& camera, Vector3& eye, Vector3& look, Vector3& up)
{
	camera.pos = eye;
	camera.target = look;
	up.set(0.0f, 1.0f, 0.0f);
	if (camera.pos.x == camera.target.x && camera.pos.z == camera.target.z) {
		camera.target.x += 10.0;
		camera.target.z += 10.0;
	}
	C_MTXLookAt(camera.view.m, &camera.pos, &up, &camera.target);
}

void DoshCamera::update()
{
	float orbitDistance, angle;
	int clearance = 100;
	Vector3 look, eye;
	char padEye[4];
	Matrix transform;
	Vector3 offset, forward;
	char padAxis[4];
	Vector3 vertical, horizontal;
	Matrix turn, tiltMatrix;
	char padTurns[8];
	Vector3 highX, highY;
	Matrix highView;
	Vector3 focusX, focusY;
	Matrix focusView;
	Vector3 townX, townY;
	Matrix townView;
	Matrix highYaw, highPitch, focusYaw, focusPitch, townYaw, townPitch;
	Vector3 up;
	char padView[4];
	modeFrames++;
	switch (currentMode) {
	case CAM_INTRO:
		if (holdFrames++ > 2400) {
			resetMode(this);
		}
		look = subject->pos;
		eye = pos;
		look.y += 100.0f;
		break;
	case CAM_FOLLOW: {
		Controller* pad = sys->getController(0);
		int held = pad->held;
		if (fabs((double)pad->subStickX) > 20.0) {
			wantedYaw += stickDelta(pad->subStickX);
		}
		if (fabs((double)pad->subStickY) > 20.0) {
			wantedPitch -= stickDelta(pad->subStickY);
		}
		if (held & BTN_UP) {
			wantedDistance -= distance / 50.0f;
		}
		if (held & BTN_DOWN) {
			wantedDistance += distance / 50.0f;
		}
		if (wantedPitch > 0.2) {
			wantedPitch = 0.2f;
		}
		if (wantedPitch < -1.0) {
			wantedPitch = -1.0f;
		}
		if (wantedDistance < 700.0f) {
			wantedDistance = 700.0f;
		}
		if (wantedDistance > 3500.0f) {
			wantedDistance = 3500.0f;
		}
		distance += 0.2f * (wantedDistance - distance);
		pitch += 0.2f * (wantedPitch - pitch);
		yaw += 0.2f * (wantedYaw - yaw);
		setVector(eye, 0.0f, 0.0f, distance);
		transform.identity();
		float manualAngle = yaw;
		setVector(vertical, 0.0f, 1.0f, 0.0f);
		rotateAxis(transform, vertical, manualAngle, turn);
		manualAngle = pitch;
		setVector(horizontal, 1.0f, 0.0f, 0.0f);
		rotateAxis(transform, horizontal, manualAngle, tiltMatrix);
		PSMTXMultVec(transform.m, &eye, &eye);
		look = subject->pos;
		look.y += 150.0f;
		eye += look;
		break;
	}
	case 12: {
		look = subject->pos;
		look.y += 20.0f * subject->scale;
		eye = look;
		offset = subject->front;
		offset.scale(100.0f + sweep);
		eye += offset;
		eye.y += sweep / 4.0f;
		sweep += 2.0f;
		if (modeFrames > 240) {
			resetMode(this);
		}
		break;
	}
	case CAM_GROW: {
		eye = subject->pos;
		forward = subject->front;
		forward.scale(150.0f * subject->scale);
		eye += forward;
		eye.y -= 300.0f;
		clearance = 50;
		look = subject->pos;
		look.y += 20.0f * subject->scale;
		if (modeFrames > 180) {
			resetMode(this);
		}
		break;
	}
	case CAM_SUNSET:
		eye = subject->pos;
		eye.x += 200.0f * subject->scale;
		eye.z += 10.0f * subject->scale;
		eye.y += sweep;
		look = sun->sunPos;
		if (look.y < 0.0f) {
			look.y = 0.0f;
		}
		clearance = 50;
		if (holdFrames++ == 1800) {
			statsPage->startAuto();
			if (objMgr->find('Town', (Object*)0)) {
				setMode(CAM_TOWN_TOUR, 0);
			}
		} else {
			sweep += 0.5;
		}
		break;
	case 6:
		eye = subject->pos;
		look = subject->pos;
		if (sweep > 1000.0f) {
			eye.x += 10.0f + (sweep - 1000.0f);
			look.y += (sweep - 1000.0f) / 2.0f;
			eye.y += 2000.0f - (sweep - 1000.0f) / 2.0f;
		} else {
			eye.x += 10.0f;
			eye.y += 1000.0f + sweep;
		}
		clearance = 50;
		sweep += 10.0f;
		if (modeFrames > 420) {
			resetMode(this);
		}
		break;
	case 8: {
		orbitDistance = 1000.0f - sweepSpeed;
		if (tilt < 1.5707963267948966) {
			tilt += 0.002;
		}
		highView.identity();
		angle = sweep;
		highY.set(0.0f, 1.0f, 0.0f);
		rotateAxis(highView, highY, angle, highYaw);
		angle = -0.5 + tilt / 4.0f;
		highX.set(1.0f, 0.0f, 0.0f);
		rotateAxis(highView, highX, angle, highPitch);
		sweep += 0.005f;
		eye.x = 0.0f;
		eye.y = 0.0f;
		eye.z = 1000.0f;
		PSMTXMultVec(highView.m, &eye, &eye);
		look = subject->pos;
		look.y += orbitDistance;
		eye += look;
		sweepSpeed += 2.0f;
		if (modeFrames > 420) {
			resetMode(this);
		}
		break;
	}
	case CAM_ROCKET:
		eye = subject->pos;
		look = subject->pos;
		eye.z += 300.0f;
		eye.x += 300.0f - sweep / 2.0f;
		eye.y = 3000.0f - sweep;
		sweep += 1.0f;
		break;
	case 7:
		eye = subject->pos;
		look = subject->pos;
		eye.x += 2000.0f + sweep;
		eye.y += 1000.0f + sweep;
		sweep += 2.0f;
		if (modeFrames > 300) {
			resetMode(this);
		}
		break;
	case 3: {
		orbitDistance = 2000.0 * (1.0 - sinf(tilt)) + 4.0f * subject->radius;
		if (tilt < 1.5707963267948966) {
			tilt += 0.002;
		}
		focusView.identity();
		angle = sweep;
		focusY.set(0.0f, 1.0f, 0.0f);
		rotateAxis(focusView, focusY, angle, focusYaw);
		angle = -0.5 + tilt / 4.0f;
		focusX.set(1.0f, 0.0f, 0.0f);
		rotateAxis(focusView, focusX, angle, focusPitch);
		sweep += 0.005f;
		eye.x = 0.0f;
		eye.y = 0.0f;
		eye.z = orbitDistance;
		PSMTXMultVec(focusView.m, &eye, &eye);
		look = subject->pos;
		look.y += 200.0f;
		eye += look;
		if (modeFrames > 600) {
			resetMode(this);
		}
		break;
	}
	case CAM_TOWN_TOUR:
		if (townCount) {
			if (holdFrames++ > 1200) {
				sweep = tilt = 0.0f;
				holdFrames = 0;
				townIndex = (townIndex + 1) % townCount;
			}
			subject = towns[townIndex];
			orbitDistance = 2000.0f + 1000.0f * cosf(sweep);
			if (tilt < 1.5707963267948966) {
				tilt += 0.002;
			}
			townView.identity();
			angle = sweep;
			townY.set(0.0f, 1.0f, 0.0f);
			rotateAxis(townView, townY, angle, townYaw);
			angle = -0.5 + tilt / 4.0f;
			townX.set(1.0f, 0.0f, 0.0f);
			rotateAxis(townView, townX, angle, townPitch);
			sweep += 0.005f;
			eye.x = 0.0f;
			eye.y = 0.0f;
			eye.z = orbitDistance;
			PSMTXMultVec(townView.m, &eye, &eye);
			look = subject->pos;
			float height = 0.0f;
			look.y += height;
			eye += look;
		}
		break;
	case CAM_ZOOM_WAIT:
		if (modeFrames > 100) {
			setMode(CAM_ZOOM_IN, subject);
		}
		break;
	case CAM_ZOOM_IN:
	case CAM_MONUMENT:
		look = subject->pos;
		eye = look;
		eye.y += 17000.0f + sweep;
		eye.z += 10.0f;
		if (eye.y < 10000.0f) {
			if (sweepSpeed < 0.01) {
				sweepSpeed += 0.001;
			}
			float radius = 500.0f * tilt + 10.0f;
			eye.x += radius * sinf(tilt);
			eye.z += radius * cosf(tilt);
			tilt += sweepSpeed;
			float drop = 55.0f - 25.0f * tilt;
			if (drop < 0.0f) {
				drop = 0.0f;
			}
			sweep -= 5.0f + drop;
		} else {
			sweep -= 60.0f;
		}
		if (modeFrames > 180) {
			subject->procEvent(EVT_CAMERA_ARRIVED);
		}
		if (currentMode == CAM_MONUMENT) {
			if (modeFrames > 1200) {
				currGameMode->procEvent(GAME_END_DAY);
			}
		} else if (modeFrames > 720) {
			resetMode(this);
			niceMap->zooming = false;
		}
		break;
	}

	mode = map->getVertexIndex(eye.x, eye.z);
	float ground = map->getHeight(eye.x, eye.z, 0);
	int ambience = 0;
	float volume = 1.0f;
	if (!sun->night) {
		if (pos.y < water->level) {
			ambience = 16;
		} else if (ground < water->level) {
			ambience = 14;
			volume -= pos.y / 3000.0f;
		} else {
			ambience = 18;
			volume -= (pos.y - 1000.0f) / 3000.0f;
		}
	}
	if (volume > 1.0f) {
		volume = 1.0f;
	}
	if (volume < 0.1) {
		volume = 0.1f;
	}
	sndMgr->setEnvGroup(ambience, volume);

	if (eye.y - ground < clearance) {
		eye.y = ground + clearance;
	}
	outside = false;
	underwater = false;
	if (eye.y < water->level) {
		underwater = true;
		if (mode >= 0) {
			outside = true;
		} else if (eye.y < -200.0f) {
			eye.y = -200.0f;
		}
	}
	if (dosh->quakeFrame) {
		int strength = dosh->quakeFrame;
		if (strength > 300) {
			strength = 600 - strength;
		}
		eye.x += 2.0f * (strength / 100.0f) * ((rand() & 255) / 256.0f - 0.5);
		eye.y += 2.0f * (strength / 100.0f) * ((rand() & 255) / 256.0f - 0.5);
		eye.z += 2.0f * (strength / 100.0f) * ((rand() & 255) / 256.0f - 0.5);
		look.x += 2.0f * (strength / 100.0f) * ((rand() & 255) / 256.0f - 0.5);
		look.y += 2.0f * (strength / 100.0f) * ((rand() & 255) / 256.0f - 0.5);
		look.z += 2.0f * (strength / 100.0f) * ((rand() & 255) / 256.0f - 0.5);
	}
	applyView(*this, eye, look, up);
}

void SmokeInst::init(Vector3& p, int frames, int type)
{
	for (int i = 0; i < 16; i++) {
		if (type == 1 || type == 2) {
			particles[i].life = -(i * 32);
		} else {
			particles[i].life = 0.0f;
		}
	}
	lifetime = frames;
	flags |= OBJ_SORTED;
	style = type;
	flags |= OBJ_ACTIVE;
	age = 0;
	submerged = false;
	windAngle = (float)(rand() & 4095) * 0.0015339807878856412;
	windStrength = 0.0f;
	moveTo(p);
}

void SmokeInst::update()
{
	if (!lifetime) {
		return;
	}
	windAngle += 0.005 * ((float)(rand() & 4095) * 0.0015339807878856412 - 3.141592653589793);
	Vector2 direction;
	Vector2 wind;
	direction.x = sinf(windAngle);
	wind.x = windStrength * direction.x;
	direction.y = -cosf(windAngle);
	wind.y = windStrength * direction.y;
	float height = map->getHeight(pos.x, pos.z, 0);
	submerged = height < 0.0f;
	if (style != 2) {
		pos.y = height;
	}
	for (int i = 0; i < 16; i++) {
		Smoke& s = particles[i];
		if (s.life > 0.0f) {
			s.pos += s.vel;
			float amount = 1.0 - s.life / 512.0f;
			s.vel.x += wind.x * amount;
			s.vel.z += wind.y * amount;
			if (s.size < 4000.0f) {
				s.size += growth;
			}
			s.life -= s.decay;
			if (s.life <= 0.0f) {
				regen(i);
			}
		} else if (s.life == 0.0f) {
			regen(i);
		} else {
			s.life += 1.0f;
		}
	}
	lifetime--;
	if (!lifetime) {
		flags &= ~OBJ_ACTIVE;
	}
	map->updateObject(this);
	age++;
	if (age == 300 && (style == 1 || style == 0)) {
		int vertex = map->getVertex(pos.x, pos.z);
		map->colourVertex(vertex, 1, 5, 1);
	}
}

void SmokeInst::draw(Gfx& gfx)
{
	if (!onScreen(gfx)) {
		return;
	}
	if (style == 3) {
		gfx.useMaterial(&smokeMgr->fireMat);
	} else {
		gfx.useMaterial(&smokeMgr->mat);
	}
	for (int i = 0; i < 16; i++) {
		Smoke& s = particles[i];
		if (s.life > 0.0f) {
			Matrix m;
			if (style == 3) {
				Texture* tex = smokeMgr->fireMat.tex[0];
				tex->tile = 23 - (int)s.life % 24;
				gfx.useTexture(tex, 0);
				Colour c = smokeMgr->fireMat.colour;
				c.a = (int)s.life * 2;
				gfx.setColour(c);
			} else {
				int alpha = s.life;
				if ((int)s.life > 255) {
					alpha = 255;
				}
				Colour c(s.shade, s.shade, s.shade, alpha);
				c *= sun->light.colour;
				gfx.setColour(c);
			}
			m.identity();
			m.translate(s.pos);
			gfx.rotToView(&m);
			gfx.loadMatrix(&m, true);
			char padColour[1];
			gfx.drawRectangle(-s.size / 2.0f, 0.0f, s.size, -s.size);
		}
	}
}

void SmokeInst::regen(int index)
{
	if (submerged) {
		return;
	}
	float size, speed, rise;
	bool burst;
	windStrength = 0.01f;
	float fade = 1.0f;
	float angle;
	int shade = (rand() & 63) + 20;
	float height = 0.0f;
	int life = 512;
	bool centered;
	switch (style) {
	case 0:
		size = 2.0f;
		speed = 5.0f;
		rise = 5.0f;
		burst = false;
		centered = false;
		windStrength = 0.02f;
		growth = 4.0f;
		fade = 0.1f;
		break;
	case 1:
		size = 1.0f;
		speed = 2.0f;
		rise = 0.2f;
		burst = true;
		centered = false;
		windStrength = 0.0f;
		growth = 0.5f;
		shade = (rand() & 63) + 20;
		break;
	case 2:
		size = 0.2f;
		speed = 0.5f;
		rise = 1.0f;
		burst = false;
		centered = true;
		growth = 0.5f;
		shade = 150;
		break;
	case 3:
		size = 1.5f;
		speed = 0.5f;
		rise = 0.5f;
		burst = true;
		centered = false;
		windStrength = 0.0f;
		growth = 0.0f;
		shade = (rand() & 63) + 20;
		height = 100.0f;
		life = 127;
		break;
	}
	Smoke& s = particles[index];
	if (lifetime < 900) {
		s.life = -1000000.0f;
		return;
	}
	s.life = life;
	s.pos = pos;
	s.pos.y += height;
	if (!centered) {
		angle = (float)(rand() & 4095) * 0.0015339807878856412;
		float x = sinf(angle);
		float z = cosf(angle);
		int radius = (index + 2) * 6;
		Vector2 offset(radius * -x, radius * z);
		s.pos.x += offset.x;
		s.pos.z += offset.y;
	}
	s.shade = shade;
	s.size = size * ((rand() & 127) + 100);
	float extra = (16 - index) / 16.0f;
	extra *= speed;
	float dy = extra + rise;
	setVector(s.vel, 0.0f, dy, 0.0f);
	if (burst && age < 10 && index > 8) {
		s.size *= 4.0f;
		if (index > 12) {
			s.vel.y *= 4.0f;
		}
	}
	s.decay = s.vel.y * fade;
}

inline SmokeInst::SmokeInst() : Object('part')
{
	radius = 300.0f;
	viewDist = 10000.0f;
}

SmokeMgr::SmokeMgr()
{
	for (int i = 0; i < 20; i++) {
		instances[i].lifetime = 0;
	}
}

void SmokeMgr::initGfx(Gfx& gfx)
{
	mat.addTexture(gfx.loadTexture("/doshin/shapes/eff/e001.tpl"));
	mat.mode = 3;
	mat.blend = 6;
	mat.type = 2;
	fireMat.addTexture(gfx.loadTexture("/doshin/textures/fire24.tpl"));
	fireMat.mode = 3;
	fireMat.blend = 6;
	fireMat.type = 7;
	fireMat.colour.set(255, 100, 50, 255);
}

bool SmokeMgr::isActive(int index)
{
	return instances[index].lifetime > 0;
}

void SmokeMgr::stop(int index)
{
	instances[index].lifetime = 900;
}

void SmokeMgr::set(int index, Vector3& p)
{
	instances[index].pos = p;
}

int SmokeMgr::add(Vector3& p, int seconds, int style)
{
	for (int i = 0; i < 20; i++) {
		if (!instances[i].lifetime) {
			instances[i].init(p, seconds * 60, style);
			return i;
		}
	}
	return -1;
}

DoshShock::DoshShock(float r) : Object('shck')
{
	setRadius(r);
	flags2 = 0;
	life = 180;
	viewDist = 1000.0f;
	flags |= OBJ_SORTED | OBJ_SHOCKWAVE;
	frame = 0;
	scale = 0.0f;
	extraParticles = true;
#ifdef VERSION_PAL
	gravity = 0.0f;
#endif
}

void DoshShock::loadTextures(Gfx& gfx)
{
	tex = gfx.loadTexture("/doshin/shapes/eff/e070.tpl");
}

void DoshShock::draw(Gfx& gfx)
{
	if (onScreen(gfx)) {
		if (screenW > 150.0f) {
			currGameMode->setSafetyFade();
		}
		Material mat;
		mat.mode = 2;
		mat.type = 7;
		mat.blend = 6;
		mat.addTexture(tex);
		tex->tile = frame;
		Matrix m;
		m.identity();
		m.translate(pos);
		gfx.rotToView(&m);
		gfx.loadMatrix(&m, true);
		gfx.useMaterial(&mat);
		float size = 15.0f * scale;
		gfx.drawRectangle(-size, size, 2.0f * size, 2.0f * -size);
	}
	frame = (frame + 1) % 4;
}

void DoshShock::update()
{
	if (scale > 0.0f) {
		light.colour = Colour::WHITE;
		light.type = 2;
		light.pos = pos;
		light.nearDist = 10.0f * scale;
		light.farDist = 200.0f * scale;
		lightMgr->addLight(&light);
	}
	float maxScale = collRadius / 10.0f;
	vel.y = 0.0f;
	int depth = collRadius / 20.0f;
	if (life < 50) {
		depth = depth * life / 50.0;
		scale *= 0.95;
	} else if (scale < maxScale) {
		scale += 1.0f;
	}
	if (extraParticles) {
		partMgr->add(pos);
	}
	partMgr->add(pos);
	float height = map->getHeight(pos.x, pos.z, 0);
	float offset = pos.y - collRadius / 2.0f - height;
	if (offset <= 0.0f && height > -50.0f) {
		pos.y -= offset;
		map->moveRadius(pos.x, pos.z, -depth, collRadius);
	}
	Object* objects[32];
	int count = objMgr->findClosest(pos, collRadius, "****", objects, 32);
	for (int i = 0; i < count; i++) {
		Object* object = objects[i];
		if (object->flags2 == 0 || object->viewDist >= 10000.0f || object->flags2 == 2) {
			continue;
		}
		Vector3 force = object->pos;
		force -= pos;
		force.normalize();
		force.scale(30.0f);
		object->applyForce(force, this);
	}
#ifdef VERSION_PAL
	if (dosh->shock != this)
#endif
	{
		if (pos.y < water->level) {
			life -= 4;
		} else {
			life--;
		}
		if (life <= 0) {
			kill();
		}
	}
	simpleUpdate();
}

FeelingMgr::FeelingMgr()
{
	for (int i = 0; i < 21; i++) {
		feelings[i].age = 0;
	}
}

void FeelingMgr::add(Vector3& p, int type)
{
	if (sun->timeInSeconds() >= 1620.0f) {
		return;
	}
	for (int i = 0; i < 21; i++) {
		Feeling& f = feelings[i];
		if (!f.age) {
			f.age = 1;
			f.nearFrames = 0;
			f.pos = p;
			f.pos.y += 50.0f;
			f.icon = type - 1;
			f.size = 0.0f;
			f.vel.x = 0.0f;
			f.vel.y = 0.5f;
			f.vel.z = 0.0f;
			f.dist = 0.0f;
			f.giveFrames = 0;
			return;
		}
	}
}

void FeelingMgr::update()
{
	for (int i = 0; i < 21; i++) {
		Feeling& f = feelings[i];
		if (!f.age) {
			continue;
		}
		switch (f.icon) {
		case 0:
		case 1:
			if (f.age > 120) {
				Vector3 delta = dosh->pos;
				delta.y += 20.0f * dosh->scale;
				delta -= f.pos;
				char padDelta[8];
				f.dist = delta.length();
				if (f.dist < 200.0f) {
					setVector(delta, -delta.z, delta.y, delta.x);
				}
				if (delta.length() > 0.5f) {
					delta.normalize();
					delta.scale(0.5f);
				}
				if (!f.giveFrames) {
					f.vel += delta;
					if (f.vel.length() > 15.0f) {
						f.vel.normalize();
						f.vel.scale(15.0f);
					}
					if (f.pos.y < map->getHeight(f.pos.x, f.pos.z, 0) + 4.0f * f.size) {
						f.vel.y += 0.5;
					}
				} else {
					f.giveFrames++;
					f.vel.scale(0.9f);
				}
				if (f.dist < 1000.0f) {
					f.nearFrames++;
				}
			}
			if (f.size < 50.0f) {
				f.size += 1.0f;
			}
			f.age++;
			f.pos += f.vel;
			if (f.age > 1800 || f.dist > 5000.0f) {
				f.age = 0;
			}
			break;
		}
	}
}

static inline float screenWidth(float x, float width)
{
	return x - width / 2.0f;
}

void FeelingMgr::draw(Gfx& gfx)
{
	for (int i = 0; i < 21; i++) {
		Feeling& f = feelings[i];
		if (!f.age) {
			continue;
		}
		Matrix m;
		m.identity();
		m.translate(f.pos);
		gfx.rotToView(&m);
		gfx.loadMatrix(&m, true);
		Material mat;
		mat.mode = 2;
		mat.zMode = 2;
		mat.alpha = 50;
		mat.addTexture(Human::icons[f.icon]);
		gfx.useMaterial(&mat);
		float half = f.size / 2.0f;
		gfx.drawRectangle(-half, half, f.size, -f.size);
		if (f.icon <= 1) {
			if (f.nearFrames > 300 && doshOverlay->canGive(f.icon + 1)) {
				if (!f.giveFrames) {
					f.giveFrames = 1;
				}
				if (f.giveFrames > 30) {
					Vector3 view = f.pos;
					PSMTXMultVec(gfx.getViewMtx()->m, &view, &view);
					Vector2 screen;
					char padScreen[8];
					float size;
					if (view.z > 0.0f) {
						screen.x = 320.0f;
						screen.y = 500.0f;
						size = 0.0f;
					} else {
						Vector3 p = f.pos;
						gfx.projectWorld(p);
						Vector3 extent(f.size, 0.0f, view.z);
						gfx.projectView(extent);
						size = screenWidth(extent.x, gfx.viewW);
						screen.x = p.x;
						screen.y = p.y;
					}
					dosh->give(screen, f.icon + 1, size);
					f.age = 0;
				}
			} else {
				f.giveFrames = 0;
			}
		}
	}
}

ParticleMgr::ParticleMgr()
{
	for (int i = 0; i < 200; i++) {
		particles[i].life = 0;
	}
	numActive = 0;
}

void ParticleMgr::add(Vector3& p)
{
	for (int i = 0; i < 200; i++) {
		Particle& particle = particles[i];
		if (!particle.life) {
			particle.pos = p;
			float speed = 10.0f;
			Vector3 velocity;
			velocity.x = speed * ((rand() & 255) / 256.0f - 0.5);
			velocity.y = speed * ((rand() & 255) / 256.0f - 0.5);
			velocity.z = speed * ((rand() & 255) / 256.0f - 0.5);
			particle.vel = velocity;
			particle.life = 50;
			numActive++;
			return;
		}
	}
}

void ParticleMgr::update()
{
	if (!numActive) {
		return;
	}
	for (int i = 0; i < 200; i++) {
		Particle& p = particles[i];
		if (p.life) {
			p.life--;
			p.pos += p.vel;
			p.vel.x *= 0.95;
			p.vel.z *= 0.95;
			p.vel.y -= 0.1;
			if (!p.life) {
				numActive--;
			}
		}
	}
}

void ParticleMgr::draw(Gfx& gfx)
{
	if (!numActive) {
		return;
	}
	Material material;
	material.mode = 3;
	material.type = 7;
	material.blend = 6;
	material.addTexture(DoshShock::tex);
	gfx.useMaterial(&material);
	for (int i = 0; i < 200; i++) {
		Particle& p = particles[i];
		if (p.life) {
			Matrix m;
			m.identity();
			m.translate(p.pos);
			gfx.rotToView(&m);
			gfx.loadMatrix(&m, true);
			float size = 64.0f;
			int alpha = 255;
			if (p.life < 32) {
				size = p.life * 2;
				alpha = p.life * 8;
			}
			Colour colour(255, 100, 50, alpha);
			gfx.setColour(colour);
			gfx.drawRectangle(-size, size, 2.0f * size, 2.0f * -size);
		}
	}
}

ParticleMgr::~ParticleMgr() {}
