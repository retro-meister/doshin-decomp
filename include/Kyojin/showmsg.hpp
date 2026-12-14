#ifndef KYOJIN_SHOWMSG_HPP
#define KYOJIN_SHOWMSG_HPP

class Gfx;
class Texture;

class ErrorMessage {
public:
	Texture* font;

	void show(Gfx&, int, int);
	bool ask(Gfx&, int, int);
	bool drawMsg(Gfx&, int, int);
	void initGfx(Gfx&);
};

#endif
