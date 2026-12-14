#ifndef KYOJIN_CUBEGFX_HPP
#define KYOJIN_CUBEGFX_HPP

#include <dolphin/gx.h>
#include <dolphin/os/OSFont.h>

#include "Kyojin/gfx.hpp"
#include "Kyojin/matrix.hpp"

struct LITLight;

struct FrameBuffer {
	FrameBuffer(int sz)
	{
		ptr = new u8[sz];
		size = sz;
	}

	void* ptr;
	int size;
};

class CubeGfx : public Gfx {
public:
	CubeGfx() { _334 = false; }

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
	void drawROMString(char*, float, float);
	void drawROMChar(unsigned int, float, float);
	void drawBitmapString(char*, float, float);
	static void setHangDiag(bool);
	static void printHangDiag();
	void setRenderMode(int);
	void useVtxBuffer(VtxBuffer*);

	bool drawing;
	int zFunc;
	bool _8C;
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
	LITLight* cpLights[8];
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
	int _2C4;
	u32 lightMask;
	int _2CC;
	VtxBuffer* curVtxBuf;
	f32 projv[7];
	f32 viewportv[6];
	Light* shadowLight;
	Light* specLight;
	int matFlags;
	OSFontHeader* fontHeader;
	u8* dlBuf;
	int dlPos;
	int numShapes;
	int numGeos;
	int numMats;
	int numMtxs;
	int numShaders;
	bool _334;
};

extern CubeGfx cubeGfx;

#endif
