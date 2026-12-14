#include <charPipeline/GQRSetup.h>
#include <charPipeline/SKNControl.h>
#include <charPipeline/SKNMath.h>
#include <charPipeline/SKNStats.h>
#include <charPipeline/actor.h>
#include <dolphin/base/PPCArch.h>
#include <dolphin/os/OSCache.h>

#define SKN_START_STATS(n)                                \
	PPCMtmmcr1(0);                                        \
	PPCMtmmcr0(0);                                        \
	SKNStatistics[n].counters[0][0] = PPCMfpmc4();        \
	SKNStatistics[n].counters[2][0] = PPCMfpmc3();        \
	SKNStatistics[n].counters[1][0] = PPCMfpmc2();        \
	SKNStatistics[n].counters[3][0] = PPCMfpmc1();        \
	PPCMtmmcr0(139);                                      \
	PPCMtmmcr1(0x78400000);

#define SKN_END_STATS(n)                                                                                    \
	PPCMtmmcr1(0);                                                                                          \
	PPCMtmmcr0(0);                                                                                          \
	SKNStatistics[n].hits++;                                                                                \
	SKNStatistics[n].counters[0][1] = PPCMfpmc4();                                                          \
	SKNStatistics[n].counters[2][1] = PPCMfpmc3();                                                          \
	SKNStatistics[n].counters[1][1] = PPCMfpmc2();                                                          \
	SKNStatistics[n].counters[3][1] = PPCMfpmc1();                                                          \
	SKNStatistics[n].cycles += SKNStatistics[n].counters[0][1] - SKNStatistics[n].counters[0][0];           \
	SKNStatistics[n].missCycles += SKNStatistics[n].counters[2][1] - SKNStatistics[n].counters[2][0];       \
	SKNStatistics[n].loadStores += SKNStatistics[n].counters[1][1] - SKNStatistics[n].counters[1][0];       \
	SKNStatistics[n].instructions += SKNStatistics[n].counters[3][1] - SKNStatistics[n].counters[3][0];     \
	PPCMtmmcr0(139);                                                                                        \
	PPCMtmmcr1(0x78400000);

Ptr SKBuffers[4];
SKNAccBuffers SKAccBuffers[2];
static u32 Frames;

static inline void SKNLCAccTouchData(u8 buffer, s16 *source, u16 *indices, u8 *weights, u32 count)
{
	u32 size = ((count * 3 * 2 * 2) + 31) >> 5;

	LCLoadBlocks(SKAccBuffers[buffer].source, source, size);
	size = ((count * 2) + 31) >> 5;
	LCLoadBlocks(SKAccBuffers[buffer].indices, indices, size);
	LCLoadBlocks(SKAccBuffers[buffer].weights, weights, (count + 31) >> 5);
}

static inline void SKNLC2Vecs16Norms16(ROMtx m0, ROMtx m1, u8 buffer, Ptr destination, u32 count, u8 offset, u32 size)
{
	SKN2Vecs16Norms16NoTouch(m0, m1, (u8 *)SKBuffers[buffer + 1], (s16 *)((u32)SKBuffers[buffer] + offset),
	                        (s16 *)((u32)SKBuffers[buffer] + offset), count);
	LCStoreBlocks(destination, SKBuffers[buffer], size);
}

static inline u32 SKNLC2TouchData(u8 buffer, void *data, u32 size)
{
	size = (size + 31 >> 5);
	LCLoadBlocks(SKBuffers[buffer], data, size);
	return size;
}

static inline void SKNLC1Vecs16Norms16(ROMtx m, Ptr destination, u32 count, u8 buffer, u8 offset, u32 size)
{
	SKN1Vecs16Norms16(m, (s16 *)((u32)SKBuffers[buffer] + offset), (s16 *)((u32)SKBuffers[buffer] + offset), count);
	LCStoreData(destination, SKBuffers[buffer], size);
}

static inline u32 SKNLCTouchData(u8 buffer, void *data, u32 size)
{
	LCLoadData(SKBuffers[buffer], data, size);
	return size;
}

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

