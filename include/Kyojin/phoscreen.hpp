#ifndef KYOJIN_PHOSCREEN_HPP
#define KYOJIN_PHOSCREEN_HPP

#include "Kyojin/filehandler.hpp"
#include "Kyojin/gamemode.hpp"
#include "Kyojin/sys.hpp"

class Photo {
public:
	Photo() { file.name[0] = 0; init(320, 224); }

	void init(int, int);

	void reset(int w, int h)
	{
		texture = 0;
		rawData = 0;
		loaded = 0;
		width = w;
		height = h;
		fileIndex = -1;
	}
	void free();
	void grab(Gfx&);
	void readJPEG(Stream&, int);
	void writeJPEG(Stream&, int);

	int loaded;
	int width;
	int height;
	Texture* texture;
	unsigned char* rawData;
	int fileIndex;
	CardFileInfo file;
};

class PhotoFileHandler : public FileHandler {
public:
	PhotoFileHandler(char*, Photo*);
	virtual void writeSection(Stream&, int);
	virtual void readSection(Stream&, int);

	Photo* photo;
};

class PhotoGameMode : public BasicGameMode {
public:
	virtual bool init(int);
	virtual void initGfx(Gfx&);
	virtual void draw(Gfx&);
	virtual void drawThumbs(Gfx&);
	virtual void drawPhoto(Gfx&);

	void drawOverlay(Gfx&);
	bool tryLoad(Photo*, int);
	void startLoadThumbs();
	bool checkCard();

	int screen;
	int pad44;
	Photo photo;
	Photo thumbnails[12];
	unsigned long long pad590[6];
	int loadedIndex;
	int selection;
	int count;
	int scanned;
	bool loading;
	Texture* background;
	Texture* buttons;
	int pageStart;
};

#endif
