#ifndef KYOJIN_COMMENTS_HPP
#define KYOJIN_COMMENTS_HPP

#include "Kyojin/gamemode.hpp"
#include "Kyojin/gfx.hpp"
#include "Kyojin/material.hpp"
#include "Kyojin/options.hpp"
#include "Kyojin/texture.hpp"

class CommentsGameMode : public BasicGameMode {
public:
	virtual bool init(int);
	virtual void initGfx(Gfx&);
	virtual void draw(Gfx&);

	void setLine(int index, Texture::Tile* list, int love);
	void drawComment(Gfx& gfx, Texture::Tile* tile, int y, float fade)
	{
		Material m;
		m.addTexture(text);
		m.mode = 3;
		m.type = 2;
		m.colour.set(255, 255, 255, 255.0f * fade);
		gfx.useMaterial(&m);
		int x = 320 - tile->getWidth() / 2;
		text->drawTile(gfx, tile, x, y, 1.0f, 1.0f);
	}

	void drawLine(Gfx& gfx, int line, int& y)
	{
		int spacing = 40;
#ifdef VERSION_PAL
		if (!gameOptions.isJapanese()) {
			Texture::Tile tile;
			tile.set(0, 0, values[line] * 20, 360, values[line] * 20 + 20);
			text->tile = line;
			drawComment(gfx, &tile, y += spacing, fade[line]);
		} else {
#else
		if (tiles[line]) {
#endif
			drawComment(gfx, tiles[line], y += spacing, fade[line]);
		}
	}

	Texture* background;
	Texture* text;
	int line;
	int timer;
	float fade[5];
	Texture::Tile* tiles[5];
#ifdef VERSION_PAL
	int values[5];
#endif
};

#endif
