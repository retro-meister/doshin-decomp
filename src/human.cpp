#include "Kyojin/gfx.hpp"
#include "Kyojin/texture.hpp"
#include "Kyojin/shapemgr.hpp"
#include "Kyojin/flock.hpp"
#include "Kyojin/human.hpp"
#include "Kyojin/town.hpp"
#include "Kyojin/dosh.hpp"
#include "Kyojin/game.hpp"
#include "Kyojin/hud.hpp"
#include "Kyojin/sodoru.hpp"
#include "Kyojin/stats.hpp"
#include "Kyojin/effect.hpp"
#include "Kyojin/smoke.hpp"
#include "Kyojin/stream.hpp"
#include "Kyojin/sys.hpp"
#include "Kyojin/txtstream.hpp"
#include "Kyojin/musyxmgr.hpp"
#include "Kyojin/water.hpp"

#include <math.h>
#include <stdlib.h>

Texture* Human::icons[8];
float Human::townSearchRadius = 10000.0f;
float Human::buildAreaInc = 100.0f;
float Human::buildAreaMinRadius = 500.0f;
float Human::buildAreaLevelRng = 7.0f;
float Human::buildTimes[4] = {10000.0f, 20000.0f, 30000.0f, 200000.0f};

static int anims[] = {0,  1, 4,  5,  8,  17, 7,  56, 57, 58, 59, 60, 61, 62, 63, 64, 65, 66, 67, 68,
                      69, 3, 80, 81, 82, 14, 20, 23, 28, 29, 30, 31, 93, 94, 78, 51, 50, 74, 0};

struct PeopleDef {
	int house[2];
	int field[2];
	int stage2[2];
	int stage3[2];
};

PeopleDef yellowPeople = {{'hou6', 'hou7'}, {'fie5', 'fil1'}, {'mil2', 'mar4'}, {'tem4', 'gun2'}};
PeopleDef greenPeople = {{'hou4', 'hou5'}, {'fie7', 'fil3'}, {'far1', 'mar3'}, {'tem3', 'tow1'}};
PeopleDef bluePeople = {{'hou2', 'hou3'}, {'fie1', 'fil1'}, {'far2', 'mar2'}, {'tem2', 'tow2'}};
PeopleDef redPeople = {{'hou0', 'hou1'}, {'fie3', 'fil1'}, {'mil1', 'mar1'}, {'tem1', 'gun1'}};

struct WallDef {
	int type;
	float x;
	float z;
	float rot;
};

WallDef wallsHate[] = {
    {'wal1', -2.0f, -2.0f, 4.712389f}, {'wal1', 2.0f, -2.0f, 3.1415927f},  {'wal1', -2.0f, 2.0f, 0.0f},
    {'wal1', 2.0f, 2.0f, 1.5707964f},  {'wal2', -2.0f, -1.0f, 4.712389f},  {'wal2', -2.0f, 0.0f, 4.712389f},
    {'wal2', -2.0f, 1.0f, 4.712389f},  {'wal2', 2.0f, -1.0f, 1.5707964f},  {'wal2', 2.0f, 0.0f, 1.5707964f},
    {'wal2', 2.0f, 1.0f, 1.5707964f},  {'wal2', -1.0f, -2.0f, 3.1415927f}, {'wal2', 0.0f, -2.0f, 3.1415927f},
    {'wal2', 1.0f, -2.0f, 3.1415927f}, {'wal2', -1.0f, 2.0f, 0.0f},        {'wal2', 0.0f, 2.0f, 0.0f},
    {'wal2', 1.0f, 2.0f, 0.0f},
};

WallDef wallsLove[] = {
    {'wal4', -2.0f, -1.0f, 6.2831855f}, {'wal4', -2.0f, 0.0f, 6.2831855f}, {'wal4', -2.0f, 1.0f, 6.2831855f},
    {'wal4', 2.0f, -1.0f, 3.1415927f},  {'wal4', 2.0f, 0.0f, 3.1415927f},  {'wal4', 2.0f, 1.0f, 3.1415927f},
    {'wal4', -1.0f, -2.0f, 4.712389f},  {'wal4', 0.0f, -2.0f, 4.712389f},  {'wal4', 1.0f, -2.0f, 4.712389f},
    {'wal4', -1.0f, 2.0f, 1.5707964f},  {'wal4', 0.0f, 2.0f, 1.5707964f},  {'wal4', 1.0f, 2.0f, 1.5707964f},
};

static void retain(Node* n) { n->refs++; }

static void release(Node* n) { n->refs--; }

template <class T> static inline void setRef(T*& ref, T* value)
{
	if (ref)
		release(ref);
	ref = value;
	if (ref)
		retain(ref);
}

static bool mealTime() { return sun->lunchTime || sun->dinnerTime; }

static int heightNeed(int d)
{
	if (d <= -10)
		return 2;
	if (d >= 10)
		return 3;
	return 0;
}

inline void Human::die()
{
	if (action != 3) {
		sndMgr->playFX(0x5C, false, this);
		safe = false;
		stateAnim.setState(&Human::s_waitDie);
		action = 3;
		flags &= ~OBJ_SAVED;
		map->createObject('flo3', pos.x, pos.z);
	}
}

static void checkMeal(Human* h)
{
	if (mealTime() && h->action != 5) {
#ifdef VERSION_PAL
		if ((h->seed & 3) <= 1) {
			h->stateAnim.setState(&Human::s_killFish);
			return;
		}
#endif
		h->stateAnim.setState(&Human::s_killCow);
	}
}

