#ifndef KYOJIN_OPTIONS_HPP
#define KYOJIN_OPTIONS_HPP

class Stream;

struct Path {
	Path() { str[0] = 0; }

	char str[64];
};

class GameOptions {
public:
#ifdef VERSION_PAL
	Path getLangDir(char*);
#endif

	bool isJapanese() const
	{
#ifdef VERSION_PAL
		return language == 1;
#else
		return true;
#endif
	}

	void configure();
	void setDefaults();
	void read(Stream*);
	void write(Stream*);

	bool rumble;
	bool stereo;
	bool newMap;
	unsigned char pad3;
#ifdef VERSION_PAL
	int language;
	int textLanguage;
#endif
	int subtitles;
	int loveMask;
	int hateMask;
	int gameStarted;
	int pad1C;
};

extern GameOptions gameOptions;

#endif
