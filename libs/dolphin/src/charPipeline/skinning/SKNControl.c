#include <charPipeline/GQRSetup.h>
#include <charPipeline/SKNControl.h>
#include <charPipeline/SKNMath.h>
#include <charPipeline/SKNStats.h>
#include <charPipeline/actor.h>
#include <dolphin/base/PPCArch.h>
#include <dolphin/os/OSCache.h>

static asm void SKNFlushByIndex(const u16 *indices, u32 count, void *base)
{
	nofralloc
	mtctr r4
	addi r3, r3, -2
loop:
	lhzu r6, 2(r3)
	add r7, r6, r6
	add r6, r7, r6
	add r6, r6, r6
	add r6, r6, r6
	dcbf r6, r5
	bdnz loop
	blr
}

asm void SKNBzero32B(void *data, u32 size)
{
	nofralloc
	li r0, 0
	srwi r4, r4, 5
	mtctr r4
loop:
	dcbz 0, r3
	addi r3, r3, 32
	bdnz loop
	blr
}

Ptr SKBuffers[4];
Ptr SKAccBuffers[2][3];
static u32 Frames;

void SKNInit(void)
{
	f32 pad[6];

	if ((PPCMfhid2() & 0x10000000) == 0) {
		DCInvalidateRange((Ptr)0xE0000000, 16384);
		LCEnable();
	}
	SKBuffers[0] = (Ptr)0xE0000000;
	SKBuffers[1] = (Ptr)0xE0000000 + 4096;
	SKBuffers[2] = (Ptr)0xE0000000 + 8192;
	SKBuffers[3] = (Ptr)0xE0000000 + 12288;
	SKAccBuffers[0][0] = (Ptr)0xE0000000;
	SKAccBuffers[0][1] = (Ptr)0xE0000000 + 4096;
	SKAccBuffers[0][2] = (Ptr)0xE0000000 + 6144;
	SKAccBuffers[1][0] = (Ptr)0xE0000000 + 8192;
	SKAccBuffers[1][1] = (Ptr)0xE0000000 + 12288;
	SKAccBuffers[1][2] = (Ptr)0xE0000000 + 14336;
	GQRSetup6(8, 4, 8, 4);
}

static inline void ReadCounters(u32 *cycles, u32 *loadStores, u32 *missCycles, u32 *instructions)
{
	*cycles = PPCMfpmc4();
	*missCycles = PPCMfpmc3();
	*loadStores = PPCMfpmc2();
	*instructions = PPCMfpmc1();
}

static inline void DisableCounters(void)
{
	PPCMtmmcr1(0);
	PPCMtmmcr0(0);
}

static inline void EnableCounters(void)
{
	PPCMtmmcr0(139);
	PPCMtmmcr1(0x78400000);
}

static inline void StartStats(SKNStat *stats)
{
	DisableCounters();
	ReadCounters(&stats->counters[0][0], &stats->counters[1][0], &stats->counters[2][0], &stats->counters[3][0]);
	EnableCounters();
}

static inline void EndStats(SKNStat *stats)
{
	DisableCounters();
	++stats->hits;
	ReadCounters(&stats->counters[0][1], &stats->counters[1][1], &stats->counters[2][1], &stats->counters[3][1]);
	stats->cycles += stats->counters[0][1] - stats->counters[0][0];
	stats->missCycles += stats->counters[2][1] - stats->counters[2][0];
	stats->loadStores += stats->counters[1][1] - stats->counters[1][0];
	stats->instructions += stats->counters[3][1] - stats->counters[3][0];
	EnableCounters();
}

static inline u32 Blocks(u32 size)
{
	return (size + 31) >> 5;
}

static inline void LoadSingle(SKN1List *list, u32 buffer, u16 *sizes)
{
	u32 size = list->count * 12 + list->offset;

	LCLoadData(SKBuffers[(u8)(2 * buffer)], list->source, size);
	sizes[buffer] = size;
}

static inline void ProcessSingle(SKN1List *list, u32 buffer, u16 *sizes)
{
	s16 *vectors = (s16 *)(SKBuffers[(u8)(2 * buffer)] + list->offset);
	Ptr destination = list->destination;
	u16 size = sizes[buffer];

	SKN1Vecs16Norms16(list->matrix, vectors, vectors, list->count);
	LCStoreData(destination, SKBuffers[(u8)(2 * buffer)], size);
}

static inline void LoadDouble(SKN2List *list, u32 buffer, u16 *sizes)
{
	u32 blocks = Blocks(list->count * 12 + list->offset);

	LCLoadBlocks(SKBuffers[(u8)(2 * buffer)], list->source, blocks);
	sizes[buffer] = blocks;
	LCLoadBlocks(SKBuffers[(u8)(2 * buffer) + 1], list->weights, Blocks(list->count * 2));
}