#ifdef TARGET_PC
int HumanAnimator::getSeq(int n) { return anims[n]; }
#else
void* HumanAnimator::getSeq(int n) { return (void*)anims[n]; }
#endif

void Human::printInfo()
{
	Object::printInfo();
	sys->getLog(0)->printf("  mate=%d  town=%d  wp=%d  wt=%d\n", mate ? mate->id : 0, town ? town->id : 0,
	                       workplace ? workplace->id : 0, workType);
}

Human* Human::create(int t, float x, float z)
{
	int women = objMgr->numObjects('wom*');
	if (women + objMgr->numObjects('man*') >= 300)
		return 0;
	return (Human*)map->createObject(t, x, z);
}

void Human::scareCloseTo(Vector3& p, float radius, Object* o)
{
	Object* list[16];
	int count = objMgr->findClosest(p, radius, "man*|wom*", list, 16);
	for (int i = 0; i < count; i++) {
		Human* h = (Human*)list[i];
		h->scare(o, 5.0f);
	}
}

float Human::applyForce(Vector3 f, Object* o)
{
	float force = Object::applyForce(f, o);
	if (o->flags & OBJ_SHOCKWAVE)
		safe = true;
	if (action != 3) {
		scare(o, force);
		if (force > 5.0f && !safe) {
			die();
			if (o->isType("dos1|shck")) {
				stats->add(STAT_STAMPHUMAN, 1);
				give(2);
				Sodoru::trigger(94);
			}
		}
		return force;
	}
#ifdef TARGET_PC
	return force;
#endif
}

void Human::procEvent(int event)
{
	switch (event) {
	case EVT_FIRE:
		fleeFrom = pos;
		safe = true;
		scare(0, 0.0f);
		break;
	case EVT_DAY_START:
		findTown();
		if (town) {
			WorkPlace* h = (WorkPlace*)objMgr->findRandom(town->pos, 3000.0f, "hou*");
			if (h) {
				pos = h->pos;
				pos.x += 100.0f * (((rand() & 255) / 256.0f) - 0.5f);
				pos.z += 100.0f * (((rand() & 255) / 256.0f) - 0.5f);
				setRef(house, h);
			}
		}
		stateAnim.setState(&Human::s_sleep);
		humanFlags &= ~1;
		humanFlags |= 2;
		break;
	}
}

void Human::s_stand()
{
	stateAnim.play(0, 1.0f);
	HumanAnimator::State next = &Human::s_idle;
	stateAnim.setState(next);
}

static bool inRadius(Vector3& p, Vector3& center, float r)
{
	float dx = p.x - center.x;
	float dz = p.z - center.z;
	float dist = dx * dx + dz * dz;
	return dist <= r * r;
}

static bool nearDoshin(Human* h)
{
	float radius = 200.0f * dosh->scale;
	return inRadius(h->pos, dosh->pos, radius);
}

void Human::give(int kind)
{
	if (town)
		town->give(kind);
	if (nearDoshin(this)) {
		if (kind == 1)
			Sodoru::trigger(18);
		if (kind == 2)
			Sodoru::trigger(19);
		feelMgr->add(pos, kind);
		sndMgr->playFX(kind == 1 ? 0x62 : 0x5D, false, this);
	}
}

static void walkHuman(Human* h) { h->stateAnim.setState(&Human::s_walk); }

inline void Human::scare(Object* o, float force)
{
	if (action != 3) {
		if (o) {
			fleeFrom = o->pos;
			if (!fleeTimer) {
				if (o->isType("dos1|shck") && force > 1.0f)
					give(2);
				vel.y += 5.0f;
			}
		}
		stateAnim.setState(&Human::s_runAway);
		fleeTimer = 360;
	}
}

static void playWalk(Human* h, int seq = 1)
{
	h->stateAnim.play(seq, 1.0f);
	float speed = h->turn;
	h->stateAnim.mSpeed = speed;
}

void Human::s_walk()
{
	if (turn == 0.0f) {
		stateAnim.setState(&Human::s_stand);
	} else {
		playWalk(this);
	}
}

void Human::s_cry()
{
	if (!objMgr->findClosest(pos, 200.0f, 'dos1', 0)) {
		stateAnim.setState(&Human::s_gotoDoshin);
	} else {
		sndMgr->playFX(0x6F, false, this);
		stateAnim.play(4, 1.0f);
		stopWalk();
		findMate();
	}
}

static void resumeHumanWork(Human* h) { h->stateAnim.setState(&Human::s_work); }

void Human::s_ask()
{
	timer++;
	action = 2;
	int old = need;
	need = getNeeds();
	faceTo(dosh, 0.05f, true);
	if (!need) {
		bool thanks = timer >= 180;
		if (old == 4 && town && !town->flowers)
			thanks = false;
		if (thanks) {
			give(1);
			stateAnim.setState(&Human::s_thanks);
		} else {
			stateAnim.setState(&Human::s_work);
		}
		return;
	}
	if (workplace) {
		if (need == 7)
			Sodoru::trigger(33);
		workplace->askedForHelp = true;
		if (workplace->progress < 0) {
			setRef(workplace, (WorkPlace*)0);
			stateAnim.setState(&Human::s_gotoTown);
			return;
		}
	}
	if (need == 4 && town && walkTo(town, 700.0f, false) > 100.0f) {
		stateAnim.play(1, 1.0f);
	} else {
		stateAnim.play(5, 1.0f);
		stopWalk();
	}
}

