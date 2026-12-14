#ifndef KYOJIN_FLOCK_HPP
#define KYOJIN_FLOCK_HPP

#include "Kyojin/object.hpp"
#include "Kyojin/stateanim.hpp"

class Tree;
class Fish;

class FlockObj : public Object {
public:
	FlockObj();
	virtual ~FlockObj() {}
	virtual void update();
	virtual void init(Vector3&, int) = 0;
	virtual void stop() {}

	void turnTo(Vector3&, float);

	float speed;
	int timer;
	float turnSpeed;
	float climbSpeed;
	bool active;
	bool limitDistance;
	float maxDistance;
};

class Bird : public FlockObj {
public:
	Bird();
	virtual ~Bird() {}
	virtual void update();
	virtual float applyForce(Vector3, Object*);
	virtual void drop();
	virtual void init(Vector3&, int);
	virtual void stop();

	float flyTo(Vector3&);
	void s_flee();
	void s_rndTree();
	void s_nearTree();
	void s_findFish();
	void s_toFish();
	void s_pickup();
	void s_dive();
	void s_flyTree();
	void s_toDosh();
	void s_helpDosh();

	void setTree(Tree*);
	void approachFish();
	bool catchFish();
	void playFlight();

	StateAnimator<Bird> stateAnim;
	Tree* tree;
	Fish* targetFish;
	Fish* carriedFish;
#ifdef VERSION_PAL
	bool deadFish;
#endif
};

class Fish : public FlockObj {
public:
	Fish();
	virtual ~Fish() {}
	virtual void init(Vector3&, int);

#ifdef VERSION_PAL
	void beEaten();
	void s_beDead();
#endif
	void s_flee();
	bool checkFlee(bool);
	void doSwim(float, float);
	void s_onGnd();
	void s_startTurn();
	void s_straight();
	void s_findFlower();
	void s_jump();
	void s_jumpEnd();
	void s_turn();

	StateAnimator<Fish> stateAnim;
	Vector3 fleeFrom;
	float fleeSpeed;
	int fleeTime;
};

class Dolphin : public Fish {
public:
	Dolphin();
	virtual ~Dolphin() {}
	virtual void init(Vector3&, int);
};

class Cow : public FlockObj {
public:
	Cow();
	virtual ~Cow() {}
	virtual void update();
	virtual void procEvent(int);
	virtual float applyForce(Vector3, Object*);
	virtual bool pickup();
	virtual void init(Vector3&, int);

	void doWalk(float);
	void s_wait();
	void s_grow();
	void s_beEaten();
	void s_flee();
	void s_idle();
	void s_walk();
	void beEaten() { stateAnim.setState(&Cow::s_beEaten); }

	StateAnimator<Cow> stateAnim;
	float walkTurn;
	int fleeTime;
	Vector3 fleeFrom;
	bool canRun;
	float fullScale;
	float animSpeed;
};

class FlockMgr : public Node {
public:
	FlockMgr() { numFish = numBirds = numCows = numDolphins = 0; }
	FlockObj* add(int, Vector3&);

	Bird birds[32];
	Fish fish[16];
	Dolphin dolphins[10];
	Cow cows[50];
	int numFish;
	int numBirds;
	int numCows;
	int numDolphins;
};

extern FlockMgr* flockMgr;

#endif
