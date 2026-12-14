#ifndef KYOJIN_OPTIONS_HPP
#define KYOJIN_OPTIONS_HPP

struct Path {
	Path() { str[0] = 0; }

	char str[64];
};

class GameOptions {
public:
	Path getLangDir(char*);

	int pad0;
	int language;
	int pad8[6];
};

extern GameOptions gameOptions;

#endif
