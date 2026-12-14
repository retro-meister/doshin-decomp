#ifndef KYOJIN_MONSCREEN_HPP
#define KYOJIN_MONSCREEN_HPP

#include "Kyojin/gamemode.hpp"
#include "Kyojin/light.hpp"

class Camera;
class Controller;
class ShapeNode;
class Texture;

class MonumentGameMode : public BasicGameMode {
public:
	MonumentGameMode()
	{
		selection = 0;
		loveMask = 0xFFFFF;
		hateMask = 0xFFFFF;
		padF0 = 0;
	}

	virtual bool init(int);
	virtual void initGfx(Gfx&);
	virtual void draw(Gfx&);

	void drawInfo(Gfx&, int);
	void drawDetails(Gfx&);
	void drawSelect(Gfx&);
	int monumentCount(int);
	int monumentType(int);

	ShapeNode* love[16];
	ShapeNode* hate[16];
	ShapeNode* flags[4];
	int padD0;
	Camera* camera;
	Window* preview;
	Texture* selectionTexture;
	Texture* infoTexture;
	int selection;
	int hateMask;
	int loveMask;
	int padF0;
	int screen;
	Controller* controller;
	float pitch;
	float yaw;
	Light light;
	bool showInfo;
	int scroll;
};

#endif
