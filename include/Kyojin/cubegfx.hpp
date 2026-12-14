#ifndef KYOJIN_CUBEGFX_HPP
#define KYOJIN_CUBEGFX_HPP

#include <dolphin/gx.h>
#include <dolphin/os/OSFont.h>

extern "C" {
#include <charPipeline/anim.h>
#include <charPipeline/texPalette.h>
}

#include "Kyojin/gfx.hpp"
#include "Kyojin/matrix.hpp"
#include "Kyojin/shape.hpp"
#include "Kyojin/texture.hpp"

namespace charPipeline {
struct Light;
}

struct Actor;
class FileStream;

struct FrameBuffer {
#ifdef TARGET_PC
	DOSHIN_HEAP_OBJECT
#endif
	FrameBuffer(int sz)
	{
#ifdef TARGET_PC
		ptr = doshin_array<u8>(sz);
#else
		ptr = new u8[sz];
#endif
		size = sz;
	}

	void* ptr;
	int size;
};

class CubeGfx : public Gfx {
public:
	CubeGfx() { debugDrawReady = false; }

	virtual void init();
	virtual void startDraw();
	virtual void endDraw();
	virtual void endFrame();
	virtual int waitDrawDone();
	virtual void setClearScreen(bool, bool);
	virtual void update();
	virtual void setupDraw2D();
	virtual void setClearColour(Colour&);
	virtual void setViewport(float, float, float, float);
	virtual void setScissor(float, float, float, float);
	virtual void setPixel(Colour&, int, int);
	virtual Colour getPixel(int, int);
	virtual void beginPrim(int, int, int);
	virtual void primPos(float, float, float);
	virtual void primNrm(float, float, float);
	virtual void primTex(float, float);
	virtual void primClr(Colour&);
	virtual void endPrim();
	virtual void setCamera(Camera*);
	virtual Camera* getCamera() { return camera; }
	virtual void resetLights();
	virtual void addLight(Light*);
	virtual void removeLight(Light*);
	virtual void rotToView(Matrix*);
	virtual void rotToViewY(Matrix*);
	virtual int startList();
	virtual void callList(int);
	virtual void drawCube();
	virtual void drawSphere(int, int);
	virtual Shape* loadShape(char*, char*, char*);
	virtual void unloadShape(Shape*);
	virtual Texture* loadTexture(char*);
	virtual Geo* createGeo();
	virtual Material* createMaterial();
	virtual void drawCube(float);
	virtual void drawShape(Shape*);
	virtual void drawGeo(Geo*);
	virtual void compileGeo(Geo*);
	virtual void useMaterial(Material*);
	virtual void useTexture(Texture*, int);
	virtual void setTexGen(int, int);
	virtual void setZFunc(int);
	virtual void setFog(int, int, Colour&);
	virtual void loadLights();
	virtual Matrix* getViewMtx() { return &viewMtx; }
	virtual Matrix* getViewMtxRTY() { return &viewMtxRTY; }
	virtual void drawRectangle(float, float, float, float);
	virtual void drawFrame(float, float, float, float);
	virtual void drawRectangleGrad(float, float, float, float, Colour&, Colour&);
	virtual void setTexPos(float, float, float, float);
	virtual void loadModMatrix(Matrix*);
	virtual void loadReflectMatrix(Matrix*);
	virtual void loadMatrix(Matrix*, bool);
	virtual void loadIdentMatrix();
	virtual void useMatrix(Matrix*);
	virtual void loadSpecularMatrix(Matrix*, float);
	virtual void loadVMapMatrix(Matrix*);
	virtual void loadShadowMatrix(Matrix*, float);
	virtual void loadMapMatrices(float, float);
	virtual void startTimerTag(int);
	virtual void stopTimerTag(int);
	virtual void projectWorld(Vector3&);
	virtual void projectView(Vector3&);
	virtual Texture* createTexture();
	virtual Texture* createTexture(int, int, int, void*);
	virtual void copyTexture(Texture*, int, int, int, int, int);
	virtual void useShapeMaterial(Material*);
	virtual void drawString(char*, float, float);
	virtual void setColour(Colour&);
	virtual void setTexScale(float, float);
	virtual void setCullMode(int);
	virtual void drawDebug(int);
	virtual int endList();
	virtual void sendGeo(Geo*);

	void initGame();
	void drawTitles();
	void loadTextures();
	void drawMsg(char*);
	void resetGP();
#ifdef VERSION_PAL
	void drawROMString(char*, float, float);
	void drawROMChar(unsigned int, float, float);
	void drawBitmapString(char*, float, float);
#endif
	static void setHangDiag(bool);
	static void printHangDiag();
	void setRenderMode(int);
	void useVtxBuffer(VtxBuffer*);

