#ifndef KYOJIN_WINDOW_HPP
#define KYOJIN_WINDOW_HPP

#ifdef TARGET_PC
#include "pc_heap.hpp"
#endif

class Camera;
class Gfx;
class Node;

class Window {
public:
#ifdef TARGET_PC
	DOSHIN_HEAP_OBJECT
#endif
	Window(int x_, int y_, int w_, int h_)
	{
		scene = 0;
		gfx = 0;
		w = w_;
		h = h_;
		x = x_;
		y = y_;
		camera = 0;
	}

	virtual void draw();
	virtual void update();
	void initGfx();

	int x;
	int y;
	int w;
	int h;
	Node* scene;
	Gfx* gfx;
	Camera* camera;
};

#endif
