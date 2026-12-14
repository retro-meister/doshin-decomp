#ifndef KYOJIN_MATERIAL_HPP
#define KYOJIN_MATERIAL_HPP

#include "Kyojin/colour.hpp"

class Texture;

class Material {
public:
	int mode;
	int type;
	int flags;
	int padC;
	int numTex;
	int texFlags[8];
	Texture* tex[8];
	Colour colour;
	int pad88[4];

	void init();
	void setColour(Colour& c, int alpha)
	{
		colour = c;
		colour.a = alpha;
	}
	void addTexture(Texture* t)
	{
		tex[numTex] = t;
		texFlags[numTex] = 0;
		numTex++;
	}
};

#endif
