#ifndef KYOJIN_STATS_HPP
#define KYOJIN_STATS_HPP

class Stream;

enum StatID {
	STAT_NONE,
	STAT_HEIGHT,
	STAT_GROW,
	STAT_WALK,
	STAT_HEARTS,
	STAT_SKULLS,
	STAT_HOLDHUMAN,
	STAT_HOLDTREE,
	STAT_STAMPHUMAN,
	STAT_OPENBOX,
	STAT_BREAKBUILDING,
	STAT_FALLDOWN,
	STAT_AVOIDFALLDOWN,
	STAT_HOLDTOOSMALL,
	STAT_JUMP,
	STAT_SLEEP,
	STAT_RAISE,
	STAT_LOWER,
	STAT_SLOWSTEPS,
	STAT_FLY,
	STAT_INWATER,
	STAT_POPULATION,
	STAT_POPULATIONINC,
	STAT_BUILDINGS,
	STAT_BUILDINGSINC,
	STAT_MONUMENTS,
	STAT_LANDSIZE,
	STAT_LANDTOSEA,
	STAT_SEASIZE,
	STAT_SEATOLAND,
	STAT_HIPSLIDE,
	STAT_NEWTREES,
	STAT_NUMDISASTERS,
	STAT_CURRTIME,
	STAT_LOVEMON,
	STAT_HATEMON,
	STAT_DAY,
};

class Stats {
public:
	Stats();
	void calcLoveValues();
	void compare(Stats*);
	char* name(int);
	void write(Stream*);
	void read(Stream*);
	void reset();
	void set(int, int);
	void bitOR(int, int);
	int get(int);
	void add(int, int);
	int getLove(int idx) { return (&heightLove)[idx]; }
	static Stats* getDay(int);

	int counters[37];
	int heightLove;
	int humanLove;
	int natureLove;
	int walkLove;
	int actionLove;
};

extern Stats gameStats[50];
extern Stats* stats;

extern void getGameStats(bool);
extern int allStatsOR(int);
extern bool gameStatsLoaded;
extern void clearGameStats();

#endif