inline bool Human::drowning()
{
	if (waterCount) {
		action = 2;
		faceTo(dosh, 0.05f, true);
		stateAnim.play(5, 1.0f);
		need = 2;
		stopWalk();
		if (workplace)
			workplace->askedForHelp = true;
		if (stateAnim.mFrame < 30.0f)
			return true;
		if (checkWater())
			return true;
	}
	return false;
}

void Human::s_levelTown()
{
	if (drowning())
		return;
	if (town) {
		need = 0;
		if (!town->level) {
			action = 2;
			if (walkTo(town, 600.0f, false) < 50.0f) {
				faceTo(dosh, 0.05f, true);
				need = heightNeed(pos.y - town->pos.y);
				if (!need) {
					if (timer >= 180)
						give(1);
					seed = rand();
					timer = 0;
				} else {
					timer++;
					town->statsCurrent = false;
					stateAnim.play(5, 1.0f);
				}
				stopWalk();
			} else {
				playWalk(this);
			}
			return;
		}
	}
	stateAnim.setState(&Human::s_idle);
}

static void checkHumanHouse(Human* h)
{
	if (!objMgr->findClosest(h->pos, 500.0f, "hou*", h))
		h->stateAnim.setState(&Human::s_work);
	else
		h->stateAnim.setState(&Human::s_sleep);
}

void Human::s_sleep()
{
	action = 4;
	if (house) {
		house->hasSleeper = true;
	} else {
		effMgr->update(7, pos, this, 1.0f);
		sndMgr->playFX(0x96, false, this);
	}
	stopWalk();
	stateAnim.play(27, 1.0f);
	float now = sun->timeInSeconds();
	float wakeTime = (seed & 15) + 30;
	if (now < wakeTime)
		return;
	stateAnim.setState(&Human::s_wakeup);
	setRef(house, (WorkPlace*)0);
}

#ifdef VERSION_PAL
void Human::s_killFish()
{
	action = 5;
	Fish* fish = (Fish*)objMgr->findClosest(pos, 1000.0f, 'fish', 0);
	if (fish) {
		float d = walkTo(fish, 50.0f, false);
		if (fish->held && d < 300.0f) {
			stopWalk();
			faceTo(fish, 0.05f, true);
			stateAnim.play(25, 1.0f);
		} else if (!fish->held && d < 50.0f) {
			stopWalk();
			if (fish->onGround) {
				fish->beEaten();
				stateAnim.setState(&Human::s_eatFish);
			}
		} else {
			playWalk(this);
		}
	} else {
		stopWalk();
		stateAnim.play(23, 1.0f);
	}
	if (!mealTime()) {
		stateAnim.setState(&Human::s_idle);
		humanFlags &= ~2;
	}
}
#endif

void Human::s_killCow()
{
#ifdef VERSION_PAL
	action = 5;
#endif
	Cow* cow = (Cow*)objMgr->findClosest(pos, 3000.0f, getCattleType(), 0);
	if (cow) {
		if (walkTo(cow, 100.0f, false) < 10.0f) {
			cow->beEaten();
			faceTo(cow, 0.05f, true);
			stopWalk();
			stateAnim.play(29, 1.0f);
			timer++;
			if (timer > 900) {
#ifdef VERSION_PAL
				stateAnim.setState(&Human::s_eatMeat);
#else
				stateAnim.setState(&Human::s_eat);
#endif
			}
		} else {
			playWalk(this);
			timer = 0;
		}
	} else {
#ifdef VERSION_PAL
		stateAnim.setState(&Human::s_killFish);
#else
		humanFlags &= ~2;
		stopWalk();
		stateAnim.play(27, 1.0f);
#endif
	}
	if (!mealTime()) {
		stateAnim.setState(&Human::s_idle);
#ifdef VERSION_PAL
		humanFlags &= ~2;
#endif
	}
}

#ifdef VERSION_PAL
void Human::s_eatMeat()
#else
void Human::s_eat()
#endif
{
	action = 5;
	Object* other = objMgr->findClosest(pos, 5000.0f, "man*|wom*", this);
	humanFlags |= 2;
	bool eat = true;
	if (other && walkTo(other, 0.0f, false) > 100.0f) {
		eat = false;
		playWalk(this, 35);
	}
	if (eat) {
		stopWalk();
		stateAnim.play(36, 1.0f);
	}
	tool = meat;
	if (!mealTime()) {
		stateAnim.setState(&Human::s_idle);
		tool = 0;
	}
}

#ifdef VERSION_PAL
void Human::s_eatFish()
{
	action = 5;
	humanFlags |= 2;
	stopWalk();
	stateAnim.play(36, 1.0f);
	tool = meat;
	if (!mealTime()) {
		stateAnim.setState(&Human::s_idle);
		tool = 0;
	}
}
#endif

void Human::s_byebye()
{
	float d = walkTo(dosh, 500.0f, false);
	float t = 0.0f;
	if (!town)
		findTown();
	if (town)
		t = distFrom(town);
	if (d > 400.0f && d < 5000.0f && t < 3000.0f) {
		playWalk(this);
	} else {
		stopWalk();
		stateAnim.play(6, 1.0f);
		faceTo(dosh, 0.05f, true);
	}
}

void Human::s_wakeup()
{
	stateAnim.play(28, 1.0f);
	stateAnim.setNext(&Human::s_stand);
}

void Human::s_runAway()
{
	if (fleeTimer) {
		action = 6;
		fleeTimer--;
		if (swimming) {
			safe = false;
			stateAnim.play(3, 1.0f);
		} else if (pos.y - groundY < 10.0f) {
			stateAnim.play(26, 1.0f);
		} else {
			stateAnim.play(34, 1.0f);
		}
		walkFrom(fleeFrom);
		stateAnim.mSpeed = turn;
	} else {
		safe = false;
		stateAnim.setState(&Human::s_stand);
		if (workType == 2)
			stateAnim.setState(&Human::s_workField);
	}
}

