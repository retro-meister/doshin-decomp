#ifndef KYOJIN_FILEHANDLER_HPP
#define KYOJIN_FILEHANDLER_HPP

class Stream;
class Texture;

class FileHandler {
public:
	char* filename;
	int sectionSizes[8];
	bool sectionValid[8];
	int numSections;
	char comment1[32];
	char comment2[32];
	Texture* iconTex;
	long long cardID;

	virtual void writeSection(Stream&, int) = 0;
	virtual void readSection(Stream&, int) = 0;

	void init(char*);
	void addSection(int);
	bool check();
	bool loadSection(int);
	bool saveSection(int);
	bool loadSection(void*, int, int);
	bool saveSection(void*, int, int);
	bool create();
	bool exists();
	bool erase();
	int getTotalSize();
	int getSectionSize(int);
	bool getSectionCheck(int);
	int bannerSize();
	void skipBanner(Stream&);
	void writeBanner(Stream&);
	void setBanner(char*, char*, Texture*);
};

#endif
