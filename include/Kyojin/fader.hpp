#ifndef KYOJIN_FADER_HPP
#define KYOJIN_FADER_HPP

#include "Kyojin/node.hpp"

class Fader : public Node {
public:
	Fader()
	{
		time = 0;
		total = 0;
		colour = 0;
	}

	virtual void draw(Gfx&);

	bool isDone();
	void set(int t)
	{
		time = t;
		total = t;
	}
	void off() { time = 0; }

	int colour;
	int time;
	int total;
};

#endif
