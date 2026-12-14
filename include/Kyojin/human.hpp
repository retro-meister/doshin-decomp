#ifndef KYOJIN_HUMAN_HPP
#define KYOJIN_HUMAN_HPP

#include "Kyojin/biped.hpp"

class Texture;

class Human : public Biped {
public:
	static void loadIcons(Gfx&);
	Human(int);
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

	char pad26C[0xA8];
};

#endif
