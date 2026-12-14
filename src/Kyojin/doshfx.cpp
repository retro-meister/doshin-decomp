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
	pitch = wantedPitch = 0.0f;
	yaw = wantedYaw = 3.1415927f;
	distance = wantedDistance = 1000.0f;
	currentMode = defaultMode = 1;
	townIndex = holdFrames = 0;
	sweepSpeed = tilt = sweep = 0.0f;
	defaultFocus = subject = 0;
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
		townIndex = holdFrames = 0;
		sweepSpeed = tilt = sweep = 0.0f;
		currentMode = nextMode;
		subject = nextFocus;
		modeFrames = 0;
		if (currentMode == 5) {
			townCount = objMgr->find('Town', towns, 32);
		}
	}
}

static inline Vector3 orbit(float yaw, float pitch, float distance)
{
	Matrix transform;
	transform.identity();
	Matrix turn;
	Vector3 axis;
	axis.set(0.0f, 1.0f, 0.0f);
	PSMTXRotAxisRad(turn.m, &axis, yaw);
	PSMTXConcat(transform.m, turn.m, transform.m);
	axis.set(1.0f, 0.0f, 0.0f);
	PSMTXRotAxisRad(turn.m, &axis, pitch);
	PSMTXConcat(transform.m, turn.m, transform.m);
	Vector3 eye(0.0f, 0.0f, distance);
	PSMTXMultVec(transform.m, &eye, &eye);
	return eye;
}

void DoshCamera::update()
{
	int clearance = 100;
	Vector3 eye = pos;
	Vector3 look = target;
	modeFrames++;
	switch (currentMode) {
	case 0:
		if (holdFrames++ > 2400) {
			setMode(defaultMode, defaultFocus);
		}
		look = subject->pos;
		look.y += 100.0f;
		break;
	case 1: {
		Controller* pad = sys->getController(0);
		int held = pad->held;
		if (fabs((double)pad->subStickX) > 20.0) {
			wantedYaw += pad->subStickX / 4000.0f;
		}
		if (fabs((double)pad->subStickY) > 20.0) {
			wantedPitch -= pad->subStickY / 4000.0f;
		}
		if (held & 1) {
			wantedDistance -= distance / 50.0f;
		}
		if (held & 2) {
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
		eye = orbit(yaw, pitch, distance);
		look = subject->pos;
		look.y += 150.0f;
		eye += look;
		break;
	}
	case 12: {
		look = subject->pos;
		look.y += 20.0f * subject->scale;
		eye = look;
		Vector3 offset = subject->front * (100.0f + sweep);
		eye += offset;
		eye.y += sweep * 0.25f;
		sweep += 2.0f;
		if (modeFrames > 240) {
			setMode(defaultMode, defaultFocus);
		}
		break;
	}
	case 2: {
		eye = subject->pos;
		Vector3 offset = subject->front * (150.0f * subject->scale);
		eye += offset;
		eye.y -= 300.0f;
		clearance = 50;
		look = subject->pos;
		look.y += 20.0f * subject->scale;
		if (modeFrames > 180) {
			setMode(defaultMode, defaultFocus);
		}
		break;
	}
	case 4:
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
				setMode(5, 0);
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
			look.y += (sweep - 1000.0f) * 0.5f;
			eye.y += 2000.0f - (sweep - 1000.0f) * 0.5f;
		} else {
			eye.x += 10.0f;
			eye.y += 1000.0f + sweep;
		}
		clearance = 50;
		sweep += 10.0f;
		if (modeFrames > 420) {
			setMode(defaultMode, defaultFocus);
		}
		break;
	case 8: {
		float height = 1000.0f - sweepSpeed;
		if (tilt < 1.5707963267948966) {
			tilt += 0.002;
		}
		eye = orbit(sweep, -0.5 + tilt * 0.25f, 1000.0f);
		sweep += 0.005f;
		look = subject->pos;
		look.y += height;
		eye += look;
		sweepSpeed += 2.0f;
		if (modeFrames > 420) {
			setMode(defaultMode, defaultFocus);
		}
		break;
	}
	case 13:
		eye = subject->pos;
		look = subject->pos;
		eye.z += 300.0f;
		eye.x += 300.0f - sweep * 0.5f;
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
			setMode(defaultMode, defaultFocus);
		}
		break;
	case 3: {
		float orbitDistance = 2000.0 * (1.0 - sinf(tilt)) + 4.0f * subject->radius;
		if (tilt < 1.5707963267948966) {
			tilt += 0.002;
		}
		eye = orbit(sweep, -0.5 + tilt * 0.25f, orbitDistance);
		sweep += 0.005f;
		look = subject->pos;
		look.y += 200.0f;
		eye += look;
		if (modeFrames > 600) {
			setMode(defaultMode, defaultFocus);
		}
		break;
	}
	case 5:
		if (townCount) {
			if (holdFrames++ > 1200) {
				tilt = sweep = 0.0f;
				holdFrames = 0;
				townIndex = (townIndex + 1) % townCount;
			}
			subject = towns[townIndex];
			float orbitDistance = 2000.0f + 1000.0f * cosf(sweep);
			if (tilt < 1.5707963267948966) {
				tilt += 0.002;
			}
			eye = orbit(sweep, -0.5 + tilt * 0.25f, orbitDistance);
			sweep += 0.005f;
			look = subject->pos;
			eye += look;
		}
		break;
	case 9:
		if (modeFrames > 100) {
			setMode(10, subject);
		}
		break;
	case 10:
	case 11:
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
			subject->procEvent(7);
		}
		if (currentMode == 11) {
			if (modeFrames > 1200) {
				currGameMode->procEvent(0);
			}
		} else if (modeFrames > 720) {
			setMode(defaultMode, defaultFocus);
			niceMap->zooming = false;
		}
		break;
	}

	mode = map->getVertexIndex(eye.x, eye.z);
	float ground = map->getHeight(eye.x, eye.z, 0);
	int ambience = 0;
	float volume = 1.0f;
	if (!sun->_232) {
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
	if (dosh->_370) {
		int strength = dosh->_370;
		if (strength > 300) {
			strength = 600 - strength;
		}
		float amplitude = 2.0f * (strength / 100.0f);
		eye.x += amplitude * ((rand() & 255) * 0.00390625f - 0.5);
		eye.y += amplitude * ((rand() & 255) * 0.00390625f - 0.5);
		eye.z += amplitude * ((rand() & 255) * 0.00390625f - 0.5);
		look.x += amplitude * ((rand() & 255) * 0.00390625f - 0.5);
		look.y += amplitude * ((rand() & 255) * 0.00390625f - 0.5);
		look.z += amplitude * ((rand() & 255) * 0.00390625f - 0.5);
	}
	pos = eye;
	target = look;
	Vector3 up;
	up.set(0.0f, 1.0f, 0.0f);
	if (pos.x == target.x && pos.z == target.z) {
		target.x += 10.0;
		target.z += 10.0;
	}
	C_MTXLookAt(view.m, &pos, &up, &target);
}
