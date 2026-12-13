#ifndef _CHARPIPELINE_SHADER_H_
#define _CHARPIPELINE_SHADER_H_

#include <dolphin/gx.h>
#include <dolphin/mtx.h>

typedef struct {
	GXTexGenSrc source;
	u8 previous;
	GXTexGenType type;
	s32 matrix;
} TexCoordExp;

typedef struct {
	TexCoordExp *expressions;
	u8 count;
	MtxPtr matrices[8];
} TexCoordState;

typedef struct {
	u8 stageData[52];
	u8 textureUsed[8];
	GXTexObj *textures[8];
	u8 rasUsed[4];
	GXChannelID rasChannels[4];
	u8 extra[28];
} ShaderResources;

typedef struct {
	u8 stageData[12];
	ShaderResources *resources;
	TexCoordState *texCoord;
} Shader;

extern u32 Resources[50];
extern GXTexCoordID TCResources[24];
extern u32 MtxIDArray[8];
void SetTCGenState(Shader *shader);
void SHDRBindRasterized(Shader *shader, u32 index, GXChannelID channel);
void SHDRBindTexture(Shader *shader, u32 index, GXTexObj *texture);
void SHDRExecute(Shader *shader);

#endif
