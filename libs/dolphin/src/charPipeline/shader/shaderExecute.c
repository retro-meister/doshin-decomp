#include <charPipeline/shader.h>
#include <dolphin/os.h>

TexCoordExp TexExpPool[8];
MtxPtr MtxDataArray[8];
ShaderTEVStage CompiledTEVColorPool[16];
ShaderTEVStage CompiledTEVAlphaPool[16];
ShaderResources CurrentShaderResources;
s32 CurrentColorState[4];
s32 CurrentAlphaState[4];

u8 CurrentTexExp;
u8 MtxUsed[8];
u8 CompiledTEVCounter;

static void CopyTexShaders(Shader *shader);
static inline void InitExecute(void);
static void PrepareTevPool(u8 first, u8 count);
static inline void InsertTevStages(u8 first, Shader *shader, const s32 *textureMap, const s32 *rasterMap,
                                   const s32 *constantMap, const s32 *complexMap, s32 regMap[8], u8 texCoordBase);
static void CopyTEVStages(Shader *shader);
static void FindRegisterUsage(s32 *colors, s32 *alphas, const ShaderTEVStage *stages, u8 count);
static void AssignConstantColorRegs(s32 *remap, const ShaderTEVStage *stages, u8 count);
static void FindParents(u8 *first, u8 *last, Shader *shader);
static void FindOpenRegisters(u8 first, s32 *colors, s32 *alphas);
static inline BOOL HasOperation(const ShaderTEVStage *stage);
static void FindOutputRegs(u8 first, u8 last, s32 remap[8], s32 *colors, s32 *alphas);
static BOOL RemapRegisters(s32 remap[8], s32 *colors, s32 *alphas, s32 *colorUses, s32 *alphaUses);
static void CopyCompiledStage(const ShaderTEVStage *source, ShaderTEVStage *destination);
static void RemapStage(const ShaderTEVStage *source, ShaderTEVStage *destination,
                       const s32 *textures, const s32 *rasters, const s32 *constants,
                       const s32 *complex, const s32 *registers, u8 texCoordBase);
static void RemapComplexReferences(Shader *shader, s32 output[8]);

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

static inline void InitExecute(void)
{
	u8 i;

	CurrentTexExp = 0;
	for (i = 0; i < 8; ++i) {
		MtxDataArray[i] = NULL;
		MtxUsed[i] = 0;
	}
}

