#ifndef KYOJIN_GFX_HPP
#define KYOJIN_GFX_HPP

#ifdef TARGET_PC
#include "pc_heap.hpp"
#endif

#include "Kyojin/colour.hpp"

class Camera;
class Node;
class Light;
class Material;
class Matrix;
class Shape;
class Texture;
class Vector2;
class Vector3;

class VtxBuffer {
public:
#ifdef TARGET_PC
	DOSHIN_HEAP_OBJECT
#endif
	VtxBuffer()
	{
		pos = 0;
		normals = 0;
		colours = 0;
		colours2 = 0;
		tex = 0;
	}

	Vector3* pos;
	Vector3* normals;
	Colour* colours;
	Colour* colours2;
	Vector2* tex;
	int numPos;
	int numNormals;
	int numColours;
	int numColours2;
	int numTex;
};

struct Font {
	void init(float width, float height)
	{
		w = width;
		h = height;
#ifdef VERSION_PAL
		type = 0;
#endif
	}

	float w;
	float h;
#ifdef VERSION_PAL
	int type;
#endif
};

class Geo {
public:
#ifdef TARGET_PC
	DOSHIN_HEAP_OBJECT
#endif
	Geo();

	bool sharedIndex;
	short* indices;
	int numIndices;
	int primType;
	int flags;
	int displayList;
	VtxBuffer* vtxBuffer;
	int lodLevel;
	bool dynamic;
};

class Gfx {
public:
	Gfx();

	virtual void init() {}
	virtual void startDraw() {}
	virtual void endDraw() {}
	virtual void endFrame() {}
#if defined(VERSION_PAL) || defined(TARGET_PC)
	virtual int waitDrawDone() { return 0; }
#else
	virtual int waitDrawDone() {}
#endif
	virtual void setClearScreen(bool, bool) {}
	virtual void update() {}
	virtual void setupDraw2D() {}
#ifdef TARGET_PC
	void setClearColour(Colour&& c) { setClearColour(c); }
	void setColour(Colour&& c) { setColour(c); }
#endif
	virtual void setClearColour(Colour&) {}
	virtual void setViewport(float, float, float, float) {}
	virtual void setScissor(float, float, float, float) {}
	virtual void setPixel(Colour&, int, int) {}
#if defined(VERSION_PAL) || defined(TARGET_PC)
	virtual Colour getPixel(int, int) { return Colour::WHITE; }
#else
	virtual Colour getPixel(int, int) {}
#endif
	virtual void beginPrim(int, int, int) {}
	virtual void primPos(float, float, float) {}
	virtual void primNrm(float, float, float) {}
	virtual void primTex(float, float) {}
	virtual void primClr(Colour&) {}
	virtual void endPrim() {}
	virtual void setCamera(Camera*) {}
	virtual Camera* getCamera() { return 0; }
	virtual void resetLights() {}
	virtual void addLight(Light*) {}
	virtual void removeLight(Light*) {}
	virtual void print(char*) {}
	virtual void mulMatrix(Matrix*) {}
	virtual void rotToView(Matrix*) {}
	virtual void rotToViewY(Matrix*) {}
	virtual void pushMatrix() {}
	virtual void popMatrix() {}
	virtual int startList() { return 0; }
#ifdef TARGET_PC
	virtual int endList() { return 0; }
#else
	virtual void endList() {}
#endif
	virtual void callList(int) {}
	virtual void printStats() {}
	virtual void drawCube() {}
	virtual void drawSphere(int, int) {}
#if defined(VERSION_PAL) || defined(TARGET_PC)
	virtual Shape* loadShape(char*, char*, char*) { return 0; }
#else
	virtual Shape* loadShape(char*, char*, char*) {}
#endif
	virtual void unloadShape(Shape*) {}
	virtual Texture* loadTexture(char*) { return 0; }
	virtual Geo* createGeo() { return 0; }
	virtual Material* createMaterial() { return 0; }
	virtual void drawCube(float) {}
	virtual void drawShape(Shape*) {}
	virtual void drawGeo(Geo*) {}
	virtual void compileGeo(Geo*) {}
	virtual void useMaterial(Material*) {}
	virtual void useTexture(Texture*, int) {}
	virtual void setTexGen(int, int) {}
	virtual void setZFunc(int) {}
	virtual void setFog(int, int, Colour&) {}
	virtual void loadLights() {}
	virtual Matrix* getViewMtx() { return 0; }
	virtual Matrix* getViewMtxRTY() { return 0; }
	virtual void drawRectangle(float, float, float, float) {}
	virtual void drawFrame(float, float, float, float) {}
	virtual void drawRectangleGrad(float, float, float, float, Colour&, Colour&) {}
	virtual void setTexPos(float, float, float, float) {}
	virtual void loadModMatrix(Matrix*) {}
	virtual void loadReflectMatrix(Matrix*) {}
	virtual void loadMatrix(Matrix*, bool) {}
	virtual void loadIdentMatrix() {}
	virtual void useMatrix(Matrix*) {}
	virtual void loadSpecularMatrix(Matrix*, float) {}
	virtual void loadVMapMatrix(Matrix*) {}
	virtual void loadShadowMatrix(Matrix*, float) {}
	virtual void loadMapMatrices(float, float) {}
	virtual void startTimerTag(int) {}
	virtual void stopTimerTag(int) {}
	virtual void projectWorld(Vector3&) {}
	virtual void projectView(Vector3&) {}
	virtual Texture* createTexture() { return 0; }
	virtual Texture* createTexture(int, int, int, void*) { return 0; }
	virtual void copyTexture(Texture*, int, int, int, int, int) {}
	virtual void useShapeMaterial(Material*) {}
	virtual void drawString(char*, float, float) {}
	virtual void setColour(Colour&) {}
	virtual void setTexScale(float, float) {}
	virtual void setCullMode(int) {}
	virtual void drawDebug(int) {}

	float width;
	float height;
	Texture* waterTexSrc;
	Texture* waterTex;
	Texture* specTex;
	Texture* fontTex;
	Texture* whiteTex;
	Texture* cardBanner;
	Texture* cardIcon;
	Texture* ninLogoTex;
#ifdef VERSION_PAL
	Texture* romFontTex;
#endif
	Material* material;
	Font font32;
	Font smallFont;
	Font tinyFont;
	Font bigFont;
#ifdef VERSION_PAL
	Font font;
#endif
	Font* curFont;
	float viewW;
	float viewH;
	float viewX;
	float viewY;
};

#endif
