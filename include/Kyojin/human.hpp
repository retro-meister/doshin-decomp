#ifndef KYOJIN_HUMAN_HPP
#define KYOJIN_HUMAN_HPP

#include "Kyojin/biped.hpp"
#include "Kyojin/stateanim.hpp"

class Texture;
class Human;
class Town;
class WorkPlace;

class HumanAnimator : public StateAnimator<Human> {
public:
	HumanAnimator(Human* owner) : StateAnimator<Human>(owner) {}
#ifdef TARGET_PC
	virtual int getSeq(int);
#else
	virtual void* getSeq(int);
#endif
};

class Human : public Biped {
public:
	static void loadIcons(Gfx&);
	Human(int);
	virtual ~Human() {}
	virtual void update();
	virtual void draw(Gfx&);
	virtual void procEvent(int);
	virtual float applyForce(Vector3, Object*);
	virtual void printInfo();
	virtual void load(Stream*);
	virtual void save(Stream*);

	static int getNeedIcon(int);
	int getNeeds();
	void createField();
	void createHouse();
	void createWall();
	int getCattleType();
	bool findBuildPos(Vector3&);
	void spawn();
	bool findMate();
	void findTown();

	bool isDead();
	void give(int);
	static Human* create(int, float, float);
	static void scareCloseTo(Vector3&, float, Object*);
	static Texture* icons[8];
	static float townSearchRadius;
	static float buildAreaInc;
	static float buildAreaMinRadius;
	static float buildAreaLevelRng;
	static float buildTimes[4];

	void s_workField();
	void s_build();
	void s_play();
	void s_work();
	void s_die();
	void s_waitDie();
	void s_gotoMate();
	void s_enterRocket();
	void s_gotoRocket();
	void s_gotoDoshin();
	void s_gotoTown();
	void s_idle();
	void s_swim();
	void s_beingHeld();
	void s_doDance();
	void s_dance();
	void s_thanks();
	void s_dropEnd();
	void s_drop();
	void s_runAway();
	void s_wakeup();
	void s_byebye();
#ifdef VERSION_PAL
	void s_eatFish();
	void s_eatMeat();
	void s_killFish();
#else
	void s_eat();
#endif
	void s_killCow();
	void s_sleep();
	void s_levelTown();
	void s_ask();
	void s_cry();
	void s_walk();
	void s_stand();

	void scare(Object*, float);
	void die();
	bool drowning();

	Town* town;
	WorkPlace* workplace;
	Human* mate;
	HumanAnimator stateAnim;
	int unused2A8;
	WorkPlace* house;
	int unused2B0;
	int fleeTimer;
	int unused2B8;
	Shape* tool;
	Shape* toy;
	Shape* tool1;
	Shape* tool2;
	Shape* meat;
	bool doshinNearby;
	float toyRotY;
	int workType;
	int timer;
	int playTime;
	int playType;
	bool overDeepWater;
	bool swimming;
	bool safe;
	int need;
	float workAnimSpeed;
	float iconScale;
	int needIcon;
	int humanFlags;
	int action;
	int mateTime;
	Vector3 fleeFrom;
};

#endif