void Human::s_drop()
{
	if (onGround) {
		if (!mate) {
			findMate();
			if (mate)
				give(1);
		}
		if (!town) {
			findTown();
			if (town) {
				town->allGive(pos, workType == 2 ? 2 : 1);
				Sodoru::trigger(48);
				Sodoru::trigger(49);
				sndMgr->playFX(0x68, false, 0);
			}
		}
		stateAnim.setState(&Human::s_dropEnd);
	} else {
		stateAnim.play(34, 1.0f);
	}
}

void Human::s_dropEnd()
{
	stateAnim.play(25, 1.0f);
	stateAnim.setNext(&Human::s_stand);
}

void Human::s_thanks()
{
	stopWalk();
	stateAnim.play(6, 0.5f);
	stateAnim.setNext(&Human::s_work);
	faceTo(dosh, 0.05f, true);
}

void Human::s_dance()
{
	if (town) {
		if (walkTo(town, 700.0f, false) > 100.0f) {
			stateAnim.play(1, 1.0f);
		} else {
			stopWalk();
			stateAnim.play(7, 1.0f);
			stateAnim.setNext(&Human::s_doDance);
			playTime = 0;
		}
	}
}

void Human::s_doDance()
{
	playTime++;
	controller->stickX = 15.0f * sinf(0.01 * playTime);
	controller->stickY = 15.0f * -cosf(0.01 * playTime);
	if (!(rand() & 2047))
		stateAnim.play(7 + rand() % 14, 1.0f);
	if (town) {
		if (town->distFrom(this) > 1000.0f)
			stateAnim.setState(&Human::s_dance);
		if (playTime > 1800)
			stateAnim.setState(&Human::s_idle);
	}
}

static void clearMate(Human* h) { setRef(h->mate, (Human*)0); }

void Human::s_beingHeld()
{
	if (!held) {
		if (overDeepWater)
			give(isType('***b') ? 1 : 2);
		stateAnim.setState(&Human::s_drop);
		return;
	}
	Sodoru::trigger(25);
	if (workType == 2) {
		int index = map->getVertexIndex(pos.x, pos.z);
		if (map->getTreasure(index)) {
			Sodoru::trigger(59);
			stateAnim.play(37, 1.0f);
			sndMgr->playFX(0x70, false, this);
		} else {
			stateAnim.play(21, 1.0f);
		}
	} else {
		stateAnim.play(isType("wom*") ? 23 : 21, 1.0f);
	}
	stopWalk();
	mateTime++;
	if (!(mateTime % 300)) {
		int feeling = 1;
		if (swimming && !isType('***b'))
			feeling = 2;
		give(feeling);
		if (feeling == 1)
			sndMgr->playFX(0x5E, false, this);
	}
	if (town && distFrom(town) > 3000.0f) {
		Sodoru::trigger(47);
		town->allGive(town->pos, workType == 2 ? 1 : 2);
		setRef(town, (Town*)0);
	}
	if (mate && distFrom(mate) > 3000.0f) {
		clearMate(mate);
		setRef(mate, (Human*)0);
	}
}

void Human::s_swim()
{
	if (town)
		walkTo(town, 0.0f, true);
	else
		controller->stickY = 30;
	stateAnim.play(3, 1.0f);
	if (!overDeepWater)
		stateAnim.setState(&Human::s_gotoTown);
	if (pos.y < water->level) {
		vel.y -= gravity;
		if (vel.y < 1.0f)
			vel.y += 0.5;
	}
}

static void askHuman(Human* h, int n)
{
	h->need = n;
	h->stateAnim.setState(&Human::s_ask);
}

void Human::s_idle()
{
	stopWalk();
	if (mate && town) {
		stateAnim.setState(&Human::s_work);
		return;
	}
	if (!mate)
		findMate();
	if (mate)
		stateAnim.setState(&Human::s_gotoMate);
	if (!town)
		findTown();
	if (town)
		stateAnim.setState(&Human::s_gotoTown);
	if (!mate && !town)
		stateAnim.setState(&Human::s_gotoDoshin);
}

void Human::s_gotoTown()
{
	if (drowning())
		return;
	if (findMate())
		return;
	findTown();
	if (town) {
		if (walkTo(town, 100.0f, false) < 800.0f) {
			stateAnim.setState(&Human::s_work);
		} else {
			playWalk(this);
		}
	} else {
		stateAnim.setState(&Human::s_idle);
	}
}

void Human::s_gotoDoshin()
{
	if (drowning())
		return;
	findMate();
	if (mate)
		stateAnim.setState(&Human::s_gotoMate);
	findTown();
	if (town)
		stateAnim.setState(&Human::s_gotoTown);
	if (walkTo(dosh, 1.0f, false) > 200.0f) {
		playWalk(this);
	} else {
		stateAnim.setState(&Human::s_cry);
	}
}

void Human::s_gotoRocket()
{
	Object* rocket = objMgr->find('laun', 0);
	if (rocket) {
		if (walkTo(rocket, 500 + (seed & 63) * 10, (PI / 2.0) * (seed & 3), true) > 10.0f) {
			playWalk(this);
		} else {
			stateAnim.setState(&Human::s_enterRocket);
		}
	}
}

