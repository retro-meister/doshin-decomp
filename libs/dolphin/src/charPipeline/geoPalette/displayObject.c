#include <charPipeline/geoPalette.h>
#include <charPipeline/light.h>
#include <charPipeline/normalTable.h>
#include <dolphin/os/OSAlloc.h>

static struct {
	u32 wrapS;
	u32 wrapT;
	u32 mipmap;
	u32 minFilter;
	u32 magFilter;
	u32 minLOD;
	u32 maxLOD;
	u32 bias;
	u32 biasClamp;
	u32 edgeLOD;
	u32 anisotropy;
} TextureStateOverrides = {
	-1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1,
};
static GXTexObj DOTexObj[1];
static GXTlutObj DOTlut[1];
static Mtx *SkinForwardArray;
static Mtx *SkinInverseArray;
static u32 LastShader;
static u8 ShaderSet;
static u32 ColorChanUsed;
static GXTexObj *CurrentTexObj;
static f32 OverrideMaxLOD;
static f32 OverrideMinLOD;
static f32 OverrideLODBias;

void DOSetEffectsShader(DisplayObject *object, DOEffectsShader shader, Ptr effectsData)
{
	object->effectsShader = shader;
	object->effectsData = effectsData;
}

static void SetDispObjShader(DisplayObject *object, u32 mode)
{
	Shader *shader;

	if (object->effectsShader == NULL && (mode <= 1 || (mode - 3 <= 1))) {
		switch (mode) {
		case 0:
			GXSetTevOrder(GX_TEVSTAGE0, GX_TEXCOORD0, GX_TEXMAP0, GX_COLOR0A0);
			GXSetTevOp(GX_TEVSTAGE0, GX_MODULATE);
			GXLoadTexObj(DOTexObj, GX_TEXMAP0);
			GXSetNumTexGens(1);
			GXSetNumTevStages(1);
			break;
		case 1:
			GXSetTevOrder(GX_TEVSTAGE0, GX_TEXCOORD0, GX_TEXMAP0, GX_COLOR0A0);
			GXSetTevOp(GX_TEVSTAGE0, GX_DECAL);
			GXLoadTexObj(DOTexObj, GX_TEXMAP0);
			GXSetNumTexGens(1);
			GXSetNumTevStages(1);
			break;
		case 2:
			break;
		case 3:
			GXSetTevOrder(GX_TEVSTAGE0, GX_TEXCOORD0, GX_TEXMAP0, GX_COLOR0A0);
			GXSetTevOp(GX_TEVSTAGE0, GX_REPLACE);
			GXLoadTexObj(DOTexObj, GX_TEXMAP0);
			GXSetNumTexGens(1);
			GXSetNumTevStages(1);
			break;
		case 4:
			GXSetTevOrder(GX_TEVSTAGE0, GX_TEXCOORD_NULL, GX_TEXMAP_NULL, GX_COLOR0A0);
			GXSetTevOp(GX_TEVSTAGE0, GX_PASSCLR);
			GXSetNumTexGens(0);
			GXSetNumTevStages(1);
			break;
		}
	} else {
		switch (mode) {
		case 0:
		case 1:
			SHDRBindTexture(SHDRModulateShader, 0, DOTexObj);
			SHDRBindRasterized(SHDRModulateShader, 0, GX_COLOR0A0);
			CurrentTexObj = DOTexObj;
			shader = SHDRModulateShader;
			break;
		case 3:
			SHDRBindTexture(SHDRReplaceShader, 0, DOTexObj);
			CurrentTexObj = DOTexObj;
			shader = SHDRReplaceShader;
			break;
		case 4:
			SHDRBindRasterized(SHDRPassThruShader, 0, GX_COLOR0A0);
			CurrentTexObj = NULL;
			shader = SHDRPassThruShader;
			break;
		}

		if (object->effectsShader != NULL) {
			object->effectsShader(shader, object, mode, CurrentTexObj, ColorChanUsed, object->effectsData);
		} else {
			SHDRExecute(shader);
		}
	}
	LastShader = mode;
	ShaderSet = 1;
}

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
		*r = (*packed16 & (0x3F << 18)) >> 16;
		*g = (*packed16 & (0x3F << 12)) >> 10;
		*b = (*packed16 & (0x3F << 6)) >> 4;
		*a = (*packed16 & 0x3F) << 2;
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

