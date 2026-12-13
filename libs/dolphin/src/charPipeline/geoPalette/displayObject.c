#include <charPipeline/geoPalette.h>
#include <charPipeline/light.h>
#include <dolphin/os/OSAlloc.h>

static Mtx *SkinForwardArray;
static Mtx *SkinInverseArray;

void DOSetEffectsShader(DisplayObject *object, Shader *shader, Ptr effectsData)
{
	object->effectsShader = shader;
	object->effectsData = effectsData;
}

#pragma force_active on
static void GetColorFromQuant(const void *data, u8 quantization, u8 *r, u8 *g, u8 *b, u8 *a)
{
	const u16 *packed16 = data;
	const u32 *packed32 = data;

	switch (quantization >> 4) {
	case GX_RGB565:
		*r = (*packed16 >> 8) & 0xF8;
		*g = (*packed16 >> 3) & 0xFC;
		*b = (*packed16 << 3) & 0xF8;
		*a = 0xFF;
		break;
	case GX_RGBA4:
		*r = (*packed16 >> 8) & 0xF0;
		*g = (*packed16 >> 4) & 0xF0;
		*b = *packed16 & 0xF0;
		*a = (*packed16 << 4) & 0xF0;
		break;
	case GX_RGBA8:
		*r = *packed32 >> 24;
		*g = *packed32 >> 16;
		*b = *packed32 >> 8;
		*a = *packed32;
		break;
	case GX_RGB8:
	case GX_RGBX8:
		*r = *packed32 >> 24;
		*g = *packed32 >> 16;
		*b = *packed32 >> 8;
		*a = 0xFF;
		break;
	case GX_RGBA6:
		*r = 0;
		*g = (*packed16 >> 10) & 0xFC;
		*b = (*packed16 >> 4) & 0xFC;
		*a = (*packed16 << 2) & 0xFC;
		break;
	}
}

static GXCompCnt TranslateCmpCount(GXAttr attr, u8 count)
{
	switch (attr) {
	case GX_VA_POS:
		if (count == 2) {
			return GX_POS_XY;
		}
		if (count == 3 || count == 6) {
			return GX_POS_XYZ;
		}
		break;
	case GX_VA_NRM:
		if (count == 3 || count == 6) {
			return GX_NRM_XYZ;
		}
		break;
	case GX_VA_CLR0:
	case GX_VA_CLR1:
		if (count == 3) {
			return GX_CLR_RGB;
		}
		if (count == 4) {
			return GX_CLR_RGBA;
		}
		break;
	case GX_VA_TEX0:
	case GX_VA_TEX1:
	case GX_VA_TEX2:
	case GX_VA_TEX3:
	case GX_VA_TEX4:
	case GX_VA_TEX5:
	case GX_VA_TEX6:
	case GX_VA_TEX7:
		if (count == 1) {
			return GX_TEX_S;
		}
		if (count == 2) {
			return GX_TEX_ST;
		}
		break;
	}
	return 0;
}

static void LoadLights(u8 lightCount, va_list lights, GXColorSrc materialSource, f32 ambient)
{
	GXColor color;
	GXLightID mask = GX_LIGHT_NULL;
	u32 i;

	color.r = color.g = color.b = (u8)(255.0f * ambient);
	color.a = 255;
	GXSetChanAmbColor(GX_COLOR0A0, color);
	ambient = 1.0f - ambient;
	for (i = 0; i < lightCount; ++i) {
		Light *light = va_arg(lights, Light *);
		GXLightID id;

		color.r = (u8)(light->color.r * ambient);
		color.g = (u8)(light->color.g * ambient);
		color.b = (u8)(light->color.b * ambient);
		GXInitLightColor(&light->object, color);
		GXInitLightPos(&light->object, light->transformedPosition.x, light->transformedPosition.y, light->transformedPosition.z);
		GXInitLightDir(&light->object, light->transformedDirection.x, light->transformedDirection.y, light->transformedDirection.z);
		id = 1 << i;
		GXLoadLightObjImm(&light->object, id);
		mask |= id;
	}
	GXSetChanCtrl(GX_COLOR0A0, GX_TRUE, GX_SRC_REG, materialSource, mask, GX_DF_CLAMP, GX_AF_SPOT);
}
#pragma force_active reset

void DOSetWorldMatrix(DisplayObject *object, Mtx matrix)
{
	MTXCopy(matrix, object->worldMatrix);
}

void DOVARenderSkin(DisplayObject *object, Mtx view, Mtx *forward, Mtx *inverse, u32 lightCount, va_list lights)
{
	SkinForwardArray = forward;
	SkinInverseArray = inverse;
	DOVARender(object, view, lightCount, lights);
	SkinForwardArray = NULL;
	SkinInverseArray = NULL;
}

void DORelease(DisplayObject **object)
{
	if ((*object)->positions != NULL) {
		OSFree((*object)->positions);
	}
	if ((*object)->colors != NULL) {
		OSFree((*object)->colors);
	}
	if ((*object)->textures != NULL) {
		OSFree((*object)->textures);
	}
	if ((*object)->normals != NULL) {
		OSFree((*object)->normals);
	}
	if ((*object)->primitives != NULL) {
		OSFree((*object)->primitives);
	}
	OSFree(*object);
	*object = NULL;
}
