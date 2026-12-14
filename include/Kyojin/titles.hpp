#ifndef KYOJIN_TITLES_HPP
#define KYOJIN_TITLES_HPP

#include "Kyojin/gamemode.hpp"
#include "Kyojin/material.hpp"
#include "Kyojin/options.hpp"
#include "Kyojin/texture.hpp"

class LangSelGameMode : public BasicGameMode {
public:
	virtual bool init(int);
	virtual void initGfx(Gfx&);
	virtual void draw(Gfx&);

	Texture* texture;
	Material material;
	int selection;
};

class NewMapGameMode : public BasicGameMode {
public:
	virtual void initGfx(Gfx&);
	virtual Menu* createMenu();
	virtual void onMenu(int);
	virtual void draw(Gfx&);

	Texture* background;
	Texture* items;
	int pad48;
};

class FormatGameMode : public BasicGameMode {
public:
	virtual bool init(int);
	virtual void initGfx(Gfx&);
	virtual void draw(Gfx&);

	Texture* background;
	Texture* yes;
	Texture* no;
	Texture* message;
	int selection;
};

class OptionsGameMode : public BasicGameMode {
public:
	virtual bool init(int);
	virtual void initGfx(Gfx&);
	virtual void draw(Gfx&);

	Texture* background;
	Texture* items;
	Material bgMaterial;
	Material onMaterial;
	Material offMaterial;
	int selection;
	GameOptions options;
};

class StatsGameMode : public BasicGameMode {
public:
	virtual bool init(int);
	virtual Menu* createMenu();
	virtual void onMenu(int);
	virtual void draw(Gfx&);

	int game;
	int line;
};

class TitleGameMode : public BasicGameMode {
public:
	TitleGameMode();

	virtual bool init(int);
	virtual void initGfx(Gfx&);
	virtual Menu* createMenu();
	virtual void onMenu(int);
	virtual void draw(Gfx&);

	Texture* menuTexture;
	Texture* background;
	Texture* copyright;
	Texture* logo;
	Texture::Tile backgroundTile;
	int phase;
	int scrollStepX;
	int scrollStepY;
	int frame;
	float fade;
};

#endif
