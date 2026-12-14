#ifndef KYOJIN_MENU_HPP
#define KYOJIN_MENU_HPP

#include "Kyojin/node.hpp"

class Texture;

class Menu : public Node {
public:
	void show()
	{
		visible = true;
		confirmed = false;
		blinkSelection = false;
	}
	int getSelection() { return ids[selection]; }

	Menu(int x, int y, int w, int h)
	{
		selection = 0;
		num = 0;
		confirmed = false;
		visible = false;
		blinkSelection = false;
		this->x = x;
		this->y = y;
		this->w = w;
		this->h = h;
		texture = 0;
		scale = 1.0f;
	}

	virtual void draw(Gfx&);

	void add(char* name, int id, int tile)
	{
		if (num < 32) {
			ids[num] = id;
			names[num] = name;
			tiles[num] = tile;
			num++;
		}
	}

	char* names[32];
	int tiles[32];
	int ids[32];
	int selection;
	float scale;
	Texture* texture;
	bool confirmed;
	bool visible;
	bool blinkSelection;
	int x;
	int y;
	int w;
	int h;
	int num;
};

#endif
