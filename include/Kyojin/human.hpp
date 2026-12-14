#ifndef KYOJIN_HUMAN_HPP
#define KYOJIN_HUMAN_HPP

#include "Kyojin/biped.hpp"

class Human : public Biped {
public:
	Human(int);
	bool isDead();
	static Human* create(int, float, float);
	static void scareCloseTo(Vector3&, float, Object*);
};

#endif