static void CopyTexShaders(Shader *shader)
{
	TexCoordState *state = shader->texCoord;
	u8 base = CurrentTexExp;
	u8 i, j;
	u32 pad[2];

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

void CombineTEVStages(Shader *shader)
{
	u8 i;
	TexCoordState texCoord;
	Shader compiled;

	for (i = 0; i < 4; ++i) {
		CurrentShaderResources.colorRegisters[i] = 4;
		CurrentShaderResources.alphaRegisters[i] = 4;
		CurrentShaderResources.constantUsed[i] = 0;
	}
	for (i = 0; i < 8; ++i) {
		CurrentShaderResources.textureUsed[i] = 0;
		CurrentShaderResources.textures[i] = NULL;
		CurrentShaderResources.complexUsed[i] = 0;
		CurrentShaderResources.complex[i] = NULL;
	}
	for (i = 0; i < 2; ++i) {
		CurrentShaderResources.rasUsed[i] = 0;
	}
	for (i = 0; i < 4; ++i) {
		CurrentColorState[i] = 0;
		CurrentAlphaState[i] = 0;
	}

	CompiledTEVCounter = 0;
	InitExecute();
	CopyTEVStages(shader);
	texCoord.expressions = TexExpPool;
	texCoord.count = CurrentTexExp;
	for (i = 0; i < 8; ++i) {
		texCoord.matrices[i] = MtxDataArray[i];
		texCoord.matrixUsed[i] = MtxUsed[i];
	}
	compiled.colorStages = CompiledTEVColorPool;
	compiled.alphaStages = CompiledTEVAlphaPool;
	compiled.stageCount = CompiledTEVCounter;
	compiled.resources = &CurrentShaderResources;
	compiled.texCoord = &texCoord;
	SetTCGenState(&compiled);
	SetTEV(&compiled);
}

#ifndef TARGET_PC
#pragma dont_inline on
#endif
static void CopyTEVStages(Shader *shader)
{
	s32 textureMap[8];
	s32 rasterMap[2];
	s32 constantMap[4];
	s32 complexMap[8];
	s32 regMap[8];
	s32 colorUsed[4] = { 0, 0, 0, 0 };
	s32 alphaUsed[4] = { 0, 0, 0, 0 };
	s32 colorOpen[4] = { 0, 0, 0, 0 };
	s32 alphaOpen[4] = { 0, 0, 0, 0 };
	ShaderResources *resources;
	s8 i, j;
	u8 first, last;
	u8 texCoordBase;

	resources = shader->resources;
	texCoordBase = CurrentTexExp;

	for (i = 0; i < 8; ++i) {
		if (resources->textureUsed[i]) {
			for (j = 0; j < 8; ++j) {
				if (CurrentShaderResources.textureUsed[j]) {
					if (CurrentShaderResources.textures[j] == resources->textures[i]) {
						textureMap[i] = j;
						break;
					}
				} else {
					textureMap[i] = j;
					CurrentShaderResources.textures[j] = resources->textures[i];
					CurrentShaderResources.textureUsed[j] = 2;
					break;
				}
			}
			if (j == 8) {
				OSPanic("shaderExecute.c", 334, "Cannot find empty texture - CopyTEVStages");
			}
		}
	}
	for (i = 0; i < 8; ++i) {
		if (resources->complexUsed[i]) {
			for (j = 0; j < 8; ++j) {
				if (CurrentShaderResources.complexUsed[j]) {
					if (CurrentShaderResources.complex[j] == resources->complex[i]) {
						complexMap[i] = j;
						break;
					}
				} else {
					complexMap[i] = j;
					CurrentShaderResources.complex[j] = resources->complex[i];
					CurrentShaderResources.complexUsed[j] = 2;
					break;
				}
			}
			if (j == 8) {
				OSPanic("shaderExecute.c", 364, "Cannot find empty complex input - CopyTEVStages");
			}
		}
	}
	for (i = 0; i < 2; ++i) {
		if (resources->rasUsed[i]) {
			for (j = 0; j < 2; ++j) {
				if (CurrentShaderResources.rasUsed[j]) {
					if (CurrentShaderResources.rasChannels[j] == resources->rasChannels[i]) {
						rasterMap[i] = j;
						break;
					}
				} else {
					rasterMap[i] = j;
					CurrentShaderResources.rasChannels[j] = resources->rasChannels[i];
					CurrentShaderResources.rasUsed[j] = 2;
					break;
				}
			}
			if (j == 2) {
				OSPanic("shaderExecute.c", 393, "Cannot find empty ras color - CopyTEVStages");
			}
		}
	}
	for (i = 0; i < 4; ++i) {
		if (resources->constantUsed[i]) {
			for (j = 0; j < 4; ++j) {
				if (CurrentShaderResources.constantUsed[j]) {
					if (resources->colors[i].r == CurrentShaderResources.colors[j].r &&
					    resources->colors[i].g == CurrentShaderResources.colors[j].g &&
					    resources->colors[i].b == CurrentShaderResources.colors[j].b &&
					    resources->colors[i].a == CurrentShaderResources.colors[j].a) {
						constantMap[i] = j;
						break;
					}
				} else {
					constantMap[i] = j;
					CurrentShaderResources.colors[j] = resources->colors[i];
					CurrentShaderResources.constantUsed[j] = 2;
					break;
				}
			}
			if (j == 4) {
				OSPanic("shaderExecute.c", 425, "Cannot find empty color - CopyTEVStages");
			}
		}
	}
	AssignConstantColorRegs(constantMap, shader->colorStages, shader->stageCount);
	AssignConstantColorRegs(constantMap, shader->alphaStages, shader->stageCount);
	FindRegisterUsage(colorUsed, alphaUsed, shader->colorStages, shader->stageCount);
	FindRegisterUsage(colorUsed, alphaUsed, shader->alphaStages, shader->stageCount);
	FindParents(&first, &last, shader);

	for (;;) {
		FindOpenRegisters(first, colorOpen, alphaOpen);
		FindOutputRegs(first, last, regMap, colorOpen, alphaOpen);
		if (RemapRegisters(regMap, colorOpen, alphaOpen, colorUsed, alphaUsed)) {
			break;
		}
		if (first == 0) {
			OSPanic("shaderExecute.c", 454, "cannot insert shader - CopyTEVStages");
		}
		--first;
	}

	CopyTexShaders(shader);
	if (first != 99) {
		RemapComplexReferences(shader, regMap);
	}
	PrepareTevPool(first, shader->stageCount);
	if (first == 99) {
		first = 0;
	}
	InsertTevStages(first, shader, textureMap, rasterMap, constantMap, complexMap, regMap, texCoordBase);
	for (i = 0; i < 8; ++i) {
		if (resources->complexUsed[i]) {
			CopyTEVStages(resources->complex[i]);
		}
	}
}
#ifndef TARGET_PC
#pragma dont_inline reset
#endif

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
				s32 index = arg - 4;

				alphas[index] = 2;
			}
		}

		output = stages[i].output;
		if (output >= 0 && output <= 3) {
			colors[output] = 2;
		} else if (output >= 4 && output <= 7) {
			s32 index = output - 4;

			alphas[index] = 2;
		}
	}
}

