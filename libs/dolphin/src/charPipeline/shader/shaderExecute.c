#include <charPipeline/shader.h>
#include <dolphin/os.h>

s32 CurrentAlphaState[4];
s32 CurrentColorState[4];
ShaderResources CurrentShaderResources;
ShaderTEVStage CompiledTEVAlphaPool[16];
ShaderTEVStage CompiledTEVColorPool[16];
MtxPtr MtxDataArray[8];
TexCoordExp TexExpPool[8];
u8 CompiledTEVCounter;
u8 MtxUsed[8];
u8 CurrentTexExp;

#pragma force_active on
static void RemapComplexReferences(Shader *shader, s32 output[2][4])
{
	u8 input, i, j;
	s32 index;

	for (input = 0; input < 8; ++input) {
		if (CurrentShaderResources.complex[input] == shader) {
			index = input;
			break;
		}
	}
	if (input == 8) {
		OSPanic("shaderExecute.c", 1022, "Complex input not found - RemapComplexReferences");
	}
	for (i = 0; i < CompiledTEVCounter; ++i) {
		for (j = 0; j < 4; ++j) {
			if (CompiledTEVColorPool[i].args[j] == index + 25) {
				CompiledTEVColorPool[i].args[j] = output[0][0];
			} else if (CompiledTEVColorPool[i].args[j] == index + 35) {
				CompiledTEVColorPool[i].args[j] = output[1][0];
			}
			if (CompiledTEVAlphaPool[i].args[j] == index + 35) {
				CompiledTEVAlphaPool[i].args[j] = output[1][0];
			}
		}
	}
}

static void RemapStage(const ShaderTEVStage *source, ShaderTEVStage *destination,
                       const s32 *textures, const s32 *rasters, const s32 *constants,
                       const s32 *complex, const s32 *registers, u8 texCoordBase)
{
	u8 i;

	for (i = 0; i < 4; ++i) {
		s32 arg = source->args[i];

		if (arg <= 7) {
			destination->args[i] = registers[arg];
		} else if (arg >= 25 && arg <= 42) {
			if (arg >= 35) {
				destination->args[i] = complex[arg - 35] + 35;
			} else {
				destination->args[i] = complex[arg - 25] + 25;
			}
		} else if (arg >= 50 && arg <= 63) {
			if (arg >= 60) {
				destination->args[i] = constants[arg - 60] + 60;
			} else {
				destination->args[i] = constants[arg - 50] + 50;
			}
		} else {
			destination->args[i] = source->args[i];
		}
	}

	destination->op = source->op;
	destination->bias = source->bias;
	destination->scale = source->scale;
	destination->clamp = source->clamp;
	destination->reserved = source->reserved;
	destination->output = registers[source->output];
	if (source->raster == 2) {
		destination->raster = 2;
	} else {
		destination->raster = rasters[source->raster];
	}
	if (source->texCoord == 99) {
		destination->texCoord = 99;
	} else {
		destination->texCoord = source->texCoord + texCoordBase;
	}
	if (source->texture == 8) {
		destination->texture = 8;
	} else {
		destination->texture = textures[source->texture];
	}
}

static void CopyCompiledStage(const ShaderTEVStage *source, ShaderTEVStage *destination)
{
	destination->args[0] = source->args[0];
	destination->args[1] = source->args[1];
	destination->args[2] = source->args[2];
	destination->args[3] = source->args[3];
	destination->op = source->op;
	destination->bias = source->bias;
	destination->scale = source->scale;
	destination->clamp = source->clamp;
	destination->reserved = source->reserved;
	destination->output = source->output;
	destination->raster = source->raster;
	destination->texCoord = source->texCoord;
	destination->texture = source->texture;
}