void SKNIt(Bone **bones, SKNFile *file)
{
	u32 i;
	u32 size;
	u16 blocks[2];
	SKN1List *single;
	SKN2List *dual;
	SKNAccList *accumulate;

	SKN_START_STATS(0)
	GQRSetup7(file->quantization, 7, file->quantization, 7);
	SKN_START_STATS(1)

	if (file->singleCount != 0) {
		size = file->singles[0].offset + file->singles[0].count * 12;
		blocks[0] = SKNLCTouchData(0, file->singles->source, size);
		for (i = 0; i < (file->singleCount - 1); i++) {
			size = file->singles[i + 1].offset + file->singles[i + 1].count * 12;
			blocks[((i + 1) & 1)] = SKNLCTouchData(((i + 1) & 1) * 2, file->singles[i + 1].source, size);
			single = &file->singles[i];
			PSMTXReorder(bones[single->bone]->skinForward, single->matrix);
			LCQueueWait(1);
			SKNLC1Vecs16Norms16(single->matrix, single->destination, single->count, (i & 1) * 2, single->offset, blocks[i & 1]);
		}
		single = &file->singles[i];
		PSMTXReorder(bones[single->bone]->skinForward, single->matrix);
		SKNLC1Vecs16Norms16(single->matrix, single->destination, single->count, (i & 1) * 2, single->offset, blocks[i & 1]);
	}
	SKN_END_STATS(1)
	SKN_START_STATS(2)

	if (file->doubleCount > 0) {
		size = file->doubles[0].offset + file->doubles[0].count * 12;
		blocks[0] = SKNLC2TouchData(0, file->doubles[0].source, size);
		SKNLC2TouchData(1, file->doubles[0].weights, file->doubles[0].count * 2);
		for (i = 0; i < (file->doubleCount - 1); i++) {
			dual = &file->doubles[i];
			size = file->doubles[i + 1].offset + file->doubles[i + 1].count * 12;
			blocks[(i + 1) % 2] = SKNLC2TouchData((u8)(((i + 1) % 2) * 2), file->doubles[i + 1].source, size);
			SKNLC2TouchData((u8)(((i + 1) % 2) * 2) + 1, file->doubles[i + 1].weights, file->doubles[i + 1].count * 2);
			PSMTXReorder(bones[dual->bones[0]]->skinForward, dual->matrix[0]);
			PSMTXReorder(bones[dual->bones[1]]->skinForward, dual->matrix[1]);
			LCQueueWait(2);
			SKNLC2Vecs16Norms16(dual->matrix[0], dual->matrix[1], (i & 1) * 2, dual->destination, dual->count, dual->offset, blocks[i & 1]);
		}
		dual = &file->doubles[i];
		PSMTXReorder(bones[dual->bones[0]]->skinForward, dual->matrix[0]);
		PSMTXReorder(bones[dual->bones[1]]->skinForward, dual->matrix[1]);
		LCQueueWait(0);
		SKNLC2Vecs16Norms16(dual->matrix[0], dual->matrix[1], (i & 1) * 2, dual->destination, dual->count, dual->offset, blocks[i & 1]);
	}
	SKN_END_STATS(2)
	SKN_START_STATS(3)

	if (file->accumulateCount > 0) {
		SKN_START_STATS(4)
		if (file->clearSize) {
			SKNBzero32B(file->clearBase, ((file->clearSize + 31) << 5) >> 5U);
		}
		SKN_END_STATS(4)
		SKNLCAccTouchData(0, (s16 *)file->accumulates[0].source, file->accumulates[0].indices, file->accumulates[0].weights,
		                  file->accumulates[0].count);
		LCQueueWait(0);
		for (i = 0; i < (file->accumulateCount - 1); i++) {
			SKNLCAccTouchData((u8)((i + 1) % 2), (s16 *)file->accumulates[i + 1].source, file->accumulates[i + 1].indices,
			                  file->accumulates[i + 1].weights, file->accumulates[i + 1].count);
			accumulate = &file->accumulates[i];
			PSMTXReorder(bones[accumulate->bone]->skinForward, accumulate->matrix);
			SKNAccVecs16Norms16Iu16(accumulate->matrix, accumulate->count, SKAccBuffers[(u8)(i % 2)].source,
			                       (s16 *)accumulate->destination, SKAccBuffers[(u8)(i % 2)].indices,
			                       SKAccBuffers[(u8)(i % 2)].weights);
		}
		accumulate = &file->accumulates[i];
		PSMTXReorder(bones[accumulate->bone]->skinForward, accumulate->matrix);
		SKNAccVecs16Norms16Iu16(accumulate->matrix, accumulate->count, SKAccBuffers[(u8)(i % 2)].source,
		                       (s16 *)accumulate->destination, SKAccBuffers[(u8)(i % 2)].indices,
		                       SKAccBuffers[(u8)(i % 2)].weights);
		SKN_END_STATS(3)
		SKN_START_STATS(5)
		DCStoreRange(file->clearBase, (file->clearSize + 31) << 5 >> 5);
		if (file->flushCount) {
			SKNFlushByIndex(file->flushIndices, file->flushCount, file->accumulates[0].destination);
		}
		SKN_END_STATS(5)
	}
	SKN_END_STATS(0)
	if (Frames++ == 666) {
		SKNPrintStats();
	}
}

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
	SKAccBuffers[0].source = (s16 *)0xE0000000;
	SKAccBuffers[0].indices = (u16 *)(0xE0000000 + 4096);
	SKAccBuffers[0].weights = (u8 *)(0xE0000000 + 6144);
	SKAccBuffers[1].source = (s16 *)(0xE0000000 + 8192);
	SKAccBuffers[1].indices = (u16 *)(0xE0000000 + 12288);
	SKAccBuffers[1].weights = (u8 *)(0xE0000000 + 14336);
	GQRSetup6(8, 4, 8, 4);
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
