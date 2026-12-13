#include <charPipeline/shader.h>

GXTexCoordID TCResources[24] = {
	GX_TEXCOORD0, GX_TEXCOORD1, GX_TEXCOORD2, GX_TEXCOORD3,
	GX_TEXCOORD4, GX_TEXCOORD5, GX_TEXCOORD6, GX_TEXCOORD7,
};

u32 MtxIDArray[8] = {
	GX_TEXMTX0, GX_TEXMTX1, GX_TEXMTX2, GX_TEXMTX3,
	GX_TEXMTX4, GX_TEXMTX5, GX_TEXMTX6, GX_TEXMTX7,
};

void SetTCGenState(Shader *shader)
{
	GXTexCoordID *coords = TCResources;
	u8 i;
	TexCoordState *state = shader->texCoord;

	for (i = 0; i < state->count; ++i, ++coords) {
		TexCoordExp *exp = &state->expressions[i];
		u32 matrixID;

		if (exp->matrix == 8) {
			matrixID = GX_IDENTITY;
		} else {
			s32 matrixType;

			matrixID = MtxIDArray[exp->matrix];
			switch (exp->type) {
			case GX_TG_MTX3x4:
				matrixType = GX_MTX3x4;
				break;
			case GX_TG_MTX2x4:
				matrixType = GX_MTX2x4;
				break;
			default:
				matrixType = GX_MTX3x4;
				break;
			}
			GXLoadTexMtxImm(state->matrices[exp->matrix], matrixID, matrixType);
		}
		if (exp->previous != 99) {
			GXSetTexCoordGen2(*coords, exp->type, exp->previous + GX_TG_TEXCOORD0,
			                  matrixID, GX_FALSE, GX_PTIDENTITY);
		} else {
			GXSetTexCoordGen2(*coords, exp->type, exp->source, matrixID, GX_FALSE, GX_PTIDENTITY);
		}
	}
	GXSetNumTexGens(state->count);
}
