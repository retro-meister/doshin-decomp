#ifndef KYOJIN_MUSYXMGR_HPP
#define KYOJIN_MUSYXMGR_HPP

class Object;

class MusyxMgr {
public:
	void playFX(int, bool, Object*);
	void playStereoGroup(int, float);
};

extern MusyxMgr* sndMgr;

#endif