	bool drawing;
	int zFunc;
	bool unusedFlag8C;
	bool clearColourBuf;
	bool clearZBuf;
	FrameBuffer* frameBuffer[2];
	FrameBuffer* dispFB;
	FrameBuffer* drawFB;
	void* fifoBuf;
	GXRenderModeObj renderMode;
	float texScaleX;
	float texScaleY;
	float texU0;
	float texV0;
	float texU1;
	float texV1;
	charPipeline::Light* cpLights[8];
	Light* lights[8];
	Mtx mvMtx;
	Mtx invMvMtx;
	Mtx nrmMtx;
	Camera* camera;
	GXColor clearColour;
	Matrix viewMtx;
	Matrix modelMtx;
	Matrix viewMtxRT;
	Matrix viewMtxRTY;
	Matrix identMtx;
	int numLights;
	int lightState;
	u32 lightMask;
	int unused2CC;
	VtxBuffer* curVtxBuf;
	f32 projv[7];
	f32 viewportv[6];
	Light* shadowLight;
	Light* specLight;
	int matFlags;
#ifdef VERSION_PAL
	OSFontHeader* fontHeader;
#endif
	u8* dlBuf;
	int dlPos;
	int numShapes;
	int numGeos;
	int numMats;
	int numMtxs;
	int numShaders;
	bool debugDrawReady;
};

class CPDataFileMgr {
public:
	void reset() { numFiles = 0; }
	void add(FileStream* file, int track)
	{
		if (file) {
			memTrack[numFiles] = track;
			files[numFiles] = file;
			used[numFiles] = false;
			numFiles++;
		}
	}
	void release();
	void done() { release(); }
	void* find(char* name);

	int memTrack[8];
	bool used[8];
	FileStream* files[8];
	int numFiles;
};

class CubeTexture : public Texture {
public:
	CubeTexture()
	{
		palette = 0;
		loading = false;
		file = 0;
	}

	virtual void setPixel(Colour&, int, int);
	virtual void invalidate();
	virtual void setWrap(bool, bool);
	virtual int getWidth();
	virtual int getHeight();
	virtual bool loadASync(char*);
	virtual void free();
	virtual bool checkLoad();
	virtual void syncLoad();
#ifdef TARGET_PC
	virtual void loadFromRAM(void*, unsigned int);
#else
	virtual void loadFromRAM(void*);
#endif
	virtual void write(Stream&);

	void init(GXTexFmt fmt, int w, int h, void* img, u32 size = 0)
	{
		bufSize = size;
		data = img;
		format = fmt;
		width = w;
		height = h;
		GXInitTexObj(&texObj, data, w, h, fmt, GX_CLAMP, GX_CLAMP, GX_FALSE);
		GXInitTexObjLOD(&texObj, GX_LINEAR, GX_LINEAR, 0.0f, 0.0f, 0.0f, GX_FALSE, GX_FALSE, GX_MAX_ANISOTROPY);
	}

	void finishLoad(char* name);

	TEXPalettePtr palette;
	GXTexObj texObj;
	void* data;
	FileStream* file;
	int width;
	int height;
#ifdef VERSION_PAL
	int bufSize;
	GXTexFmt format;
#else
	int format;
	int bufSize;
#endif
};

class CubeShape : public Shape {
public:
	CubeShape()
	{
		actor = 0;
		anim = 0;
		ctrl = 0;
		actFile = 0;
		anmFile = 0;
		gplFile = 0;
		tplFile = 0;
		name = 0;
		animName = 0;
		loading = false;
		dir = 0;
	}

	virtual void useAnimFrom(Shape*);
	virtual void loadShape(char*, char*, char*);
	virtual void doTick();
	virtual void setSpeed(float);
	virtual void setTime(float);
	virtual void setSeq(int);
	virtual int numSeq();
	virtual Matrix* getBoneMtx(int);
	virtual int numBones();
	virtual int numFrames(int);
	virtual void buildMatrices(Matrix*);
	virtual bool hasAnim() { return anim != 0; }
	virtual void syncLoad();
	virtual bool checkLoad();

	void doLoad();

	Actor* actor;
	ANIMBank* anim;
	Control* ctrl;
	FileStream* actFile;
	FileStream* anmFile;
	FileStream* gplFile;
	FileStream* tplFile;
	char* name;
	char* animName;
	char* dir;
	bool loading;
};

extern CubeGfx cubeGfx;
extern CPDataFileMgr cpFileMgr;

#endif
