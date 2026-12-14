#ifndef KYOJIN_MATERIAL_HPP
#define KYOJIN_MATERIAL_HPP

#include "Kyojin/colour.hpp"

class Texture;

class Material {
public:
	int mode;
	int type;
	int blend;
	int zMode;
	int numTex;
	int texFlags[8];
	Texture* tex[8];
	Colour colour;
	Colour ambient;
	Colour specular;
	int flags;
	unsigned char alpha;

	void init();
	void setColour(Colour& c, int alpha)
	{
		colour = c;
		colour.a = alpha;
	}
	void setColour(Colour c) { colour = c; }
	void setSpecular(Colour c) { specular = c; }
	void scaleColour(float f)
	{
		colour.r = colour.r * f;
		colour.g = colour.g * f;
		colour.b = colour.b * f;
		colour.a = colour.a * f;
	}
	void addTexture(Texture* t, int flag = 0)
	{
		tex[numTex] = t;
		texFlags[numTex] = flag;
		numTex++;
	}
};

#endif
