#ifndef KYOJIN_STATS_HPP
#define KYOJIN_STATS_HPP

class Stream;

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
