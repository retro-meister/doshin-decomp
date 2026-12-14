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

static inline u32 LoadSingle(u8 slot, Ptr source, u32 size)
{
	LCLoadData(SKBuffers[slot], source, size);
	return size;
}

static inline void ProcessSingle(ROMtx matrix, Ptr destination, u32 count, u8 slot, u8 offset, u32 size)
{
	SKN1Vecs16Norms16(matrix, (s16 *)(SKBuffers[slot] + offset), (s16 *)(SKBuffers[slot] + offset), count);
	LCStoreData(destination, SKBuffers[slot], size);
}

static inline u32 LoadDouble(u8 slot, Ptr source, u32 size)
{
	size = Blocks(size);
	LCLoadBlocks(SKBuffers[slot], source, size);
	return size;
}

static inline void ProcessDouble(ROMtx first, ROMtx second, u8 slot, Ptr destination, u32 count, u8 offset, u32 size)
{
	SKN2Vecs16Norms16NoTouch(first, second, (u8 *)SKBuffers[slot + 1],
	                        (s16 *)(SKBuffers[slot] + offset), (s16 *)(SKBuffers[slot] + offset), count);
	LCStoreBlocks(destination, SKBuffers[slot], size);
}

static inline void LoadAccumulate(u8 buffer, Ptr source, u16 *indices, u8 *weights, u32 count)
{
	LCLoadBlocks(SKAccBuffers[buffer][0], source, Blocks(count * 12));
	LCLoadBlocks(SKAccBuffers[buffer][1], indices, Blocks(count * 2));
	LCLoadBlocks(SKAccBuffers[buffer][2], weights, Blocks(count));
}

void SKNIt(Bone **bones, SKNFile *file)
{
	u32 i;
	u32 size;
	u16 sizes[2];
	SKN1List *single;
	SKN2List *dual;
	SKNAccList *accumulate;
	Ptr *buffers;

	StartStats(&SKNStatistics[0]);
	GQRSetup7(file->quantization, 7, file->quantization, 7);

	StartStats(&SKNStatistics[1]);
	if (file->singleCount != 0) {
		size = file->singles[0].offset + file->singles[0].count * 12;
		sizes[0] = LoadSingle(0, file->singles[0].source, size);
		for (i = 0; i < (u32)(file->singleCount - 1); ++i) {
			size = file->singles[i + 1].offset + file->singles[i + 1].count * 12;
			sizes[(i + 1) & 1] = LoadSingle(((i + 1) & 1) * 2, file->singles[i + 1].source, size);
			single = &file->singles[i];
			PSMTXReorder(bones[single->bone]->skinForward, single->matrix);
			LCQueueWait(1);
			ProcessSingle(single->matrix, single->destination, single->count, (i & 1) * 2, single->offset, sizes[i & 1]);
		}
		single = &file->singles[i];
		PSMTXReorder(bones[single->bone]->skinForward, single->matrix);
		ProcessSingle(single->matrix, single->destination, single->count, (i & 1) * 2, single->offset, sizes[i & 1]);
	}
	EndStats(&SKNStatistics[1]);

	StartStats(&SKNStatistics[2]);
	if (file->doubleCount != 0) {
		size = file->doubles[0].offset + file->doubles[0].count * 12;
		sizes[0] = LoadDouble(0, file->doubles[0].source, size);
		LoadDouble(1, (Ptr)file->doubles[0].weights, file->doubles[0].count * 2);
		for (i = 0; i < (u32)(file->doubleCount - 1); ++i) {
			dual = &file->doubles[i];
			size = dual[1].offset + dual[1].count * 12;
			sizes[(i + 1) & 1] = LoadDouble(((i + 1) & 1) * 2, dual[1].source, size);
			LoadDouble(((i + 1) & 1) * 2 + 1, (Ptr)dual[1].weights, dual[1].count * 2);
			PSMTXReorder(bones[dual->bones[0]]->skinForward, dual->matrix[0]);
			PSMTXReorder(bones[dual->bones[1]]->skinForward, dual->matrix[1]);
			LCQueueWait(2);
			ProcessDouble(dual->matrix[0], dual->matrix[1], (i & 1) * 2, dual->destination, dual->count, dual->offset, sizes[i & 1]);
		}
		dual = &file->doubles[i];
		PSMTXReorder(bones[dual->bones[0]]->skinForward, dual->matrix[0]);
		PSMTXReorder(bones[dual->bones[1]]->skinForward, dual->matrix[1]);
		LCQueueWait(0);
		ProcessDouble(dual->matrix[0], dual->matrix[1], (i & 1) * 2, dual->destination, dual->count, dual->offset, sizes[i & 1]);
	}
	EndStats(&SKNStatistics[2]);

	StartStats(&SKNStatistics[3]);
	if (file->accumulateCount != 0) {
		StartStats(&SKNStatistics[4]);
		if (file->clearSize != 0) {
			SKNBzero32B(file->clearBase, (file->clearSize + 31) & 0x07FFFFFF);
		}
		EndStats(&SKNStatistics[4]);

		LoadAccumulate(0, file->accumulates[0].source, file->accumulates[0].indices,
		               file->accumulates[0].weights, file->accumulates[0].count);
		LCQueueWait(0);
		for (i = 0; i < (u32)(file->accumulateCount - 1); ++i) {
			accumulate = &file->accumulates[i];
			LoadAccumulate((i + 1) & 1, accumulate[1].source, accumulate[1].indices,
			               accumulate[1].weights, accumulate[1].count);
			PSMTXReorder(bones[accumulate->bone]->skinForward, accumulate->matrix);
			buffers = SKAccBuffers[(u8)(i & 1)];
			SKNAccVecs16Norms16Iu16(accumulate->matrix, accumulate->count, (s16 *)buffers[0],
			                       (s16 *)accumulate->destination, (u16 *)buffers[1], (u8 *)buffers[2]);
		}
		accumulate = &file->accumulates[i];
		PSMTXReorder(bones[accumulate->bone]->skinForward, accumulate->matrix);
		buffers = SKAccBuffers[(u8)(i & 1)];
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
