#ifndef KYOJIN_DOSH_HPP
#define KYOJIN_DOSH_HPP

#include "Kyojin/biped.hpp"
#include "Kyojin/light.hpp"
#include "Kyojin/stateanim.hpp"

class Doshin;

class DoshinAnimator : public StateAnimator<Doshin> {
public:
	DoshinAnimator(Doshin* owner) : StateAnimator<Doshin>(owner) {}
#ifdef TARGET_PC
	virtual int getSeq(int);
#else
	virtual void* getSeq(int);
#endif
};

class Doshin : public Biped {
public:
	Doshin();
	virtual ~Doshin() {}
	virtual void update();
	virtual void initGfx(Gfx&);
	virtual void draw(Gfx&);
	virtual void procEvent(int);
	virtual float applyForce(Vector3, Object*);
	virtual void updateCollObj();
	virtual void hitGround();
	virtual void load(Stream*);
	virtual void save(Stream*);

	void updateStats(class Stats*);
	bool slowTime();
	bool give(Vector2&, int, float);
	void drawMorph(Gfx&);
	void checkGrow(bool);
	void checkFall();
	void updateLight();
	void checkNA();
	void checkCrush();
	void releaseHold(bool);
	void pickup(Object*);
	Object* facePickup(bool);
	Object* findPickup(Vector3&);

	void s_waitCam();
	void s_suicide();
	void s_stand();
	void s_walk();
	void s_die();
	void s_reboundStart();
	void s_reboundLoop();
	void s_reboundEnd();
	void s_magic();
	void s_jumpStart();
	void s_jumpDo();
	void s_jumpLoop();
	void s_jumpEnd();
	void s_pullStart();
	void s_pullLoop();
	void s_pullCancel();
	void s_pullEnd();
	void s_pickupWater();
	void s_pickupWaterGrab();
	void s_pickupWaterCancel();
	void s_pickupCant();
	void s_pickupCantEnd();
	void s_pickupGnd();
	void s_pickupCancel();
	void s_pickupGrab();
	void s_drop();
	void s_hitStart();
	void s_hitLoop();
	void s_hitEnd();
	void s_stumble();
	void s_stumbleAvoid();
	void s_stumbleFallS();
	void s_stumbleFall();
	void s_slide();
	void s_sitdown();
	void s_sitdownEnd();
	void s_sleep();
	void s_sleepEnd();
	void s_fallStart();
	void s_fallLoop();
	void s_fallEnd();
	void s_transform();
	void s_growStart();
	void s_growLoop();
	void s_growEnd();
	void s_punchStart();
	void s_punch1();
	void s_punch2();
	void s_punch1End();
	void s_punch2End();

	static float doshScales[17];

	DoshinAnimator stateAnim;
	Light light;
	Colour lightFrom;
	Colour lightTo;
	int lightFrame;
	int walkSound;
	float speedScale;
	int fatigueFrames;
	int love;
	int hate;
	float pitchLimit;
	int idleFrames;
	bool angry;
	bool sunsetGift;
	Shape* doshShape;
	Shape* jashinShape;
	int morphFrame;
	int birdFlightMode;
	int helpingBirds;
	float turnVelocity;
	int intangibleFrames;
	int growFrame;
	int heightIndex;
	bool heavy;
	int slideFrames;
	int groundVertex;
	int stumblePresses;
	int quakeFrame;
	Vector3 grabPos;
	Vector3 birdHelpPos;
	Vector3 leftFoot;
	Vector3 rightFoot;
	Vector3 leftHand;
	Vector3 rightHand;
	Vector3 leftHandOffset;
	Vector3 rightHandOffset;
	class DoshShock* shock;
};

extern Doshin* dosh;

#endif
