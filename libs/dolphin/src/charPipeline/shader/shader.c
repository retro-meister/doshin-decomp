#include <charPipeline/shader.h>
#include <dolphin/os.h>

static ShaderTEVStage ModulateColorTEVStage = {
	{ 201, 8, 10, 201 }, GX_TEV_ADD, GX_TB_ZERO, GX_CS_SCALE_1, GX_TRUE, 0, 0, 0, 0, 0,
};
static ShaderTEVStage ModulateAlphaTEVStage = {
	{ 201, 9, 11, 201 }, GX_TEV_ADD, GX_TB_ZERO, GX_CS_SCALE_1, GX_TRUE, 0, 4, 0, 0, 0,
};
static ShaderResources ModulateResources = {
	{ 4, 4, 4, 4 }, { 4, 4, 4, 4 }, { 0 }, { 0 },
	{ 1 }, { NULL }, { 1 }, { GX_COLOR_NULL, GX_COLOR_NULL },
};
static TexCoordExp ModulateTexCoord = { GX_TG_TEX0, 99, GX_TG_MTX2x4, 8 };
static TexCoordState ModulateTexCoordExp = { &ModulateTexCoord, 1 };
static Shader ModulateShader = {
	&ModulateColorTEVStage, &ModulateAlphaTEVStage, 1, &ModulateResources, &ModulateTexCoordExp,
};

static ShaderTEVStage ReplaceColorTEVStage = {
	{ 8, 201, 201, 201 }, GX_TEV_ADD, GX_TB_ZERO, GX_CS_SCALE_1, GX_TRUE, 0, 0, 2, 0, 0,
};
static ShaderTEVStage ReplaceAlphaTEVStage = {
	{ 9, 201, 201, 201 }, GX_TEV_ADD, GX_TB_ZERO, GX_CS_SCALE_1, GX_TRUE, 0, 4, 2, 0, 0,
};
static ShaderResources ReplaceResources = {
	{ 4, 4, 4, 4 }, { 4, 4, 4, 4 }, { 0 }, { 0 },
	{ 1 }, { NULL }, { 0 }, { GX_COLOR_NULL, GX_COLOR_NULL },
};
static TexCoordExp ReplaceTexCoord = { GX_TG_TEX0, 99, GX_TG_MTX2x4, 8 };
static TexCoordState ReplaceTexCoordExp = { &ReplaceTexCoord, 1 };
static Shader ReplaceShader = {
	&ReplaceColorTEVStage, &ReplaceAlphaTEVStage, 1, &ReplaceResources, &ReplaceTexCoordExp,
};

static ShaderTEVStage PassThruColorTEVStage = {
	{ 10, 201, 201, 201 }, GX_TEV_ADD, GX_TB_ZERO, GX_CS_SCALE_1, GX_TRUE, 0, 0, 0, 0, 8,
};
static ShaderTEVStage PassThruAlphaTEVStage = {
	{ 11, 201, 201, 201 }, GX_TEV_ADD, GX_TB_ZERO, GX_CS_SCALE_1, GX_TRUE, 0, 4, 0, 0, 8,
};
static ShaderResources PassThruResources = {
	{ 4, 4, 4, 4 }, { 4, 4, 4, 4 }, { 0 }, { 0 },
	{ 0 }, { NULL }, { 1 }, { GX_COLOR_NULL, GX_COLOR_NULL },
};
static TexCoordState PassThruTexCoordExp = { NULL, 0 };
static Shader PassThruShader = {
	&PassThruColorTEVStage, &PassThruAlphaTEVStage, 1, &PassThruResources, &PassThruTexCoordExp,
};

static u32 internalShader1[12] = { 3, 5, 0, 0, 200 };
static u32 internalShader2[12] = { 3, 5, 0, 0, 201 };
static u32 internalShader3[12] = { 3, 5, 0, 0, 15 };
static u32 internalShader4[12] = { 3, 5, 0, 0, 16 };

Shader *SHDRPassThruShader = &PassThruShader;
Shader *SHDRReplaceShader = &ReplaceShader;
Shader *SHDRModulateShader = &ModulateShader;
u32 *ShaderOne = internalShader1;
u32 *ShaderZero = internalShader2;
u32 *ShaderHalf = internalShader3;
u32 *ShaderQuarter = internalShader4;

void SHDRBindRasterized(Shader *shader, u32 index, GXChannelID channel)
{
	ShaderResources *resources = shader->resources;

	if (resources->rasUsed[index] == 0) {
		OSPanic("shader.c", 342, "Error, trying to bind a rasterized color to an unused rasterized input - SHDRBindRasterized");
	}
	resources->rasUsed[index] = 2;
	resources->rasChannels[index] = channel;
}

void SHDRBindTexture(Shader *shader, u32 index, GXTexObj *texture)
{
	ShaderResources *resources = shader->resources;

	if (resources->textureUsed[index] == 0) {
		OSPanic("shader.c", 322, "Error, trying to bind a texture to an unused texture input - SHDRBindTexture");
	}
	if (texture != NULL) {
		resources->textureUsed[index] = 2;
		resources->textures[index] = texture;
	} else {
		resources->textureUsed[index] = 1;
		resources->textures[index] = NULL;
	}
}

void SHDRExecute(Shader *shader)
{
	CheckShaderBindings(shader);
	CombineTEVStages(shader);
}
