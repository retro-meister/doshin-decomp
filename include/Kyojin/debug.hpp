#ifndef KYOJIN_DEBUG_HPP
#define KYOJIN_DEBUG_HPP

#ifdef TARGET_PC
#include "pc_heap.hpp"
#endif

#include "Kyojin/colour.hpp"

class Gfx;

class EditValue {
public:
	EditValue() {}
	EditValue(char*, int*, int, int, int);

	void toString(char*);
	void dec();
	void inc();

	union {
		float* f;
		int* i;
	} ptr;
	union {
		float f;
		int i;
	} step;
	union {
		float f;
		int i;
	} min;
	union {
		float f;
		int i;
	} max;
	int type;
	char* name;
};

class TimerView {
public:
#ifdef TARGET_PC
	DOSHIN_HEAP_OBJECT
#endif
	TimerView()
	{
		for (int i = 0; i < 32; i++) {
			colours[i] = Colour::WHITE;
			times[i] = 0;
			names[i] = 0;
		}
	}
	void draw(Gfx&, int);

	Colour colours[32];
	float times[32];
	char* names[32];
};

class Debug {
public:
	void draw(Gfx&, float, float);
	void reset();

	bool enabled;
	int numLines;
	char lines[32][64];
};

extern Debug debug;

#endif
