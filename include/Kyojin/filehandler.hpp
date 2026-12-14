#ifndef KYOJIN_FILEHANDLER_HPP
#define KYOJIN_FILEHANDLER_HPP

class Stream;
class Texture;

class FileHandler {
	char data[0x80];
public:
	virtual void writeSection(Stream&, int) = 0;
	virtual void readSection(Stream&, int) = 0;

	void init(char*);
	void addSection(int);
	bool check();
	void loadSection(int);
	bool saveSection(int);
	bool create();
	bool exists();
	bool erase();
	int getSectionSize(int);
	int bannerSize();
	void skipBanner(Stream&);
	void writeBanner(Stream&);
	void setBanner(char*, char*, Texture*);

	int pad84;
};

#endif