void Human::s_enterRocket()
{
	Object* rocket = objMgr->find('laun', 0);
	if (rocket) {
		if (walkTo(rocket, 1.0f, false) > 50.0f) {
			playWalk(this);
		} else {
			flags &= ~OBJ_ACTIVE;
			stopWalk();
		}
	}
}

void Human::findTown()
{
	if (town && distFrom(town) > townSearchRadius)
		setRef(town, (Town*)0);
	if (!town) {
		Town* t = (Town*)objMgr->findClosest(pos, townSearchRadius, 'Town', 0);
		if (t) {
			if (isType("manf|womf"))
				t->hasRocketBuilders = true;
			setRef(town, t);
		}
	}
}

bool Human::findMate()
{
	bool search = true;
	Human* previous = mate;
	if (mate && distFrom(mate) < 5000.0f)
		search = false;
	if (search) {
		setRef(mate, (Human*)0);
		Object* list[16];
		unsigned int kind = type & 0xFFFFFF00;
		unsigned int woman = 'wom*' & 0xFFFFFF00;
#ifdef TARGET_PC
		char* pattern = kind == woman ? (char*)"man*" : (char*)"wom*";
		int n = objMgr->findClosest(pos, 3000.0f, pattern, list, 16);
#else
		int n = objMgr->findClosest(pos, 3000.0f, kind == woman ? "man*" : "wom*", list, 16);
#endif
		for (int i = 0; i < n; i++) {
			Human* h = (Human*)list[i];
			if (!h->mate && !h->held) {
				setRef(h->mate, this);
				stateAnim.setState(&Human::s_gotoMate);
				setRef(mate, h);
				break;
			}
		}
	}
	return mate != previous;
}

void Human::s_gotoMate()
{
	if (drowning())
		return;
	if (mate) {
		bool mateHeld = mate->held;
		if (mateHeld) {
			stateAnim.setState(&Human::s_gotoDoshin);
			return;
		}
		if (walkTo(mate, 0.0f, false) < 200.0f) {
			findTown();
			if (!town && pos.length() < 22000.0f) {
				Vector3 p = pos;
				Town* t = (Town*)map->createObject('Town', p.x, p.z);
				setRef(town, t);
				niceMap->setMark(t, 0);
				workType = 0;
				mate->workType = 0;
				give(1);
			}
			if (town)
				stateAnim.setState(&Human::s_levelTown);
			else
				stateAnim.setState(&Human::s_cry);
		}
		playWalk(this);
	} else {
		stateAnim.setState(&Human::s_work);
	}
}

static Object* findHumanObstruction(Human* h) { return objMgr->findClosest(h->pos, 1000.0f, "wal*|mem*|Mem*", h); }

void Human::spawn()
{
	if (town) {
		if (town->humans > 20)
			return;
		town->statsCurrent = false;
	}
	int base = (rand() & 1) ? 'man*' : 'wom*';
	int t = (base & 0xFFFFFF00) | (type & 255);
	Human* h = create(t, pos.x, pos.z);
	if (h) {
		Sodoru::trigger(17);
		map->copyObjectParms(h, t);
		if (workplace)
			h->pos = workplace->pos;
		else
			h->pos = pos;
		h->pos.x += (rand() & 63) - 32;
		h->pos.z += (rand() & 63) - 32;
	}
}

static inline void setBuildPoint(Vector3& p, Vector3& center, float radius, float angle)
{
	float s = sinf(angle);
	float c = cosf(angle);
	Vector2 offset(radius * -s, radius * c);
	p.x = center.x + offset.x;
	p.z = center.z + offset.y;
}

bool Human::findBuildPos(Vector3& p)
{
	Vector3 center = p;
	for (int pass = 0; pass < 2; pass++) {
		int r = 800;
		for (int ring = 0; ring < 20; ring++) {
			for (int i = 0; i < 20; i++) {
				float radius = r + (rand() & 63);
				float phase = rand() & 4095;
				float angle = (2.0 * PI / 4096.0) * phase;
				setBuildPoint(p, center, radius, angle);
				p.y = map->getHeight(p.x, p.z, 0);
				if (p.y >= 50.0f || pass > 0) {
					if (!pass) {
						float diff = map->radiusHeightDiff(p.x, p.z, 100.0f);
						if (std::fabs(diff) > buildAreaLevelRng)
							continue;
					}
					if (!objMgr->findClosest(p, buildAreaMinRadius, '****', 0))
						return true;
				}
			}
			r += buildAreaInc;
		}
	}
	return false;
}

static PeopleDef* getPeopleDef(unsigned int t)
{
	switch (t & 255) {
	case 'r': return &redPeople;
	case 'g': return &greenPeople;
	case 'b': return &bluePeople;
	case 'y': return &yellowPeople;
	default: return &redPeople;
	}
}

int Human::getCattleType()
{
	switch (type & 255) {
	case 'g': return 'anm1';
	case 'b': return 'anm4';
	case 'y': return 'anm3';
	case 'r': return 'anm5';
	default: return 'anm5';
	}
}

void Human::createWall()
{
	if (town) {
		int n = town->maxWalls();
		if (town->walls < n) {
			WorkPlace* w = 0;
			for (int i = 0; i < n; i++) {
				float spacing = 250.0f;
				WallDef* def;
				if (town->isHate())
					def = &wallsHate[i];
				else
					def = &wallsLove[i];
				Vector3 p;
				p.x = town->pos.x + def->x * spacing;
				p.z = town->pos.z + def->z * spacing;
				p.y = map->getHeight(p.x, p.z, 0);
				if (p.y > water->level && !objMgr->findClosest(p, 200.0f, 'wal*', 0)) {
					w = town->createWorkplace(def->type, p.x, p.z);
					w->rotY = def->rot;
					break;
				}
			}
			setRef(workplace, w);
		}
	}
}

