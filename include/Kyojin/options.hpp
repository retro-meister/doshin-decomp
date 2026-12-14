#ifndef KYOJIN_OPTIONS_HPP
#define KYOJIN_OPTIONS_HPP

class GameOptions {
public:
	int pad0;
	int language;
	int pad8[6];
};

extern GameOptions gameOptions;

#endif