static void LoadLights(u32 lightCount, va_list lights, GXColorSrc materialSource, f32 ambient)
{
	Light *light;
	GXLightID id;
	GXLightID mask;
	GXColor color;
	u32 i;

	mask = GX_LIGHT_NULL;
	color.r = color.g = color.b = (u8)(255.0f * ambient);
	color.a = 255;
	GXSetChanAmbColor(GX_COLOR0A0, color);
	ambient = 1.0f - ambient;
	for (i = 0; i < (lightCount & 0xFF); ++i) {
		light = va_arg(lights, Light *);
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

static void TranslateVCD(u32 bits)
{
	GXAttrType type;
	u32 i;
	u32 shift;
	GXAttr attr;
	GXVtxDescList descriptors[27];

	GXGetVtxDescv(descriptors);

	for (i = 0; i < 27; ++i) {
		if (descriptors[i].attr == GX_VA_NULL) {
			if (i) {
				return;
			} else {
				break;
			}
		}
#ifdef TARGET_PC
		if (descriptors[i].attr != GX_VA_PNMTXIDX &&
		    (descriptors[i].attr < GX_VA_POS || descriptors[i].attr > GX_VA_TEX7)) {
			if (descriptors[i].type != GX_NONE) {
				break;
			}
			continue;
		}
#endif
		if (descriptors[i].attr == 0) {
			shift = 0;
		} else {
			shift = (descriptors[i].attr - 8) * 2;
		}
		if (descriptors[i].type != ((bits >> shift) & 3)) {
			break;
		}
	}
	GXClearVtxDesc();
	i = 0;
	type = bits & 3;
	if (type != 0) {
		descriptors[i].attr = 0;
		descriptors[i].type = type;
		++i;
	}
	attr = GX_VA_POS;
	shift = 2;
	while (attr <= GX_VA_TEX7) {
		type = (bits >> shift) & 3;
		if (type) {
			descriptors[i].attr = attr;
			descriptors[i].type = type;
			++i;
		}
		++attr;
		shift += 2;
	}
	descriptors[i].attr = GX_VA_NULL;
	GXSetVtxDescv(descriptors);
}

void DOSetWorldMatrix(DisplayObject *object, Mtx matrix)
{
	MTXCopy(matrix, object->worldMatrix);
}

static void SetState(GEODisplayState *state, DisplayObject *object, Mtx view)
{
	switch (state->id) {
	case 1: {
		TEXDescriptorPtr descriptor;
		TEXHeaderPtr texture;
		CLUTHeaderPtr clut;
		GXTexWrapMode wrapS;
		GXTexWrapMode wrapT;
		GXTexFilter minFilter;
		GXTexFilter magFilter;
		GXBool mipmap;
		f32 minLOD;
		f32 maxLOD;
		f32 bias;
		GXBool biasClamp;
		GXBool edgeLOD;
		GXAnisotropy anisotropy;
		u32 wrapSOverride;
		u32 wrapTOverride;
		u32 minFilterOverride;
		u32 magFilterOverride;
		u32 mipmapOverride;
		u32 minLODOverride;
		u32 maxLODOverride;
		u32 biasOverride;
		u32 biasClampOverride;
		u32 edgeLODOverride;
		u32 anisotropyOverride;
		u32 map;

		map = (state->value >> 13) & 7;
		descriptor = TEXGet(object->textures[map].palette, state->value & 0x1FFF);

		wrapSOverride = TextureStateOverrides.wrapS;
		if (wrapSOverride != 0xFFFFFFFFu) {
			wrapS = wrapSOverride;
		} else {
			s32 mode = (state->value >> 16) & 15;

			wrapS = mode;
			switch (mode) {
			case 0: wrapS = GX_CLAMP; break;
			case 1: wrapS = GX_REPEAT; break;
			case 2: wrapS = GX_MIRROR; break;
			}
		}

		wrapTOverride = TextureStateOverrides.wrapT;
		if (wrapTOverride != 0xFFFFFFFFu) {
			wrapT = wrapTOverride;
		} else {
			s32 mode = (state->value >> 20) & 15;

			wrapT = mode;
			switch (mode) {
			case 0: wrapT = GX_CLAMP; break;
			case 1: wrapT = GX_REPEAT; break;
			case 2: wrapT = GX_MIRROR; break;
			}
		}

		minFilterOverride = TextureStateOverrides.minFilter;
		if (minFilterOverride != 0xFFFFFFFFu) {
			minFilter = minFilterOverride;
		} else {
			s32 mode = (state->value >> 24) & 15;

			minFilter = mode;
			switch (mode) {
			case 0: minFilter = GX_NEAR; break;
			case 1: minFilter = GX_LINEAR; break;
			case 2: minFilter = GX_NEAR_MIP_NEAR; break;
			case 3: minFilter = GX_LIN_MIP_NEAR; break;
			case 4: minFilter = GX_NEAR_MIP_LIN; break;
			case 5: minFilter = GX_LIN_MIP_LIN; break;
			}
		}

		magFilterOverride = TextureStateOverrides.magFilter;
		if (magFilterOverride != 0xFFFFFFFFu) {
			magFilter = magFilterOverride;
		} else {
			s32 mode = state->value >> 28;

			magFilter = mode;
			switch (mode) {
			case 0: magFilter = GX_NEAR; break;
			case 1: magFilter = GX_LINEAR; break;
			case 2: magFilter = GX_NEAR_MIP_NEAR; break;
			case 3: magFilter = GX_LIN_MIP_NEAR; break;
			case 4: magFilter = GX_NEAR_MIP_LIN; break;
			case 5: magFilter = GX_LIN_MIP_LIN; break;
			}
		}

		mipmapOverride = TextureStateOverrides.mipmap;
		if (mipmapOverride != 0xFFFFFFFFu) {
			mipmap = mipmapOverride;
		} else {
			if (descriptor->textureHeader->minLOD == descriptor->textureHeader->maxLOD) {
				mipmap = GX_FALSE;
			} else {
				mipmap = GX_TRUE;
			}
		}

		minLODOverride = TextureStateOverrides.minLOD;
		if (minLODOverride != 0xFFFFFFFFu) {
			minLOD = OverrideMinLOD;
		} else {
			minLOD = descriptor->textureHeader->minLOD;
		}

		maxLODOverride = TextureStateOverrides.maxLOD;
		if (maxLODOverride != 0xFFFFFFFFu) {
			maxLOD = OverrideMaxLOD;
		} else {
			maxLOD = descriptor->textureHeader->maxLOD;
		}

		biasOverride = TextureStateOverrides.bias;
		if (biasOverride != 0xFFFFFFFFu) {
			bias = OverrideLODBias;
		} else {
			bias = descriptor->textureHeader->LODBias;
		}

		biasClampOverride = TextureStateOverrides.biasClamp;
		if (biasClampOverride != 0xFFFFFFFFu) {
			biasClamp = biasOverride;
		} else {
			biasClamp = GX_FALSE;
		}

		edgeLODOverride = TextureStateOverrides.edgeLOD;
		if (edgeLODOverride != 0xFFFFFFFFu) {
			edgeLOD = edgeLODOverride;
		} else {
			edgeLOD = descriptor->textureHeader->edgeLODEnable;
		}

		anisotropyOverride = TextureStateOverrides.anisotropy;
		if (anisotropyOverride != 0xFFFFFFFFu) {
			anisotropy = anisotropyOverride;
		} else {
			anisotropy = GX_ANISO_1;
		}

		if (descriptor->CLUTHeader != NULL) {
			texture = descriptor->textureHeader;
			GXInitTexObjCI(&DOTexObj[map], texture->data, texture->width, texture->height, texture->format,
			               wrapS, wrapT, mipmap, 0);
			clut = descriptor->CLUTHeader;
			GXInitTlutObj(&DOTlut[map], clut->data, clut->format, clut->numEntries);
			GXLoadTlut(&DOTlut[map], 0);
		} else {
			texture = descriptor->textureHeader;
			GXInitTexObj(&DOTexObj[map], texture->data, texture->width, texture->height, texture->format,
			             wrapS, wrapT, mipmap);
		}
		GXInitTexObjLOD(&DOTexObj[map], minFilter, magFilter, minLOD, maxLOD, bias, biasClamp, edgeLOD, anisotropy);
		ShaderSet = 0;
		break;
	}
	case 3:
		TranslateVCD(state->value);
		break;
	case 4:
		SetDispObjShader(object, state->value);
		break;
	case 5: {
		Mtx matrix;
		u32 slot = (state->value & 0xFFFF) * 3;

		MTXConcat(view, SkinForwardArray[state->value >> 16], matrix);
		GXLoadPosMtxImm(matrix, slot);
		if (object->normals != NULL) {
			MTXConcat(view, SkinInverseArray[state->value >> 16], matrix);
			GXLoadNrmMtxImm(matrix, slot);
		}
		break;
	}
	}
}

void DOVARenderSkin(DisplayObject *object, Mtx view, Mtx *forward, Mtx *inverse, u32 lightCount, va_list lights)
{
	SkinForwardArray = forward;
	SkinInverseArray = inverse;
	DOVARender(object, view, lightCount, lights);
	SkinForwardArray = NULL;
	SkinInverseArray = NULL;
}

static inline u8 ComponentSize(u8 type)
{
	switch (type) {
	case GX_U8:
	case GX_S8:
		return 1;
	case GX_U16:
	case GX_S16:
		return 2;
	case GX_F32:
		return 4;
	default:
		return 0;
	}
}

static inline u16 PackedColorSize(u8 quantization)
{
	u8 type = quantization >> 4;

	switch (type) {
	case GX_RGB565:
	case GX_RGBA4:
		return 2;
	case GX_RGB8:
	case GX_RGBA6:
		return 3;
	case GX_RGBX8:
	case GX_RGBA8:
		return 4;
	default:
		return 0;
	}
}

static inline GXColor ReadMaterialColor(const GXColor *color)
{
	return *color;
}

#ifdef TARGET_PC
static void SetArray(GXAttr attr, const void *data, u32 count, u8 stride, bool le)
{
	GXSetArray(attr, data, count * stride, stride, le);
}

#endif
void DOVARender(DisplayObject *object, Mtx view, u32 lightCount, va_list lights)
{
	u32 i;
	GEODisplayState *state;
	GXColor material;
	GXColorSrc materialSource;
	Mtx matrix, inverse;
	GEOArray *array;

	materialSource = GX_SRC_VTX;
	if (!object->visible) {
		return;
	}
	if (SkinForwardArray == NULL) {
		MTXConcat(view, object->worldMatrix, matrix);
		GXLoadPosMtxImm(matrix, GX_PNMTX0);
		GXSetCurrentMtx(GX_PNMTX0);
	}

	array = object->positions;
#ifdef TARGET_PC
	SetArray(GX_VA_POS, array->data, array->count, ComponentSize(array->quantizeInfo >> 4) * array->components, false);
#else
	GXSetArray(GX_VA_POS, array->data, ComponentSize(array->quantizeInfo >> 4) * array->components);
#endif
	GXSetVtxAttrFmt(GX_VTXFMT0, GX_VA_POS, TranslateCmpCount(GX_VA_POS, object->positions->components),
	                object->positions->quantizeInfo >> 4, object->positions->quantizeInfo & 15);

	if (object->colors != NULL) {
		if (object->colors->count == 1) {
			materialSource = GX_SRC_REG;
			GetColorFromQuant(object->colors->data, object->colors->quantizeInfo, &material.r, &material.g, &material.b, &material.a);
			GXSetChanMatColor(GX_COLOR0A0, ReadMaterialColor(&material));
		} else {
#ifdef TARGET_PC
			SetArray(GX_VA_CLR0, object->colors->data, object->colors->count, PackedColorSize(object->colors->quantizeInfo), false);
#else
			GXSetArray(GX_VA_CLR0, object->colors->data, PackedColorSize(object->colors->quantizeInfo));
#endif
			GXSetVtxAttrFmt(GX_VTXFMT0, GX_VA_CLR0, TranslateCmpCount(GX_VA_CLR0, object->colors->components),
			                object->colors->quantizeInfo >> 4, 0);
		}
		GXSetNumChans(1);
		ColorChanUsed = 1;
	} else {
		GXSetNumChans(0);
		ColorChanUsed = 0;
	}

	if (object->textures != NULL) {
		for (i = 0; i < object->textureCount; ++i) {
			GEOTexture *texture = &object->textures[i];

#ifdef TARGET_PC
			SetArray(GX_VA_TEX0 + i, texture->coordinates, texture->count, ComponentSize(texture->quantizeInfo >> 4) * texture->components, false);
#else
			GXSetArray(GX_VA_TEX0 + i, texture->coordinates, ComponentSize(texture->quantizeInfo >> 4) * texture->components);
#endif
			GXSetVtxAttrFmt(GX_VTXFMT0, GX_VA_TEX0 + i, TranslateCmpCount(GX_VA_TEX0 + i, object->textures[i].components),
			                object->textures[i].quantizeInfo >> 4, object->textures[i].quantizeInfo & 15);
			GXSetTexCoordGen2(i, GX_TG_MTX2x4, GX_TG_TEX0 + i, GX_IDENTITY, GX_FALSE, GX_PTIDENTITY);
		}
	}

	if (object->normals != NULL && object->colors != NULL && (u8)lightCount != 0) {
		GEONormal *normals = object->normals;
		Ptr data;

		if ((data = normals->data) != NULL) {
#ifdef TARGET_PC
			SetArray(GX_VA_NRM, data, normals->count, ComponentSize(normals->quantizeInfo >> 4) * normals->components, false);
#else
			GXSetArray(GX_VA_NRM, data, ComponentSize(normals->quantizeInfo >> 4) * normals->components);
#endif
			GXSetVtxAttrFmt(GX_VTXFMT0, GX_VA_NRM, TranslateCmpCount(GX_VA_NRM, object->normals->components),
			                object->normals->quantizeInfo >> 4, object->normals->quantizeInfo & 15);
		} else {
#ifdef TARGET_PC
			SetArray(GX_VA_NRM, normalTable, 252, ComponentSize(normalTableQuantizeInfo >> 4) * normalTableNumComponents, true);
#else
			GXSetArray(GX_VA_NRM, normalTable, ComponentSize(normalTableQuantizeInfo >> 4) * normalTableNumComponents);
#endif
			GXSetVtxAttrFmt(GX_VTXFMT0, GX_VA_NRM, TranslateCmpCount(GX_VA_NRM, normalTableNumComponents),
	                normalTableQuantizeInfo >> 4, normalTableQuantizeInfo & 15);
		}
		if (SkinForwardArray == NULL) {
			MTXInverse(matrix, inverse);
			MTXTranspose(inverse, matrix);
			GXLoadNrmMtxImm(matrix, GX_PNMTX0);
		}
		LoadLights(lightCount, lights, materialSource, 0.01f * object->normals->ambient);
	} else {
		GXSetChanCtrl(GX_COLOR0A0, GX_FALSE, GX_SRC_REG, materialSource, GX_LIGHT_NULL, GX_DF_NONE, GX_AF_NONE);
	}

	state = object->primitives->states;
	for (i = 0; i < object->primitives->stateCount; ++i) {
		SetState(&state[i], object, view);
		if (state[i].displayList != NULL) {
			if (!ShaderSet) {
				SetDispObjShader(object, LastShader);
			}
			GXCallDisplayList(state[i].displayList, state[i].displayListSize);
		}
	}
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