void Human::createHouse()
{
	WorkPlace* w = 0;
	if (town) {
		PeopleDef* def = getPeopleDef(type);
		int index = rand() & 1;
		if (town->stages[0] >= town->stage1Goal && town->stages[1] && town->stages[2] &&
		    objMgr->numClosest(town->pos, 2000.0f, stage4Types) < 1) {
			int t = town->isHate() ? 'Mem0' : 'mem0';
			w = town->createWorkplace(t, town->pos.x, town->pos.z);
		}
		if (!w) {
			Vector3 p = town->pos;
			if (findBuildPos(p)) {
				if (town->numObjects(stage1Types, 5000.0f) < town->stage1Goal) {
					w = town->createWorkplace(def->house[index], p.x, p.z);
				} else if (town->numObjects(stage2Types, 5000.0f) < 1) {
					w = town->createWorkplace(def->stage2[index], p.x, p.z);
				} else if (town->numObjects(stage3Types, 5000.0f) < 1) {
					int i = town->isHate() ? 1 : 0;
					w = town->createWorkplace(def->stage3[i], p.x, p.z);
				}
			}
		}
	}
	setRef(workplace, w);
}

void Human::createField()
{
	WorkPlace* w = 0;
	if (town) {
		PeopleDef* def = getPeopleDef(type);
		int i = rand() & 1;
		Vector3 p = town->pos;
		if (town->numObjects(fieldTypes, 5000.0f) < town->stage1Goal && findBuildPos(p)) {
			w = town->createWorkplace(def->field[i], p.x, p.z);
			town->statsCurrent = false;
		}
	}
	setRef(workplace, w);
}

void Human::s_waitDie()
{
	stopWalk();
	if (vel.length() < 1.0f || action == 3) {
		action = 3;
		rotX = 0.0f;
		stateAnim.play(27, 1.0f);
		stateAnim.setNext(&Human::s_die);
	} else {
		stateAnim.play(34, 1.0f);
	}
}

void Human::s_die()
{
	if (mate && mate->mate == this)
		clearMate(mate);
	setRef(workplace, (WorkPlace*)0);
	setRef(town, (Town*)0);
	setRef(mate, (Human*)0);
	stopWalk();
	stateAnim.mSpeed = 0.0f;
	vel.y += 1.05f * -gravity;
	rotY += 0.01f;
	if (pos.y > 6000.0f)
		kill();
}

bool Human::isDead() { return action == 3; }

static void checkTown(Human* h);

void Human::s_work()
{
	checkTown(this);
	if (town) {
		if (!town->stages[0])
			workType = 0;
		if (!town->level) {
			stateAnim.setState(&Human::s_levelTown);
			return;
		}
	}
	switch (workType) {
	case 2: stateAnim.setState(&Human::s_play); break;
	case 0:
	case 1: stateAnim.setState(&Human::s_build); break;
	default: stateAnim.setState(&Human::s_idle); break;
	}
}

void Human::s_play()
{
	action = 1;
	if (!playTime) {
		playType = rand() & 1;
		int t = playType ? 'hula' : 'ball';
		toy = shpMgr.getShape(t);
	}
	stateAnim.play(playType ? 32 : 33, 1.0f);
	playTime++;
	if (playTime > 10800)
		playTime = 0;
	switch (playType) {
	case 0:
		controller->stickX = 30.0f * sinf(0.01 * playTime);
		controller->stickY = 30.0f * -cosf(0.01 * playTime);
		break;
	case 1:
		toyRotY += 0.15f;
		stopWalk();
		break;
	}
	checkTown(this);
}

static void stopHumanPlay(Human* h)
{
	h->stateAnim.setState(&Human::s_work);
	h->stateAnim.setNext(&Human::s_idle);
}

int Human::getNeeds()
{
	int n = 0;
	if (workplace && !workplace->isBuilt()) {
		if (!workplace->level)
			n = heightNeed(pos.y - workplace->pos.y);
		if (workplace->need) {
			n = workplace->need;
			if (n == 1 && isType("manf|womf"))
				n = 0;
		}
		if (workplace->isType(stage4Types) && !workplace->isBuilt() && town && !town->flowers &&
		    workplace->buildNum < 4 && !(seed & 3))
			n = 4;
	}
	return n;
}

static void joinMate(Human* h)
{
	if (h->mate && h->mate->workplace && h->mate->workplace != h->workplace && !h->mate->workplace->isBuilt() &&
	    h->mate->workplace->progress >= 0) {
		setRef(h->workplace, h->mate->workplace);
	} else {
		setRef(h->workplace, (WorkPlace*)0);
	}
}

static bool nearWorkplace(Human* h) { return h->workplace && h->distFrom(h->workplace) < 800.0f; }

static void createLaunchSite(Human* h)
{
	WorkPlace* w = 0;
	if (h->town && !objMgr->numClosest(h->town->pos, 2000.0f, stage4Types)) {
		w = h->town->createWorkplace('memR', h->town->pos.x, h->town->pos.z);
	}
	setRef(h->workplace, w);
}

