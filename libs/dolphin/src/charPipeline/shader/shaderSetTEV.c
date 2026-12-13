#include <charPipeline/shader.h>
#include <dolphin/os.h>

GXTexCoordID coordIDArray[8] = {
	GX_TEXCOORD0, GX_TEXCOORD1, GX_TEXCOORD2, GX_TEXCOORD3,
	GX_TEXCOORD4, GX_TEXCOORD5, GX_TEXCOORD6, GX_TEXCOORD7,
};
GXTexMapID mapIDArray[8] = {
	GX_TEXMAP0, GX_TEXMAP1, GX_TEXMAP2, GX_TEXMAP3,
	GX_TEXMAP4, GX_TEXMAP5, GX_TEXMAP6, GX_TEXMAP7,
};
static BOOL RAS0used;
static BOOL RAS1used;

static GXTevAlphaArg TranslateTEVAlphaArg(s32 arg, ShaderResources *resources)
{
	u8 i;

	switch (arg) {
	case 4: return GX_CA_APREV;
	case 5: return GX_CA_A0;
	case 6: return GX_CA_A1;
	case 7: return GX_CA_A2;
	case 9: return GX_CA_TEXA;
	case 11: return GX_CA_RASA;
	case 200: return GX_CA_ONE;
	case 201: return GX_CA_ZERO;
	case 60:
	case 61:
	case 62:
	case 63:
		arg -= 60;
		for (i = 0; i < 4; ++i) {
			if (resources->alphaRegisters[i] == arg) {
				return TranslateTEVAlphaArg(i + 4, resources);
			}
		}
		OSPanic("shaderSetTEV.c", 547, "constant alpha not found - TranslateTEVAlphaArg");
		break;
	}
	return GX_CA_ZERO;
}

static GXTevColorArg TranslateTEVColorArg(s32 arg, ShaderResources *resources)
{
	u8 i;

	switch (arg) {
	case 0: return GX_CC_CPREV;
	case 1: return GX_CC_C0;
	case 2: return GX_CC_C1;
	case 3: return GX_CC_C2;
	case 4: return GX_CC_APREV;
	case 5: return GX_CC_A0;
	case 6: return GX_CC_A1;
	case 7: return GX_CC_A2;
	case 8: return GX_CC_TEXC;
	case 9: return GX_CC_TEXA;
	case 10: return GX_CC_RASC;
	case 11: return GX_CC_RASA;
	case 12: return GX_CC_TEXRRR;
	case 13: return GX_CC_TEXGGG;
	case 14: return GX_CC_TEXBBB;
	case 15: return GX_CC_HALF;
	case 16: return GX_CC_QUARTER;
	case 200: return GX_CC_ONE;
	case 201: return GX_CC_ZERO;
	case 50:
	case 51:
	case 52:
	case 53:
		arg -= 50;
		for (i = 0; i < 4; ++i) {
			if (arg == resources->colorRegisters[i]) {
				return TranslateTEVColorArg(i, resources);
			}
		}
		OSPanic("shaderSetTEV.c", 490, "constant color not found - TranslateTEVColorArg");
		break;
	case 60:
	case 61:
	case 62:
	case 63:
		arg -= 60;
		for (i = 0; i < 4; ++i) {
			if (resources->alphaRegisters[i] == arg) {
				return TranslateTEVColorArg(i + 4, resources);
			}
		}
		OSPanic("shaderSetTEV.c", 503, "constant alpha not found - TranslateTEVColorArg");
		break;
	}
	return GX_CC_ZERO;
}

static GXTevStageID TranslateStageID(u8 i)
{
	switch (i) {
	case 0: return GX_TEVSTAGE0;
	case 1: return GX_TEVSTAGE1;
	case 2: return GX_TEVSTAGE2;
	case 3: return GX_TEVSTAGE3;
	case 4: return GX_TEVSTAGE4;
	case 5: return GX_TEVSTAGE5;
	case 6: return GX_TEVSTAGE6;
	case 7: return GX_TEVSTAGE7;
	case 8: return GX_TEVSTAGE8;
	case 9: return GX_TEVSTAGE9;
	case 10: return GX_TEVSTAGE10;
	case 11: return GX_TEVSTAGE11;
	case 12: return GX_TEVSTAGE12;
	case 13: return GX_TEVSTAGE13;
	case 14: return GX_TEVSTAGE14;
	case 15: return GX_TEVSTAGE15;
	default: return GX_TEVSTAGE0;
	}
}

