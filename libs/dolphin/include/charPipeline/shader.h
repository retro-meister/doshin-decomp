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
	u8 matrixUsed[8];
} TexCoordState;

typedef struct {
	s32 args[4];
	GXTevOp op;
	GXTevBias bias;
	GXTevScale scale;
	GXBool clamp;
	s32 reserved;
	s32 output;
	s32 raster;
	u8 texCoord;
	s32 texture;
} ShaderTEVStage;

typedef struct {
	s32 colorRegisters[4];
	s32 alphaRegisters[4];
	u8 constantUsed[4];
	GXColor colors[4];
	u8 textureUsed[8];
	GXTexObj *textures[8];
	u8 rasUsed[4];
	GXChannelID rasChannels[2];
	u8 complexUsed[8];
	struct Shader *complex[8];
} ShaderResources;

typedef struct Shader {
	ShaderTEVStage *colorStages;
	ShaderTEVStage *alphaStages;
	u8 stageCount;
	ShaderResources *resources;
	TexCoordState *texCoord;
} Shader;

extern Shader *SHDRPassThruShader;
extern Shader *SHDRReplaceShader;
extern Shader *SHDRModulateShader;
extern u32 Resources[50];
extern GXTexCoordID TCResources[24];
extern u32 MtxIDArray[8];
void SetTCGenState(Shader *shader);
void CheckShaderBindings(Shader *shader);
void CombineTEVStages(Shader *shader);
void SetTEV(Shader *shader);
void SHDRBindRasterized(Shader *shader, u32 index, GXChannelID channel);
void SHDRBindTexture(Shader *shader, u32 index, GXTexObj *texture);
void SHDRExecute(Shader *shader);

#endif
