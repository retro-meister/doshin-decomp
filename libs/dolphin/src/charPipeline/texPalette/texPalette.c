#include <charPipeline/file.h>
#include <charPipeline/fileCache.h>
#include <charPipeline/texPalette.h>
#include <dolphin/gx/GXTexture.h>
#include <dolphin/os/OSAlloc.h>

void TEXGetGXTexObjFromPalette(TEXPalettePtr pal, GXTexObj *to, u32 id)
{
	TEXDescriptorPtr desc = &pal->descriptorArray[id];
	TEXHeaderPtr header = desc->textureHeader;

	GXInitTexObj(to, desc->textureHeader->data, desc->textureHeader->width,
	             desc->textureHeader->height, desc->textureHeader->format,
	             desc->textureHeader->wrapS, desc->textureHeader->wrapT,
	             header->minLOD == header->maxLOD ? GX_FALSE : GX_TRUE);
	GXInitTexObjLOD(to, desc->textureHeader->minFilter, desc->textureHeader->magFilter,
	                desc->textureHeader->minLOD, desc->textureHeader->maxLOD,
	                desc->textureHeader->LODBias, GX_FALSE, desc->textureHeader->edgeLODEnable, GX_ANISO_1);
}

void TEXReleasePalette(TEXPalettePtr *pal)
{
	if (DOCacheInitialized) {
		DSReleaseCacheObj(&DODisplayCache, (Ptr)*pal);
	} else {
		OSFree(*pal);
		*pal = NULL;
	}
}

static void TexFreeFunc(Ptr *data)
{
	OSFree(*data);
}

TEXDescriptorPtr TEXGet(TEXPalettePtr pal, u32 id)
{
	return &pal->descriptorArray[id];
}

static void UnpackTexPalette(TEXPalettePtr pal)
{
	u16 i;

	if (pal->versionNumber != 0x20AF30) {
		_error("invalid version number for texture palette");
	}
	pal->descriptorArray = (TEXDescriptorPtr)((u32)pal->descriptorArray + (u32)pal);
	for (i = 0; i < pal->numDescriptors; ++i) {
		if (pal->descriptorArray[i].textureHeader != NULL) {
			pal->descriptorArray[i].textureHeader = (TEXHeaderPtr)((Ptr)pal + (u32)pal->descriptorArray[i].textureHeader);
			if (!pal->descriptorArray[i].textureHeader->unpacked) {
				pal->descriptorArray[i].textureHeader->data = (Ptr)pal + (u32)pal->descriptorArray[i].textureHeader->data;
				pal->descriptorArray[i].textureHeader->unpacked = 1;
			}
		}
		if (pal->descriptorArray[i].CLUTHeader != NULL) {
			pal->descriptorArray[i].CLUTHeader = (CLUTHeaderPtr)((Ptr)pal + (u32)pal->descriptorArray[i].CLUTHeader);
			if (!pal->descriptorArray[i].CLUTHeader->unpacked) {
				pal->descriptorArray[i].CLUTHeader->data = (Ptr)pal + (u32)pal->descriptorArray[i].CLUTHeader->data;
				pal->descriptorArray[i].CLUTHeader->unpacked = 1;
			}
		}
	}
}

void TEXGetPaletteRAM(TEXPalettePtr *pal, TEXPalettePtr data)
{
	*pal = data;
	UnpackTexPalette(*pal);
}

void TEXGetPalette(TEXPalettePtr *pal, char *name)
{
	void (*freeFunc)(Ptr *) = TexFreeFunc;

	if (DOCacheInitialized) {
		*pal = (TEXPalettePtr)DSGetCacheObj(&DODisplayCache, name);
	}
	if (*pal == NULL) {
		*pal = (TEXPalettePtr)_readFile(name);
		UnpackTexPalette(*pal);
		if (DOCacheInitialized) {
			DSAddCacheNode(&DODisplayCache, name, (Ptr)*pal, freeFunc);
			DSGetCacheObj(&DODisplayCache, name);
		}
	}
}
