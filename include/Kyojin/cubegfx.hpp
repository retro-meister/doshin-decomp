#ifndef KYOJIN_CUBEGFX_HPP
#define KYOJIN_CUBEGFX_HPP

#include <dolphin/gx.h>

#include "Kyojin/gfx.hpp"

struct FrameBuffer {
	void* ptr;
	int size;
};

class CubeGfx : public Gfx {
public:
	void init();
	void initGame();
	void drawTitles();
	void loadTextures();
	void drawMsg(char*);
	void startDraw();
	void endDraw();
	void endFrame();
	void setupDraw2D();
	void setColour(Colour&);
	void drawString(char*, float, float);

	char pad7C[0x90 - sizeof(Gfx)];
	FrameBuffer* frameBuffer[2];
	char pad98[0xA4 - 0x98];
	GXRenderModeObj renderMode;
	char padE0[0x334 - 0xE0];
	bool _334;
};

extern CubeGfx cubeGfx;

#endif
