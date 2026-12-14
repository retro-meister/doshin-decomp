#ifndef KYOJIN_COLOUR_HPP
#define KYOJIN_COLOUR_HPP

class Colour {
public:
	Colour() {}
	Colour(unsigned char red, unsigned char green, unsigned char blue, unsigned char alpha)
	{
		r = red;
		g = green;
		b = blue;
		a = alpha;
	}
	void set(unsigned int red, unsigned int green, unsigned int blue, unsigned int alpha)
	{
		r = red;
		g = green;
		b = blue;
		a = alpha;
	}

	unsigned char r, g, b, a;

	static Colour BLACK;
	static Colour LTGREY;
	static Colour DKGREY;
	static Colour WHITE;
	static Colour RED;
	static Colour GREEN;
	static Colour BLUE;
	static Colour LTBLUE;
	static Colour DKBLUE;
	static Colour YELLOW;
	static Colour ORANGE;
};

#endif