static BOOL RemapRegisters(s32 remap[2][4], s32 *colors, s32 *alphas, s32 *colorUses, s32 *alphaUses)
{
	u8 i, j;

	for (i = 1; i < 4; ++i) {
		if (colorUses[i] == 2) {
			for (j = 0; j < 4; ++j) {
				if (colors[j] == 0) {
					remap[0][i] = j;
					colors[j] = 2;
					break;
				}
			}
			if (j == 4) {
				return FALSE;
			}
		}
		if (alphaUses[i] == 2) {
			for (j = 0; j < 4; ++j) {
				if (alphas[j] == 0) {
					remap[1][i] = j + 4;
					alphas[j] = 2;
					break;
				}
			}
			if (j == 4) {
				return FALSE;
			}
		}
	}
	return TRUE;
}

static void FindRegisterUsage(s32 *colors, s32 *alphas, const ShaderTEVStage *stages, u8 count)
{
	u8 i, j;

	for (i = 0; i < count; ++i) {
		s32 output;

		for (j = 0; j < 4; ++j) {
			s32 arg = stages[i].args[j];

			if (arg >= 0 && arg <= 3) {
				colors[arg] = 2;
			} else if (arg >= 4 && arg <= 7) {
				alphas[arg - 4] = 2;
			}
		}

		output = stages[i].output;
		if (output >= 0 && output <= 3) {
			colors[output] = 2;
		} else if (output >= 4 && output <= 7) {
			alphas[output - 4] = 2;
		}
	}
}

static void CopyTexShaders(Shader *shader)
{
	TexCoordState *state = shader->texCoord;
	u8 base = CurrentTexExp;
	u8 i, j;

	for (i = 0; i < state->count; ++i) {
		TexCoordExp *destination;
		s32 matrix;

		if (CurrentTexExp > 7) {
			OSPanic("shaderExecute.c", 177, "too many texture coord expressions - CopyTexShaders");
		}
		destination = &TexExpPool[CurrentTexExp];
		destination->source = state->expressions[i].source;
		destination->type = state->expressions[i].type;
		if (state->expressions[i].previous == 99) {
			destination->previous = 99;
		} else {
			destination->previous = base + state->expressions[i].previous;
		}
		matrix = state->expressions[i].matrix;
		if (matrix == 8) {
			destination->matrix = 8;
		} else {
			for (j = 0; j < 8; ++j) {
				if (MtxDataArray[j] == NULL) {
					MtxDataArray[j] = state->matrices[matrix];
					destination->matrix = j;
					MtxUsed[i] = 2;
					break;
				}
			}
			if (j == 8) {
				OSPanic("shaderExecute.c", 203, "too many matrices - CopyTexShaders");
			}
		}
		++CurrentTexExp;
	}
}
#pragma force_active reset

void CheckShaderBindings(Shader *shader)
{
	u8 i;
	ShaderResources *resources = shader->resources;
	TexCoordState *state = shader->texCoord;

	for (i = 0; i < 2; ++i) {
		if (resources->rasUsed[i] == 1) {
			OSPanic("shaderExecute.c", 111, "Error - rasterized color not bound to any data - CheckShaderBindings");
		}
	}
	for (i = 0; i < 4; ++i) {
		if (resources->constantUsed[i] == 1) {
			OSPanic("shaderExecute.c", 117, "Error - constant color not bound to any data - CheckShaderBindings");
		}
	}
	for (i = 0; i < 8; ++i) {
		if (resources->textureUsed[i] == 1) {
			OSPanic("shaderExecute.c", 123, "Error - texture not bound to any data - CheckShaderBindings");
		}
		if (resources->complexUsed[i] == 1) {
			OSPanic("shaderExecute.c", 126, "Error - complex input not bound to any data - CheckShaderBindings");
		}
		if (state->matrixUsed[i] == 1) {
			OSPanic("shaderExecute.c", 129, "Error - mtx input not bound to any data - CheckShaderBindings");
		}
	}
	for (i = 0; i < 8; ++i) {
		if (resources->complexUsed[i] == 2) {
			CheckShaderBindings(resources->complex[i]);
		}
	}
}
