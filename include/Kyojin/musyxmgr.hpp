#ifndef KYOJIN_MUSYXMGR_HPP
#define KYOJIN_MUSYXMGR_HPP

#include "Kyojin/filestream.hpp"
#ifdef TARGET_PC
#include "pc_heap.hpp"
#include <atomic>
#endif

class ARAMStream;
class Object;
struct DSPHeader;

class SndGroup {
public:
	SndGroup();
	void load(int, int, char*);
	void update();
	void play(int, int);

	int sequence;
	ARAMStream* aram;
	MemStream project;
	MemStream sampleDir;
	MemStream pool;
	int groupID;
	int effectID;
	int pad70;
	unsigned int aramAddress;
	unsigned int sampleBytes;
	int volume;
	int pan;
	unsigned int voice;
	int targetVolume;
	int fadeIn;
	int fadeOut;
	bool fading;
};

class SndStream {
public:
	void init();
	bool open(char*, char*);
	bool getVolState();
	void close();
	void deactivate();
	void stop(bool);
	void start();
	void mix(int);
	static void readCallback(int);
#ifdef TARGET_PC
	static unsigned int updateCallback(void*, unsigned int, void*, unsigned int, unsigned int);
#else
	static unsigned long updateCallback(void*, unsigned long, void*, unsigned long, unsigned long);
#endif

	enum State {
		Idle,
		HeaderPending,
		Playing,
		Draining,
		BufferPending,
#ifdef TARGET_PC
		BufferReady,
#endif
		FadingOut,
		Paused
	};

	struct VolumeBlock {
		int samples;
		int active;
	};

	FileStream* file;
	FileStream* volumeFile;
	unsigned char* buf;
	int bufLen;
	int samples;
	DSPHeader* header;
	int startOffset;
	int fileBytes;
	int position;
	int writeHalf;
	int halfBytes;
	int halfSamples;
	unsigned int stream;
	MemStream data;
#ifdef TARGET_PC
	std::atomic<State> state;
	bool readPending = false;
#else
	State state;
#endif
	int volume;
	int pan;
	int targetVolume;
	SndStream* partner;
	VolumeBlock* volumeBlocks;
	int volumeBlockCount;
	int startFrame;
};

class MusyxMgr {
public:
#ifdef TARGET_PC
	DOSHIN_HEAP_OBJECT
#endif
	void init();
	void update();
	void pause();
	void restart();
	void stopAll();
	void setStereo(bool);
	bool setEnvStream(int);
	bool setEnvGroup(int, float);
	void stopStream(int, bool);
	bool playStream(int, char*, char*);
	bool startStream(int, char*, char*);
	void playGroup(int, Object*);
	void playStereoGroup(int, float);
	bool getVolPan(Object*, int*, int*);
	void loopFX(int, Object*);
	void playFX(int, bool, Object*);
	void stopFX(int);

	bool paused;
	SndGroup groups[20];
	SndStream streams[3];
	int environmentGroup;
	int environmentStream;
	bool stereo;
	unsigned int effects[300];
};

extern MusyxMgr* sndMgr;

#endif
