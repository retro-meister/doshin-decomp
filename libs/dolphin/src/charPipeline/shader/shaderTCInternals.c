#include <charPipeline/shader.h>

GXTexCoordID TCResources[24] = {
	GX_TEXCOORD0, GX_TEXCOORD1, GX_TEXCOORD2, GX_TEXCOORD3,
	GX_TEXCOORD4, GX_TEXCOORD5, GX_TEXCOORD6, GX_TEXCOORD7,
};

u32 MtxIDArray[8] = {
	GX_TEXMTX0, GX_TEXMTX1, GX_TEXMTX2, GX_TEXMTX3,
	GX_TEXMTX4, GX_TEXMTX5, GX_TEXMTX6, GX_TEXMTX7,
};

static inline u32 TranslateTexMtxType(GXTexGenType type)
{
	switch (type) {
	case GX_TG_MTX3x4:
		return GX_MTX3x4;
	case GX_TG_MTX2x4:
		return GX_MTX2x4;
	default:
		return GX_MTX3x4;
	}
}

void SetTCGenState(Shader *shader)
{
	u32 coordOffset;
	u32 offset;
	TexCoordState *state;
	u8 i;

	i = 0;
	state = shader->texCoord;
	coordOffset = 0;
	offset = 0;

	for (; i < state->count; ++offset, coordOffset += sizeof(GXTexCoordID), ++i) {
		TexCoordExp *exp = &state->expressions[offset];
		u32 matrixID;

		if (exp->matrix == 8) {
			matrixID = GX_IDENTITY;
		} else {
			matrixID = MtxIDArray[exp->matrix];
			GXLoadTexMtxImm(state->matrices[exp->matrix], matrixID, TranslateTexMtxType(exp->type));
		}
		if (exp->previous != 99) {
			GXTexGenSrc previous = exp->previous + GX_TG_TEXCOORD0;
			GXTexGenType type = exp->type;
			GXSetTexCoordGen2(*(GXTexCoordID *)((Ptr)TCResources + coordOffset), type, previous, matrixID, GX_FALSE, GX_PTIDENTITY);
		} else {
			GXTexGenSrc source = exp->source;
			GXTexGenType type = exp->type;
			GXSetTexCoordGen2(*(GXTexCoordID *)((Ptr)TCResources + coordOffset), type, source, matrixID, GX_FALSE, GX_PTIDENTITY);
		}
	}
	GXSetNumTexGens(state->count);
}
