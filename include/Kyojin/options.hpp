#ifndef KYOJIN_OPTIONS_HPP
#define KYOJIN_OPTIONS_HPP

class Stream;

struct Path {
	Path() { str[0] = 0; }

	char str[64];
};

class GameOptions {
public:
	Path getLangDir(char*);
	void configure();
	void setDefaults();
	void read(Stream*);
	void write(Stream*);

	bool stereo;
	bool rumble;
	bool newMap;
	unsigned char pad3;
	int language;
	int textLanguage;
	int subtitles;
	int loveMask;
	int hateMask;
	int gameStarted;
	int pad1C;
};

extern GameOptions gameOptions;

#endif