void Human::s_build()
{
	if (drowning())
		return;
	if (findMate())
		return;
	if (town && !workplace) {
		joinMate(this);
		if (!workplace) {
			WorkPlace* w = town->findConstruction();
			if (w)
				setRef(workplace, w);
			if (!workplace) {
				if (isType("manf|womf")) {
					createLaunchSite(this);
				} else {
					if (mate && !workType)
						createHouse();
					else
						createField();
					if (!workplace && town->stages[3])
						createWall();
				}
			}
		}
	}
	if (!workplace) {
		if (isType("manf|womf"))
			stateAnim.setState(&Human::s_gotoRocket);
		else
			stateAnim.setState(&Human::s_dance);
		return;
	}
	bool abandon = workplace->progress < 0;
	if (!(timer & 511) && town && workplace->isType(stage4Types) && !town->buildMonument())
		abandon = true;
	if (abandon) {
		setRef(workplace, (WorkPlace*)0);
		return;
	}
	float d = walkTo(workplace, workplace->collRadius, false);
	bool build = true;
	if (d > 100.0f) {
		build = false;
		playWalk(this);
		if (d > 5000.0f) {
			setRef(workplace, (WorkPlace*)0);
			stateAnim.setState(&Human::s_gotoTown);
			return;
		}
	} else {
		stopWalk();
		int n = getNeeds();
		if (n) {
			timer = 0;
			build = false;
			askHuman(this, n);
		}
	}
	timer++;
	if (!build)
		return;
	if (!tool)
		tool = !workType ? tool2 : tool1;
	if (!workplace->isBuilt()) {
		if (!(timer & 7))
			map->flattenRadius(pos.x, workplace->pos.y, pos.z, 400.0f, 0.5f);
		faceTo(workplace, 0.05f, true);
		int amount = 1;
		float speed = workAnimSpeed;
		if (!(humanFlags & 2)) {
			speed *= 0.5f;
			if (timer & 1)
				amount = 0;
		}
		stateAnim.play(workType == 0 ? 29 : 30, speed);
		if (workplace->progress >= 0)
			workplace->progress += amount;
	} else {
		if (town)
			town->statsCurrent = false;
		tool = 0;
		if (workplace->isType('hou*')) {
			if (town) {
				spawn();
				spawn();
			}
			joinMate(this);
			if (!workplace)
				createField();
		} else if (workplace->isType("mem*|Mem*")) {
			if (workplace->isType("memR|MemR"))
				stateAnim.setState(&Human::s_gotoRocket);
			else
				stateAnim.setState(&Human::s_dance);
			setRef(workplace, (WorkPlace*)0);
		} else {
			setRef(workplace, (WorkPlace*)0);
		}
	}
}

static void checkTown(Human* h)
{
	if (!h->town)
		h->findTown();
	if (h->town) {
		if (h->town->allBuilt()) {
			setRef(h->workplace, (WorkPlace*)0);
			h->stateAnim.setState(&Human::s_dance);
		} else if (h->town->buildMonument()) {
			setRef(h->workplace, (WorkPlace*)0);
			h->workType = 0;
			h->stateAnim.setState(&Human::s_work);
		}
	}
}

void Human::s_workField()
{
	if (drowning())
		return;
	if (findMate())
		return;
	WorkPlace* w = workplace;
	if (!w && town)
		w = (WorkPlace*)objMgr->findRandom(town->pos, 5000.0f, fieldTypes);
	if (w) {
		float d = walkTo(w, 50.0f, false);
		if (d > 5000.0f)
			w = 0;
		else if (d < 50.0f) {
			timer++;
			if (!(timer & 1023))
				stateAnim.setState(&Human::s_work);
			stopWalk();
			stateAnim.play(30 + ((timer >> 8) & 1), workAnimSpeed);
		} else {
			stateAnim.play(1, 1.0f);
		}
	} else {
		stateAnim.setState(&Human::s_gotoTown);
	}
	setRef(workplace, w);
}

Human::Human(int t) : Biped(t), stateAnim(this)
{
	scale = 3.0f;
	walkSpeed = 0.007f;
	walkAnimSpeed = 0.015f;
	anim = &stateAnim;
	stateAnim.setState(&Human::s_idle);
	stateAnim.play(0, 1.0f);
	mode = 2;
	humanFlags = 2;
	fleeTimer = 0;
	unused2B8 = 0;
	tool = 0;
	workType = 0;
	if (!(id & 7))
		workType = 2;
	toy = 0;
	toyRotY = 0.0f;
	need = 0;
	needIcon = -1;
	iconScale = 0.0f;
	mate = 0;
	town = 0;
	workplace = 0;
	house = 0;
	playTime = 0;
	mateTime = 0;
	doshinNearby = false;
	safe = false;
	fleeFrom.x = 0.0f;
	fleeFrom.y = 0.0f;
	fleeFrom.z = 0.0f;
	tool1 = shpMgr.getShape('tol1');
	tool2 = shpMgr.getShape('tol2');
	meat = shpMgr.getShape('meat');
	flags2 = 256;
	collisionMask = 2;
	scale *= 1.0 + 0.5 * ((rand() & 255) / 256.0f);
	workAnimSpeed = 1.0 - 0.3 * ((rand() & 255) / 256.0f);
}

void Human::loadIcons(Gfx& gfx)
{
	icons[0] = gfx.loadTexture("/doshin/textures/ico/ico10.tpl");
	icons[1] = gfx.loadTexture("/doshin/textures/ico/ico20.tpl");
	icons[2] = gfx.loadTexture("/doshin/textures/ico/ico30.tpl");
	icons[3] = gfx.loadTexture("/doshin/textures/ico/ico40.tpl");
	icons[4] = gfx.loadTexture("/doshin/textures/ico/ico50.tpl");
	icons[5] = gfx.loadTexture("/doshin/textures/ico/ico70.tpl");
	icons[6] = gfx.loadTexture("/doshin/textures/ico/ico60.tpl");
	icons[7] = gfx.loadTexture("/doshin/textures/ico/ico80.tpl");
}

