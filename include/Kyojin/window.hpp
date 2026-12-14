#ifndef KYOJIN_WINDOW_HPP
#define KYOJIN_WINDOW_HPP

class Camera;
class Gfx;
class Node;

class Window {
public:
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
