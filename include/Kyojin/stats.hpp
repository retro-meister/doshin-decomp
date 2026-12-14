#ifndef KYOJIN_STATS_HPP
#define KYOJIN_STATS_HPP

class Stats {
public:
	Stats();
	void calcLoveValues();

	int pad0[37];
	int heightLove;
	int humanLove;
	int natureLove;
	int walkLove;
	int actionLove;
};

extern Stats gameStats[50];

#endif
