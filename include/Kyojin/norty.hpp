#ifndef KYOJIN_NORTY_HPP
#define KYOJIN_NORTY_HPP

#include "Kyojin/biped.hpp"
#include "Kyojin/stateanim.hpp"

class Town;

class Norty : public Biped {
public:
	Norty(int, Town*, Town*, Vector3&);
	virtual void update();
	virtual float applyForce(Vector3, Object*);

	void s_wait();
	void s_pickup();
	void s_drop();
	void s_returnTree();
	void s_findTree();
	void s_scare();
	void s_destroy1();
	void s_destroy2();
	void s_die();

	void dropTree()
	{
		if (tree) {
			tree->flags2 &= ~0x8000;
			tree->drop();
			tree->held = false;
			tree = 0;
		}
	}

	Object* tree;
	Town* home;
	Town* target;
	StateAnimator<Norty> stateAnim;
	Vector3 holdPos;
	bool dead;
	int waterTime;
	int timer;
	bool quiet;
	int waitCount;
};

#endif