static void ShaderSetTEVOrder(ShaderTEVStage *color, ShaderTEVStage *alpha, ShaderResources *resources, u8 i)
{
	GXTexCoordID coord;
	GXTexMapID map;
	GXChannelID raster;

	if (color->texCoord == 99) {
		if (alpha->texCoord == 99) {
			coord = GX_TEXCOORD_NULL;
		} else {
			coord = coordIDArray[alpha->texCoord];
		}
	} else {
		coord = coordIDArray[color->texCoord];
	}

	if (color->texture == 8) {
		if (alpha->texture == 8) {
			map = GX_TEXMAP_NULL;
		} else {
			map = mapIDArray[alpha->texture];
		}
	} else {
		map = mapIDArray[color->texture];
	}

	if (color->raster == 2) {
		if (alpha->raster == 2) {
			raster = GX_COLOR_NULL;
		} else {
			raster = resources->rasChannels[alpha->raster];
		}
	} else {
		raster = resources->rasChannels[color->raster];
	}

	if (raster == GX_COLOR0A0) {
		RAS0used = TRUE;
	} else if (raster == GX_COLOR1A1) {
		RAS1used = TRUE;
	}
	GXSetTevOrder(TranslateStageID(i), coord, map, raster);
}

static void LoadColors(ShaderResources *resources)
{
	u8 i;
	GXColor color;
	GXTevRegID reg;

	for (i = 0; i < 4; ++i) {
		if (resources->colorRegisters[i] != 4 || resources->alphaRegisters[i] != 4) {
			if (resources->alphaRegisters[i] != 4) {
				color.a = resources->colors[resources->alphaRegisters[i]].a;
			}
			if (resources->colorRegisters[i] != 4) {
				color.r = resources->colors[resources->colorRegisters[i]].r;
				color.g = resources->colors[resources->colorRegisters[i]].g;
				color.b = resources->colors[resources->colorRegisters[i]].b;
			}

			switch (i) {
			case 0: reg = GX_TEVPREV; break;
			case 1: reg = GX_TEVREG0; break;
			case 2: reg = GX_TEVREG1; break;
			case 3: reg = GX_TEVREG2; break;
			}
			GXSetTevColor(reg, color);
		}
	}
}

void SetTEV(Shader *shader)
{
	u8 i;
	TexCoordState *texCoord = shader->texCoord;
	ShaderResources *resources;

	RAS0used = FALSE;
	RAS1used = FALSE;
	resources = shader->resources;
	for (i = 0; i < 8; ++i) {
		if (resources->textureUsed[i]) {
			GXLoadTexObj(resources->textures[i], Resources[42 + i]);
		}
	}
	LoadColors(shader->resources);
	GXSetNumTevStages(shader->stageCount);

	for (i = 0; i < shader->stageCount; ++i) {
		ShaderTEVStage *stage;
		GXTevRegID reg;
		GXTevColorArg ca, cb, cc, cd;
		GXTevAlphaArg aa, ab, ac, ad;

		ShaderSetTEVOrder(&shader->colorStages[i], &shader->alphaStages[i], shader->resources, i);

		stage = &shader->colorStages[i];
		resources = shader->resources;
		cd = TranslateTEVColorArg(stage->args[3], resources);
		cc = TranslateTEVColorArg(stage->args[2], resources);
		cb = TranslateTEVColorArg(stage->args[1], resources);
		ca = TranslateTEVColorArg(stage->args[0], resources);
		GXSetTevColorIn(TranslateStageID(i), ca, cb, cc, cd);
		switch (stage->output) {
		case 0: reg = GX_TEVPREV; break;
		case 1: reg = GX_TEVREG0; break;
		case 2: reg = GX_TEVREG1; break;
		case 3: reg = GX_TEVREG2; break;
		}
		GXSetTevColorOp(TranslateStageID(i), stage->op, stage->bias, stage->scale, stage->clamp, reg);

		stage = &shader->alphaStages[i];
		resources = shader->resources;
		ad = TranslateTEVAlphaArg(stage->args[3], resources);
		ac = TranslateTEVAlphaArg(stage->args[2], resources);
		ab = TranslateTEVAlphaArg(stage->args[1], resources);
		aa = TranslateTEVAlphaArg(stage->args[0], resources);
		GXSetTevAlphaIn(TranslateStageID(i), aa, ab, ac, ad);
		switch (stage->output) {
		case 4: reg = GX_TEVPREV; break;
		case 5: reg = GX_TEVREG0; break;
		case 6: reg = GX_TEVREG1; break;
		case 7: reg = GX_TEVREG2; break;
		}
		GXSetTevAlphaOp(TranslateStageID(i), stage->op, stage->bias, stage->scale, stage->clamp, reg);
	}

	if (RAS1used) {
		GXSetNumChans(2);
	} else if (RAS0used) {
		GXSetNumChans(1);
	} else if (texCoord->count) {
		GXSetNumChans(0);
	} else {
		GXSetNumChans(1);
	}
}