static void AssignConstantColorRegs(s32 *remap, const ShaderTEVStage *stages, u8 count)
{
	s8 i, j, reg;

	for (i = 0; i < count; ++i) {
		for (j = 0; j < 4; ++j) {
			s32 arg = stages[i].args[j];

			if (arg >= 50 && arg <= 53) {
				for (reg = 3; reg > -1; --reg) {
					if (CurrentColorState[reg] == 2) {
						OSPanic("shaderExecute.c", 541, "cannot allocate color register for constant color - AssignConstantColorRegs");
					} else if (CurrentColorState[reg] == 1) {
						if (CurrentShaderResources.colorRegisters[reg] == remap[(s32)(stages[i].args[j] - 50)]) {
							break;
						}
					} else {
						CurrentColorState[reg] = 1;
						CurrentShaderResources.colorRegisters[reg] = remap[(s32)(stages[i].args[j] - 50)];
						break;
					}
				}
				if (reg == -1) {
					OSPanic("shaderExecute.c", 555, "out of registers - AssignConstantColorRegs");
				}
			} else if (arg >= 60 && arg <= 63) {
				for (reg = 3; reg > -1; --reg) {
					if (CurrentAlphaState[reg] == 2) {
						OSPanic("shaderExecute.c", 564, "cannot allocate alpha register for constant color - AssignConstantColorRegs");
					} else if (CurrentAlphaState[reg] == 1) {
						if (CurrentShaderResources.alphaRegisters[reg] == remap[(s32)(stages[i].args[j] - 60)]) {
							break;
						}
					} else {
						CurrentAlphaState[reg] = 1;
						CurrentShaderResources.alphaRegisters[reg] = remap[(s32)(stages[i].args[j] - 60)];
						break;
					}
				}
				if (reg == -1) {
					OSPanic("shaderExecute.c", 578, "out of registers - AssignConstantColorRegs");
				}
			}
		}
	}
}

static void FindParents(u8 *first, u8 *last, Shader *shader)
{
	u8 i, j;
	u32 child;

	*last = 99;
	*first = 99;
	if (CompiledTEVCounter != 0) {
		for (i = 0; i < 8; ++i) {
			if (CurrentShaderResources.complex[i] == shader) {
				child = i;
				break;
			}
		}
		if (i == 8) {
			OSPanic("shaderExecute.c", 605, "cannot find complex input in list - FindParents");
		}
		for (i = 0; i < CompiledTEVCounter; ++i) {
			for (j = 0; j < 4; ++j) {
				if (child == CompiledTEVColorPool[i].args[j] - 25 || child == CompiledTEVColorPool[i].args[j] - 35 || child == CompiledTEVAlphaPool[i].args[j] - 25 || child == CompiledTEVAlphaPool[i].args[j] - 35) {
					if (*first == 99) {
						*first = i;
					}
					*last = i;
				}
			}
		}
		if (*first == 99) {
			OSPanic("shaderExecute.c", 627, "child not found in list - FindParents");
		}
	}
}

