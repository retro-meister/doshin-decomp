#ifndef _CHARPIPELINE_SHADER_H_
#define _CHARPIPELINE_SHADER_H_

#include <dolphin/gx.h>
#include <dolphin/mtx.h>

enum SHADER_COLOR_TYPE {
    SHADER_CPREV = 0,
    SHADER_C0 = 1,
    SHADER_C1 = 2,
    SHADER_C2 = 3,
    SHADER_APREV = 4,
    SHADER_A0 = 5,
    SHADER_A1 = 6,
    SHADER_A2 = 7,
    SHADER_TEXC = 8,
    SHADER_TEXA = 9,
    SHADER_RASC = 10,
    SHADER_RASA = 11,
    SHADER_TEXRRR = 12,
    SHADER_TEXGGG = 13,
    SHADER_TEXBBB = 14,
    SHADER_HALF = 15,
    SHADER_QUARTER = 16,
    SHADER_COMPLEXINPUT0_RGB = 25,
    SHADER_COMPLEXINPUT1_RGB = 26,
    SHADER_COMPLEXINPUT2_RGB = 27,
    SHADER_COMPLEXINPUT3_RGB = 28,
    SHADER_COMPLEXINPUT4_RGB = 29,
    SHADER_COMPLEXINPUT5_RGB = 30,
    SHADER_COMPLEXINPUT6_RGB = 31,
    SHADER_COMPLEXINPUT7_RGB = 32,
    SHADER_COMPLEXINPUT0_A = 35,
    SHADER_COMPLEXINPUT1_A = 36,
    SHADER_COMPLEXINPUT2_A = 37,
    SHADER_COMPLEXINPUT3_A = 38,
    SHADER_COMPLEXINPUT4_A = 39,
    SHADER_COMPLEXINPUT5_A = 40,
    SHADER_COMPLEXINPUT6_A = 41,
    SHADER_COMPLEXINPUT7_A = 42,
    SHADER_COLORINPUT0_RGB = 50,
    SHADER_COLORINPUT1_RGB = 51,
    SHADER_COLORINPUT2_RGB = 52,
    SHADER_COLORINPUT3_RGB = 53,
    SHADER_COLORINPUT0_A = 60,
    SHADER_COLORINPUT1_A = 61,
    SHADER_COLORINPUT2_A = 62,
    SHADER_COLORINPUT3_A = 63,
    SHADER_NONTRIVIAL = 100,
    SHADER_ONE = 200,
    SHADER_ZERO = 201,
};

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
	enum SHADER_COLOR_TYPE args[4];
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