void Human::update()
{
	if (!sun->lunchTime && !blockActive && (id & sys->frame & 15))
		return;
	if (onGround && rotX > 0.0f)
		rotX = 0.0f;
	overDeepWater = groundY - water->level < -50.0f;
	swimming = pos.y - water->level < -50.0f;
	if (mapBlockIdx == 64)
		swimming = false;
	doshinNearby = false;
	if (action != 3 && action != 6) {
		if (sun->timeInSeconds() > 1740.0f)
			stateAnim.setState(&Human::s_byebye);
		checkMeal(this);
		if ((doshinNearby = nearDoshin(this)) && !(rand() & 7)) {
			if (dosh->angry) {
				scare(dosh, 5.0f);
				sndMgr->playFX(0x60, false, this);
			} else if (workType == 2) {
				Sodoru::trigger(42);
			}
			if (town && !(humanFlags & 1) && action != 4 && action != 2) {
				switch (town->loveChange) {
				case 1: Sodoru::trigger(71); break;
				case 2: Sodoru::trigger(72); break;
				case 3: Sodoru::trigger(73); break;
				case -1: Sodoru::trigger(74); break;
				case -2: Sodoru::trigger(75); break;
				case -3: Sodoru::trigger(76); break;
				}
				int love = town->love;
				if (abs(love) >= 15 && isPer(love)) {
					if (town->love > 0) {
						give(1);
						stateAnim.setState(&Human::s_thanks);
					} else if (town->love < 0) {
						give(2);
					}
				}
			}
			humanFlags |= 1;
		}
		if (held)
			stateAnim.setState(&Human::s_beingHeld);
		if (swimming && !fleeTimer && !held)
			stateAnim.setState(&Human::s_swim);
		action = 0;
	}
	Biped::update();
	if (action == 2 && need) {
		if (doshinNearby) {
			if (need == 1)
				Sodoru::trigger(14);
			if (need == 2)
				Sodoru::trigger(15);
			if (need == 3)
				Sodoru::trigger(16);
		}
		needIcon = getNeedIcon(need);
		if (iconScale < 1.0f)
			iconScale += 1.0 / 30.0;
	} else if (iconScale > 0.0f) {
		iconScale -= 1.0 / 30.0;
	} else {
		needIcon = -1;
	}
}

static void drawIcon(Gfx& gfx, Vector3& p, int icon, float size);

static bool outside(Vector3& p, Vector3& pos, float radius)
{
	float distance = PSVECSquareDistance(&p, &pos);
	float limit = radius * radius;
	return distance > limit;
}

void Human::draw(Gfx& gfx)
{
	Object::draw(gfx);
	if (!(flags & OBJ_ON_SCREEN))
		return;
	if (screenW >= 10.0f) {
		if (tool && shape->hasAnim()) {
			Matrix m = *shape->getBoneMtx(7);
			m.scale(0.08f);
			gfx.loadMatrix(&m, true);
			gfx.drawShape(tool);
		}
		if (toy && action == 1) {
			Matrix m;
			m.identity();
			m.translate(pos);
			m.rotate('y', toyRotY);
			m.rotate('x', -1.5705f);
			m.scale(3.0f);
			gfx.loadMatrix(&m, true);
			gfx.drawShape(toy);
		}
	}
	if (safe && fleeTimer) {
		Material mat = smokeMgr->fireMat;
		int frame = 23 - fleeTimer % 24;
		mat.tex[0]->tile = frame;
		gfx.useMaterial(&mat);
		Matrix m;
		m.identity();
		Vector3 p = pos;
		p.y += 100.0f;
		m.translate(p);
		gfx.rotToView(&m);
		gfx.loadMatrix(&m, true);
		float size = 40.0f;
		gfx.drawRectangle(-size / 2.0f, 0.0f, size, -size);
		gfx.setZFunc(3);
	}
	if (needIcon != -1) {
		Vector3 p = pos;
		p.y += 100.0f;
		drawIcon(gfx, p, needIcon, 70.0f * iconScale);
		if (needIcon != 7 && needIcon != 4 && needIcon != 5) {
			p = target;
			float radius = 300.0f;
			if (outside(p, pos, radius)) {
				p -= pos;
				p.normalize();
				p.scale(300.0f);
				p += pos;
			}
			p.y = 50.0f + map->getHeight(p.x, p.z, 0);
			drawIcon(gfx, p, 6, 70.0f * iconScale);
		}
	}
}

static void drawIcon(Gfx& gfx, Vector3& p, int icon, float size)
{
	Matrix m;
	m.identity();
	m.translate(p);
	gfx.rotToView(&m);
	gfx.loadMatrix(&m, true);
	Material mat;
	mat.mode = 2;
	mat.zMode = 2;
	mat.alpha = 50;
	mat.addTexture(Human::icons[icon]);
	gfx.useMaterial(&mat);
	float half = size / 2.0f;
	gfx.drawRectangle(-half, half, size, -size);
}

int Human::getNeedIcon(int n)
{
	switch (n) {
	case 2: return 2;
	case 3: return 3;
	case 1: return 4;
	case 4: return 5;
	case 6: return 6;
	case 7: return 7;
	case 0:
	default: return -1;
	}
}

void Human::load(Stream* s) { humanFlags = s->readInt(); }

void Human::save(Stream* s) { s->writeInt(humanFlags); }