static void FindOpenRegisters(u8 first, s32 *colors, s32 *alphas)
{
	u8 i, j;
	u8 colorAccess[4] = { 99, 99, 99, 99 };
	u8 alphaAccess[4] = { 99, 99, 99, 99 };

	for (i = 0; i < 4; ++i) {
		if (CurrentColorState[i] == 1) {
			colorAccess[i] = 0;
		}
		if (CurrentAlphaState[i] == 1) {
			alphaAccess[i] = 0;
		}
	}
	if (first != 99) {
		for (i = first; i < CompiledTEVCounter; ++i) {
			if (HasOperation(&CompiledTEVColorPool[i])) {
				for (j = 0; j < 4; ++j) {
					s32 reg = CompiledTEVColorPool[i].args[j];

					if (reg >= 0 && reg <= 3) {
						if (colorAccess[reg] == 99) {
							colorAccess[reg] = 0;
						}
					} else if (reg >= 4 && reg <= 7) {
						if (colorAccess[reg - 4] == 99) {
							colorAccess[reg - 4] = 0;
						}
					}
				}
				if (colorAccess[CompiledTEVColorPool[i].output] == 99) {
					colorAccess[CompiledTEVColorPool[i].output] = 1;
				}
			}
			if (HasOperation(&CompiledTEVAlphaPool[i])) {
				for (j = 0; j < 4; ++j) {
					s32 reg = CompiledTEVAlphaPool[i].args[j];

					if (reg >= 4 && reg <= 7) {
						if (alphaAccess[reg - 4] == 99) {
							alphaAccess[reg - 4] = 0;
						}
					}
				}
				if (alphaAccess[CompiledTEVAlphaPool[i].output] == 99) {
					alphaAccess[CompiledTEVAlphaPool[i].output] = 1;
				}
			}
		}
		if (colorAccess[0] == 99) {
			colorAccess[0] = 0;
		}
		if (alphaAccess[0] == 99) {
			alphaAccess[0] = 0;
		}
	}
	for (i = 0; i < 4; ++i) {
		if (colorAccess[i] != 0) {
			colors[i] = 0;
		} else {
			colors[i] = 2;
		}
		if (alphaAccess[i] != 0) {
			alphas[i] = 0;
		} else {
			alphas[i] = 2;
		}
	}
}

static inline BOOL HasOperation(const ShaderTEVStage *stage)
{
	if (stage->args[1] == 201 && stage->args[2] == 201 && stage->args[3] == 201) {
		return FALSE;
	}
	return TRUE;
}

