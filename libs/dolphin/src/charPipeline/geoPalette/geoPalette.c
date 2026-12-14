#include <charPipeline/file.h>
#ifdef TARGET_PC
#include "disc.h"
#endif
#include <charPipeline/fileCache.h>
#include <charPipeline/geoPalette.h>
#include <charPipeline/structures/dolphinString.h>
#include <dolphin/dvd.h>
#include <dolphin/os.h>
#include <string.h>

static void InitDisplayObjWithLayout(DisplayObject *object, GEOLayout *layout)
{
	u8 i;

	if (layout->positions != NULL) {
		object->positions = OSAlloc(sizeof(*object->positions));
		*object->positions = *layout->positions;
	} else {
		object->positions = NULL;
	}
	if (layout->colors != NULL) {
		object->colors = OSAlloc(sizeof(*object->colors));
		*object->colors = *layout->colors;
	} else {
		object->colors = NULL;
	}
	if (layout->textures != NULL && layout->textureCount != 0) {
		object->textures = OSAlloc(layout->textureCount * sizeof(*object->textures));
		object->textureCount = layout->textureCount;
		for (i = 0; i < layout->textureCount; ++i) {
			object->textures[i] = layout->textures[i];
		}
	} else {
		object->textures = NULL;
		object->textureCount = 0;
	}
	if (layout->normals != NULL) {
		object->normals = OSAlloc(sizeof(*object->normals));
		*object->normals = *layout->normals;
	} else {
		object->normals = NULL;
	}
	if (layout->primitives != NULL) {
		object->primitives = OSAlloc(sizeof(*object->primitives));
		*object->primitives = *layout->primitives;
	} else {
		object->primitives = NULL;
	}
	object->visible = TRUE;
	MTXIdentity(object->worldMatrix);
	object->effectsShader = NULL;
	object->effectsData = NULL;
}

static void GeoPaletteFree(Ptr *data)
{
#ifdef TARGET_PC
	GEOPalette *palette = (GEOPalette *)*data;
	for (u32 i = 0; i < palette->descriptorCount; ++i) {
		GEOLayout *layout = palette->descriptors[i].layout;
		for (u8 j = 0; j < layout->textureCount; ++j) {
			if (layout->textures[j].palette) {
				TEXReleasePalette(&layout->textures[j].palette);
			}
		}
	}
#endif
	OSFree(*data);
	*data = NULL;
}

void DOGet(DisplayObject **object, GEOPalette *palette, u16 id, char *name)
{
	GEOLayout *layout;
	u32 i;

	if (name != NULL) {
		for (i = 0; i < palette->descriptorCount; ++i) {
			if (Strcmp(palette->descriptors[i].name, name) == 0) {
				layout = palette->descriptors[i].layout;
				*object = OSAlloc(sizeof(**object));
				InitDisplayObjWithLayout(*object, layout);
				return;
			}
		}
	} else {
		layout = palette->descriptors[id].layout;
	}
	*object = OSAlloc(sizeof(**object));
	InitDisplayObjWithLayout(*object, layout);
}

#ifndef TARGET_PC
static void SKNFreeFile(Ptr *data)
{
	OSFree(data);
}

static SKNFile *SKNLoadFile(char *name, Ptr vertices)
{
	SKNFile *file;
	u32 i;

	if (DVDConvertPathToEntrynum(name) == -1) {
		return NULL;
	}
	file = (SKNFile *)_readFile(name);
	if (file->singles != NULL) {
		file->singles = (SKN1List *)((u32)file->singles + (u32)file);
	}
	if (file->doubles != NULL) {
		file->doubles = (SKN2List *)((u32)file->doubles + (u32)file);
	}
	if (file->accumulates != NULL) {
		file->accumulates = (SKNAccList *)((u32)file->accumulates + (u32)file);
	}
	if (file->clearSize != 0) {
		file->clearBase = (Ptr)((u32)file->clearBase + (u32)vertices);
	}
	if (file->flushIndices != NULL) {
		file->flushIndices = (u16 *)((u32)file->flushIndices + (u32)file);
	}
	for (i = 0; i < file->singleCount; ++i) {
		SKN1List *entry = &file->singles[i];

		entry->source = (Ptr)((u32)entry->source + (u32)file);
		entry->destination = (Ptr)((u32)entry->destination + (u32)vertices);
	}
	for (i = 0; i < file->doubleCount; ++i) {
		SKN2List *entry = &file->doubles[i];

		entry->source = (Ptr)((u32)entry->source + (u32)file);
		entry->weights = (u8 *)((u32)entry->weights + (u32)file);
		entry->destination = (Ptr)((u32)entry->destination + (u32)vertices);
	}
	for (i = 0; i < file->accumulateCount; ++i) {
		SKNAccList *entry = &file->accumulates[i];

		entry->source = (Ptr)((u32)entry->source + (u32)file);
		entry->weights = (u8 *)((u32)entry->weights + (u32)file);
		entry->indices = (u16 *)((u32)entry->indices + (u32)file);
		entry->destination = (Ptr)((u32)entry->destination + (u32)vertices);
	}
	SKNInit();
	return file;
}

