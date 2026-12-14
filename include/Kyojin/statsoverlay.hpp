#ifndef KYOJIN_STATSOVERLAY_HPP
#define KYOJIN_STATSOVERLAY_HPP

#include "Kyojin/overlay.hpp"

class Texture;

class StatsOverlay : public Overlay {
public:
	StatsOverlay();
	virtual ~StatsOverlay() {}
	virtual void draw(Gfx&);
	virtual void update();
	virtual void initGfx(Gfx&);

	void startAuto();
	bool isDone();
	void drawRow(Gfx&, int, int, int, int = 1);
	void drawTitle(Gfx&, int, int, int, int);

	int frame;
	int page;
	int y;
	int x;
	Texture* texture;
};

extern StatsOverlay* statsPage;

#endif
