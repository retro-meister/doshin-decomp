#ifndef KYOJIN_FILEHANDLER_HPP
#define KYOJIN_FILEHANDLER_HPP

class Stream;
class Texture;

struct FileHandlerStorage {
	char data[0x80];
};

class FileHandler : public FileHandlerStorage {
public:
	virtual void writeSection(Stream&, int) = 0;
	virtual void readSection(Stream&, int) = 0;

	void init(char*);
	void addSection(int);
	bool check();
	void loadSection(int);
	int getSectionSize(int);
	int bannerSize();
	void skipBanner(Stream&);
	void writeBanner(Stream&);
	void setBanner(char*, char*, Texture*);

	int pad84;
};

#endif
