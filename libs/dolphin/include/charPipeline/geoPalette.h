#ifndef _CHARPIPELINE_GEOPALETTE_H_
#define _CHARPIPELINE_GEOPALETTE_H_

#include <charPipeline/SKNControl.h>
#include <charPipeline/shader.h>
#include <charPipeline/texPalette.h>
#include <stdarg.h>

typedef struct {
	Ptr data;
	u16 count;
	u8 quantizeInfo;
	u8 components;
} GEOArray;

typedef struct {
	Ptr data;
	u16 count;
	u8 quantizeInfo;
	u8 components;
	f32 ambient;
} GEONormal;

typedef struct {
	Ptr coordinates;
	u16 count;
	u8 quantizeInfo;
	u8 components;
	char *paletteName;
	TEXPalettePtr palette;
} GEOTexture;

typedef struct {
	u8 id;
	u32 value;
	Ptr displayList;
	u32 displayListSize;
} GEODisplayState;

typedef struct {
	Ptr primitiveBank;
	GEODisplayState *states;
	u16 stateCount;
} GEOPrimitive;

typedef struct {
	GEOArray *positions;
	GEOArray *colors;
	GEOTexture *textures;
	GEONormal *normals;
	GEOPrimitive *primitives;
	u8 textureCount;
} GEOLayout;

typedef struct {
	GEOLayout *layout;
	char *name;
} GEODescriptor;

typedef struct {
	u32 version;
	u32 userDataSize;
	Ptr userData;
	u32 descriptorCount;
	GEODescriptor *descriptors;
} GEOPalette;

typedef struct DisplayObject DisplayObject;
typedef void (*DOEffectsShader)(Shader *shader, DisplayObject *object, u32 mode, GXTexObj *texture, u32 colorChannels, Ptr data);

struct DisplayObject {
	GEOArray *positions;
	GEOArray *colors;
	GEOTexture *textures;
	GEONormal *normals;
	GEOPrimitive *primitives;
	u8 textureCount;
	BOOL visible;
	Mtx worldMatrix;
	DOEffectsShader effectsShader;
	Ptr effectsData;
};

void DOGet(DisplayObject **object, GEOPalette *palette, u16 id, char *name);
void DOSetEffectsShader(DisplayObject *object, DOEffectsShader shader, Ptr effectsData);
void DOSetWorldMatrix(DisplayObject *object, Mtx matrix);
void DOVARenderSkin(DisplayObject *object, Mtx view, Mtx *forward, Mtx *inverse, u32 lightCount, va_list lights);
void DOVARender(DisplayObject *object, Mtx view, u32 lightCount, va_list lights);
void DORelease(DisplayObject **object);
void GEOReleasePalette(GEOPalette **palette);
SKNFile *GEOGetPalette(GEOPalette **palette, char *name);

#endif