static void FindOutputRegs(u8 first, u8 last, s32 remap[8], s32 *colors, s32 *alphas)
{
	u8 i, j;
	u8 colorAccess[4] = { 99, 99, 99, 99 };
	u8 alphaAccess[4] = { 99, 99, 99, 99 };

#ifdef TARGET_PC
	for (i = 0; i < 4; ++i) {
#else
	for (i = 0; i <= 4; ++i) {
#endif
		if (colors[i] != 0) {
			colorAccess[i] = 0;
		}
		if (alphas[i] != 0) {
			alphaAccess[i] = 0;
		}
	}
	if (first != 99) {
		for (i = first; i <= last; ++i) {
			if (HasOperation(&CompiledTEVColorPool[i])) {
				for (j = 0; j < 4; ++j) {
					s32 reg = CompiledTEVColorPool[i].args[j];

					if (reg >= 0 && reg <= 3) {
						colorAccess[reg] = 0;
					} else if (reg >= 4 && reg <= 7) {
						colorAccess[reg - 4] = 0;
					}
				}
				colorAccess[CompiledTEVColorPool[i].output] = 0;
			}
			if (HasOperation(&CompiledTEVAlphaPool[i])) {
				for (j = 0; j < 4; ++j) {
					s32 reg = CompiledTEVAlphaPool[i].args[j];

					if (reg >= 4 && reg <= 7) {
						alphaAccess[reg - 4] = 0;
					}
				}
				alphaAccess[CompiledTEVAlphaPool[i].output] = 0;
			}
		}
	}
#ifdef TARGET_PC
	for (i = 0; i < 4; ++i) {
#else
	for (i = 0; i <= 4; ++i) {
#endif
		if (colorAccess[i] == 99) {
			remap[0] = i;
			colors[i] = 2;
			break;
		}
	}
	if (i == 4) {
		OSPanic("shaderExecute.c", 804, "Cannot find color output register");
	}
#ifdef TARGET_PC
	for (i = 0; i < 4; ++i) {
#else
	for (i = 0; i <= 4; ++i) {
#endif
		if (alphaAccess[i] == 99) {
			remap[4] = i + 4;
			alphas[i] = 2;
			break;
		}
	}
	if (i == 4) {
		OSPanic("shaderExecute.c", 816, "Cannot find alpha output register");
	}
}

static BOOL RemapRegisters(s32 remap[8], s32 *colors, s32 *alphas, s32 *colorUses, s32 *alphaUses)
{
	u8 i, j;

	for (i = 1; i < 4; ++i) {
		if (colorUses[i] == 2) {
			for (j = 0; j < 4; ++j) {
				if (colors[j] == 0) {
					remap[i] = j;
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
					remap[i + 4] = j + 4;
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

static void PrepareTevPool(u8 first, u8 count)
{
	s8 i;

	if (count + CompiledTEVCounter > 16) {
		OSPanic("shaderExecute.c", 867, "too many TEV stages - PrepareTevPool");
	}
	if (first != 99) {
		for (i = CompiledTEVCounter - 1; i >= (s8)first; --i) {
			CopyCompiledStage(&CompiledTEVColorPool[i], &CompiledTEVColorPool[i + count]);
			CopyCompiledStage(&CompiledTEVAlphaPool[i], &CompiledTEVAlphaPool[i + count]);
		}
	}
	CompiledTEVCounter += count;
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

static inline void InsertTevStages(u8 first, Shader *shader, const s32 *textureMap, const s32 *rasterMap,
                                   const s32 *constantMap, const s32 *complexMap, s32 regMap[8], u8 texCoordBase)
{
	u8 stage;
	const ShaderTEVStage *colorStages = shader->colorStages;
	const ShaderTEVStage *alphaStages = shader->alphaStages;

	for (stage = 0; stage < shader->stageCount; ++stage) {
		RemapStage(&colorStages[stage], &CompiledTEVColorPool[first + stage],
		           textureMap, rasterMap, constantMap, complexMap, regMap, texCoordBase);
		RemapStage(&alphaStages[stage], &CompiledTEVAlphaPool[first + stage],
		           textureMap, rasterMap, constantMap, complexMap, regMap, texCoordBase);
	}
}

static void RemapStage(const ShaderTEVStage *source, ShaderTEVStage *destination,
                       const s32 *textures, const s32 *rasters, const s32 *constants,
                       const s32 *complex, const s32 *registers, u8 texCoordBase)
{
	u8 i;

	for (i = 0; i < 4; ++i) {
		if (source->args[i] <= 7) {
			destination->args[i] = registers[source->args[i]];
		} else if (source->args[i] >= 25 && source->args[i] <= 42) {
			if (source->args[i] >= 35) {
				destination->args[i] = complex[(int)(source->args[i] - 35)] + 35;
			} else {
				destination->args[i] = complex[(int)(source->args[i] - 25)] + 25;
			}
		} else if (source->args[i] >= 50 && source->args[i] <= 63) {
			if (source->args[i] >= 60) {
				destination->args[i] = constants[(int)(source->args[i] - 60)] + 60;
			} else {
				destination->args[i] = constants[(int)(source->args[i] - 50)] + 50;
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

static void RemapComplexReferences(Shader *shader, s32 output[8])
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
			if ((s32)((u32)index + 25) == CompiledTEVColorPool[i].args[j]) {
				CompiledTEVColorPool[i].args[j] = output[0];
			} else if ((s32)((u32)index + 35) == CompiledTEVColorPool[i].args[j]) {
				CompiledTEVColorPool[i].args[j] = output[4];
			}
			if ((s32)((u32)index + 35) == CompiledTEVAlphaPool[i].args[j]) {
				CompiledTEVAlphaPool[i].args[j] = output[4];
			}
		}
	}
}
