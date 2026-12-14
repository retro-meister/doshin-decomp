#ifndef KYOJIN_GAMEFILEHANDLER_HPP
#define KYOJIN_GAMEFILEHANDLER_HPP

#include "Kyojin/filehandler.hpp"

class Map;

class GameFileHandler : public FileHandler {
public:
	virtual void writeSection(Stream&, int);
	virtual void readSection(Stream&, int);

	void setMap(Map*);
	void setBannerLang();

	Map* saveMap;
	bool optionsOnly;
	long long loadedCardID;
};

extern GameFileHandler gameFile;

#endif
