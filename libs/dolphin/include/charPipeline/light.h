#ifndef _CHARPIPELINE_LIGHT_H_
#define _CHARPIPELINE_LIGHT_H_

#include <charPipeline/control.h>
#include <dolphin/gx/GXStruct.h>

typedef struct Light {
	GXLightObj object;
	Vec position;
	Vec transformedPosition;
	Vec direction;
	Vec transformedDirection;
	GXColor color;
	Control control;
	MtxPtr parentMatrix;
	struct Light *next;
} Light;

void LITXForm(Light *light, Mtx view);
void LITInitColor(Light *light, GXColor *color);
void LITInitDir(Light *light, f32 x, f32 y, f32 z);
void LITInitPos(Light *light, f32 x, f32 y, f32 z);
void LITAlloc(Light **light);

#endif
