#ifndef KYOJIN_HUD_HPP
#define KYOJIN_HUD_HPP

#include "Kyojin/overlay.hpp"
#include "Kyojin/camera.hpp"
#include "Kyojin/debug.hpp"
#include "Kyojin/material.hpp"

class TestNode : public Node {
public:
	virtual void update();
	virtual void draw(Gfx&);
};

class EditOverlay : public Overlay {
public:
	EditOverlay() : Overlay("Log/Editor") { num = selection = 0; }
	virtual void draw(Gfx&);

	EditValue values[64];
	int num;
	int selection;
};

class WaterOverlay : public Overlay {
public:
	WaterOverlay(Camera*);
	virtual void draw(Gfx&);
	Camera* camera;
};

class OverlaySwitch : public Node {
public:
	OverlaySwitch();
	virtual void initGfx(Gfx&);
	virtual void draw(Gfx&);
	void addOverlay(Overlay*);

	Camera camera;
	Overlay* overlays[16];
	int num;
	int current;
};

class NiceMap : public Overlay {
public:
	NiceMap();
	virtual void update();
	virtual void initGfx(Gfx&);
	virtual void draw(Gfx&);
	virtual void switched();
	void drawMsg(Gfx&, int, int, int);

	char pad20[0x178];
	class Object* mark;
	char pad19C[0xC];
	bool zoom;
	bool zooming;
	bool showMap;
	bool pause;
	int mode;
	Material iconsMat;
	int numIcons;
	char pad21C[0x280];
};

class DoshinOverlay : public Overlay {
public:
	DoshinOverlay();
	bool canGive(int);
	virtual void initGfx(Gfx&);
	virtual void draw(Gfx&);

	char pad20[0x2B8];
};

extern WaterOverlay* waterOverlay;
extern DoshinOverlay* doshOverlay;
extern NiceMap* niceMap;
extern EditOverlay* editOverlay;
extern OverlaySwitch* overlay;

#endif
