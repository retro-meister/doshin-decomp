#ifndef KYOJIN_HUD_HPP
#define KYOJIN_HUD_HPP

#include "Kyojin/overlay.hpp"
#include "Kyojin/camera.hpp"
#include "Kyojin/debug.hpp"
#include "Kyojin/material.hpp"
#include "Kyojin/texture.hpp"

class TestNode : public Node {
public:
	virtual void update();
	virtual void draw(Gfx&);
};

class SodoruDebugOverlay : public Overlay {
public:
	SodoruDebugOverlay();
	virtual void draw(Gfx&);
};

class TownOverlay : public Overlay {
public:
	TownOverlay();
	virtual void draw(Gfx&);
	int disaster;
};

class MapOverlay : public Overlay {
public:
	MapOverlay();
	virtual void draw(Gfx&);
};

class Info1Overlay : public Overlay {
public:
	Info1Overlay();
	virtual void draw(Gfx&);
};

class Info2Overlay : public Overlay {
public:
	Info2Overlay();
	virtual void draw(Gfx&);
};

class Info3Overlay : public Overlay {
public:
	Info3Overlay();
	virtual void draw(Gfx&);
};

class Info4Overlay : public Overlay {
public:
	Info4Overlay();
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

	void addIcon(int, Vector3&, float);
	void setMark(class Object*, int);
	void clearMark();
	Vector2 mapPos(Vector3&);
	void centerMark();

	struct Icon {
		Icon() {}
		int id;
		Vector3 pos;
		float angle;
	};

	static Texture::Tile msgTiles[];
	static Texture::Tile msgTilesEN[];
	static Texture::Tile icoTiles[];

	Texture* mapTex;
	Texture* iconsTex;
	Texture* msgTex;
	bool active;
	Material mapMat;
	Material frameMat;
	Material msgMat;
	Vector2 center;
	Vector2 target;
	float alpha;
	float targetAlpha;
	float scale;
	float targetScale;
	Vector2 origin;
	int frame;
	int state;
	class Object* mark;
	float fade;
	int markTime;
	int message;
	bool zoom;
	bool zooming;
	bool showMap;
	bool pause;
	int mode;
	Material iconsMat;
	int numIcons;
	Icon icons[32];
};

class DoshIcon {
public:
	DoshIcon() { reset(0); }
	void reset(int type)
	{
		time = 0;
		current = type;
		target = type;
	}
	void give(Vector2&, int, float, Vector2&);
	int update();
	void draw(Gfx&);

	int time;
	int current;
	int target;
	Vector2 pos;
	Vector2 velocity;
	float size;
};

class DoshinOverlay : public Overlay {
public:
	DoshinOverlay();
	bool canGive(int);
	virtual void initGfx(Gfx&);
	virtual void draw(Gfx&);

	void doUpdate();
	void clearIcons();
	void drawIcons(Gfx&);
	Vector2 getIconPos(int, float, bool);
	void setIcons(int, int);
	bool giveIcon(Vector2&, int, float);

	float angle;
	bool clearing;
	int alpha;
	int flying;
	int timer;
	int state;
	DoshIcon icons[21];
};

extern WaterOverlay* waterOverlay;
extern DoshinOverlay* doshOverlay;
extern NiceMap* niceMap;
extern EditOverlay* editOverlay;
extern OverlaySwitch* overlay;

#endif
