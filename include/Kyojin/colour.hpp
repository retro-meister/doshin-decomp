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
#ifdef TARGET_PC
	void operator*=(const Colour& c)
#else
	void operator*=(Colour& c)
#endif
	{
		r = (r * c.r) >> 8;
		g = (g * c.g) >> 8;
		b = (b * c.b) >> 8;
		a = (a * c.a) >> 8;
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

class ColourRamp {
public:
	ColourRamp() { num = 0; }

	void add(const Colour& c)
	{
		if (num < 8) {
			cols[num++] = c;
		}
	}
	static Colour lerp(Colour& c0, Colour& c1, float frac)
	{
		Colour c;
		c.r = frac * (c1.r - c0.r) + c0.r;
		c.g = frac * (c1.g - c0.g) + c0.g;
		c.b = frac * (c1.b - c0.b) + c0.b;
		c.a = frac * (c1.a - c0.a) + c0.a;
		return c;
	}
	Colour get(float t)
	{
		float f = t * (num - 1);
		int i = f;
		float frac = f - i;
		return lerp(cols[i], cols[i + 1], frac);
	}

	Colour cols[8];
	int num;
};

#endif