static Ptr LoadGeoPalette(GEOPalette **palette, char *name)
{
	GEOPalette *loaded;
	u16 i;
	u16 j;
	Ptr vertices = NULL;

	loaded = (GEOPalette *)_readFile(name);
	if (loaded->version != 0xB749E0) {
		OSReport("LoadGeoPalette: Incompatible version number %d for %s, since\n", loaded->version, name);
		OSReport("                the library version number is %d.\n", 0xB749E0);
		_error("");
	}
	if (loaded->userDataSize != 0 && loaded->userData != NULL) {
		loaded->userData = (Ptr)((u32)loaded->userData + (u32)loaded);
	}
	loaded->descriptors = (GEODescriptor *)((u32)loaded->descriptors + (u32)loaded);
	for (i = 0; i < loaded->descriptorCount; ++i) {
		GEOLayout *layout;

		loaded->descriptors[i].layout = (GEOLayout *)((u32)loaded + (u32)loaded->descriptors[i].layout);
		loaded->descriptors[i].name = (Ptr)((u32)loaded + (u32)loaded->descriptors[i].name);
		layout = loaded->descriptors[i].layout;
		if (layout->positions != NULL) {
			layout->positions = (GEOArray *)((u32)layout->positions + (u32)layout);
			if (layout->positions->data != NULL) {
				layout->positions->data = (Ptr)((u32)layout->positions->data + (u32)layout);
			}
			if (layout->positions->components == 6) {
				vertices = layout->positions->data;
			}
		}
		if (layout->colors != NULL) {
			layout->colors = (GEOArray *)((u32)layout->colors + (u32)layout);
			if (layout->colors->data != NULL) {
				layout->colors->data = (Ptr)((u32)layout->colors->data + (u32)layout);
			}
		}
		if (layout->textures != NULL) {
			layout->textures = (GEOTexture *)((u32)layout->textures + (u32)layout);
			for (j = 0; j < layout->textureCount; ++j) {
				if (layout->textures[j].coordinates != NULL) {
					layout->textures[j].coordinates = (Ptr)((u32)layout + (u32)layout->textures[j].coordinates);
				}
				if (layout->textures[j].paletteName != NULL) {
					layout->textures[j].paletteName = (Ptr)((u32)layout + (u32)layout->textures[j].paletteName);
					TEXGetPalette(&layout->textures[j].palette, layout->textures[j].paletteName);
				}
			}
		}
		if (layout->normals != NULL) {
			layout->normals = (GEONormal *)((u32)layout->normals + (u32)layout);
			if (layout->normals->data != NULL) {
				layout->normals->data = (Ptr)((u32)layout->normals->data + (u32)layout);
			}
		}
		if (layout->primitives != NULL) {
			layout->primitives = (GEOPrimitive *)((u32)layout->primitives + (u32)layout);
			if (layout->primitives->primitiveBank != NULL) {
				layout->primitives->primitiveBank = (Ptr)((u32)layout->primitives->primitiveBank + (u32)layout);
			}
			if (layout->primitives->states != NULL) {
				layout->primitives->states = (GEODisplayState *)((u32)layout->primitives->states + (u32)layout);
			}
			for (j = 0; j < layout->primitives->stateCount; ++j) {
				if (layout->primitives->states[j].displayList != NULL) {
					layout->primitives->states[j].displayList = (Ptr)((u32)layout + (u32)layout->primitives->states[j].displayList);
				}
			}
		}
	}
	*palette = loaded;
	return vertices;
}

#endif

void GEOReleasePalette(GEOPalette **palette)
{
	f32 pad[4];

	if (DOCacheInitialized) {
		DSReleaseCacheObj(&DODisplayCache, (Ptr)*palette);
	} else {
#ifdef TARGET_PC
		Ptr data = (Ptr)*palette;
		GeoPaletteFree(&data);
		*palette = NULL;
#else
		OSFree(*palette);
		*palette = NULL;
#endif
	}
}

SKNFile *GEOGetPalette(GEOPalette **palette, char *name)
{
#ifdef TARGET_PC
	if (DOCacheInitialized) {
		*palette = (GEOPalette *)DSGetCacheObj(&DODisplayCache, name);
	}
	if (*palette == NULL) {
		*palette = PCDecodeGeometry(PCReadFile(name));
		for (u32 i = 0; i < (*palette)->descriptorCount; ++i) {
			GEOLayout *layout = (*palette)->descriptors[i].layout;
			for (u8 j = 0; j < layout->textureCount; ++j) {
				GEOTexture *tex = &layout->textures[j];
				if (tex->paletteName) {
					TEXGetPalette(&tex->palette, tex->paletteName);
				}
			}
		}
		if (DOCacheInitialized) {
			DSAddCacheNode(&DODisplayCache, name, (Ptr)*palette, GeoPaletteFree);
			DSGetCacheObj(&DODisplayCache, name);
		}
	}
	return NULL;
#else
	char *extension;
	SKNFile *skin = NULL;
	Ptr vertices;
	char *skinName;

	skinName = OSAlloc(strlen(name) + 4);
	strcpy(skinName, name);
	extension = strrchr(skinName, '.');
	if (extension != NULL) {
		extension[1] = 's';
		extension[2] = 'k';
		extension[3] = 'n';
	}
	if (DOCacheInitialized) {
		*palette = (GEOPalette *)DSGetCacheObj(&DODisplayCache, name);
		skin = (SKNFile *)DSGetCacheObj(&DODisplayCache, skinName);
	}
	if (*palette == NULL) {
		vertices = LoadGeoPalette(palette, name);
		if (DOCacheInitialized) {
			DSAddCacheNode(&DODisplayCache, name, (Ptr)*palette, GeoPaletteFree);
			DSGetCacheObj(&DODisplayCache, name);
		}
	}
	if (skin == NULL && extension != NULL) {
		skin = SKNLoadFile(skinName, vertices);
		if (skin != NULL && DOCacheInitialized) {
			DSAddCacheNode(&DODisplayCache, skinName, (Ptr)skin, SKNFreeFile);
			DSGetCacheObj(&DODisplayCache, skinName);
		}
	}
	OSFree(skinName);
	return skin;
#endif
}