static inline void ProcessDouble(SKN2List *list, u32 buffer, u16 *sizes)
{
	s16 *vectors = (s16 *)(SKBuffers[(u8)(2 * buffer)] + list->offset);
	Ptr destination = list->destination;
	u16 size = sizes[buffer];

	SKN2Vecs16Norms16NoTouch(list->matrix[0], list->matrix[1], (u8 *)SKBuffers[(u8)(2 * buffer) + 1],
	                        vectors, vectors, list->count);
	LCStoreBlocks(destination, SKBuffers[(u8)(2 * buffer)], size);
}

static inline void LoadAccumulate(SKNAccList *list, Ptr buffers[3])
{
	u16 count = list->count;
	u16 *indices = list->indices;
	u8 *weights = list->weights;

	LCLoadBlocks(buffers[0], list->source, Blocks(count * 12));
	LCLoadBlocks(buffers[1], indices, Blocks(count * 2));
	LCLoadBlocks(buffers[2], weights, Blocks(count));
}

void SKNIt(Bone **bones, SKNFile *file)
{
	u16 sizes[2];
	u32 i;
	SKN1List *single;
	SKN2List *dual;
	SKNAccList *accumulate;
	Ptr *buffers;

	StartStats(&SKNStatistics[0]);
	GQRSetup7(file->quantization, 7, file->quantization, 7);

	StartStats(&SKNStatistics[1]);
	if (file->singleCount != 0) {
		LoadSingle(&file->singles[0], 0, sizes);
		for (i = 0; i < (u32)(file->singleCount - 1); ++i) {
			single = &file->singles[i];
			LoadSingle(single + 1, (i + 1) & 1, sizes);
			PSMTXReorder(bones[single->bone]->skinForward, single->matrix);
			LCQueueWait(1);
			ProcessSingle(single, i & 1, sizes);
		}
		single = &file->singles[i];
		PSMTXReorder(bones[single->bone]->skinForward, single->matrix);
		ProcessSingle(single, i & 1, sizes);
	}
	EndStats(&SKNStatistics[1]);

	StartStats(&SKNStatistics[2]);
	if (file->doubleCount != 0) {
		LoadDouble(&file->doubles[0], 0, sizes);
		for (i = 0; i < (u32)(file->doubleCount - 1); ++i) {
			dual = &file->doubles[i];
			LoadDouble(dual + 1, (i + 1) & 1, sizes);
			PSMTXReorder(bones[dual->bones[0]]->skinForward, dual->matrix[0]);
			PSMTXReorder(bones[dual->bones[1]]->skinForward, dual->matrix[1]);
			LCQueueWait(2);
			ProcessDouble(dual, i & 1, sizes);
		}
		dual = &file->doubles[i];
		PSMTXReorder(bones[dual->bones[0]]->skinForward, dual->matrix[0]);
		PSMTXReorder(bones[dual->bones[1]]->skinForward, dual->matrix[1]);
		LCQueueWait(0);
		ProcessDouble(dual, i & 1, sizes);
	}
	EndStats(&SKNStatistics[2]);

	StartStats(&SKNStatistics[3]);
	if (file->accumulateCount != 0) {
		StartStats(&SKNStatistics[4]);
		if (file->clearSize != 0) {
			SKNBzero32B(file->clearBase, (file->clearSize + 31) & 0x07FFFFFF);
		}
		EndStats(&SKNStatistics[4]);

		LoadAccumulate(&file->accumulates[0], SKAccBuffers[0]);
		LCQueueWait(0);
		for (i = 0; i < (u32)(file->accumulateCount - 1); ++i) {
			accumulate = &file->accumulates[i];
			LoadAccumulate(accumulate + 1, SKAccBuffers[(i + 1) & 1]);
			PSMTXReorder(bones[accumulate->bone]->skinForward, accumulate->matrix);
			buffers = SKAccBuffers[i & 1];
			SKNAccVecs16Norms16Iu16(accumulate->matrix, accumulate->count, (s16 *)buffers[0],
			                       (s16 *)accumulate->destination, (u16 *)buffers[1], (u8 *)buffers[2]);
		}
		accumulate = &file->accumulates[i];
		PSMTXReorder(bones[accumulate->bone]->skinForward, accumulate->matrix);
		buffers = SKAccBuffers[i & 1];
		SKNAccVecs16Norms16Iu16(accumulate->matrix, accumulate->count, (s16 *)buffers[0],
		                       (s16 *)accumulate->destination, (u16 *)buffers[1], (u8 *)buffers[2]);
		EndStats(&SKNStatistics[3]);

		StartStats(&SKNStatistics[5]);
		DCStoreRange(file->clearBase, (file->clearSize + 31) & 0x07FFFFFF);
		if (file->flushCount != 0) {
			SKNFlushByIndex(file->flushIndices, file->flushCount, file->accumulates[0].destination);
		}
		EndStats(&SKNStatistics[5]);
	}
	EndStats(&SKNStatistics[0]);
	if (Frames++ == 666) {
		SKNPrintStats();
	}
}
