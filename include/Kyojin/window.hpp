#ifndef KYOJIN_WINDOW_HPP
#define KYOJIN_WINDOW_HPP

class Camera;

class Window {
public:
	virtual void draw();
	virtual void update();

	int x;
	int y;
	int width;
	int height;
	int flags;
	int pad18;
	Camera* camera;
};

#endif
