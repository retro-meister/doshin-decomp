#include <charPipeline/GQRSetup.h>
#include <charPipeline/SKNControl.h>
#include <dolphin/base/PPCArch.h>
#include <dolphin/os/OSCache.h>

#pragma force_active on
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
#pragma force_active reset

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

Ptr SKAccBuffers[2][3];
Ptr SKBuffers[2][2];

void SKNInit(void)
{
	Ptr lockedCache = (Ptr)0xE0000000;

	if ((PPCMfhid2() & 0x10000000) == 0) {
		DCInvalidateRange(lockedCache, 16384);
		LCEnable();
	}
	SKBuffers[0][0] = lockedCache;
	SKBuffers[0][1] = lockedCache + 4096;
	SKBuffers[1][0] = lockedCache + 8192;
	SKBuffers[1][1] = lockedCache + 12288;
	SKAccBuffers[0][0] = lockedCache;
	SKAccBuffers[0][1] = lockedCache + 4096;
	SKAccBuffers[0][2] = lockedCache + 6144;
	SKAccBuffers[1][0] = lockedCache + 8192;
	SKAccBuffers[1][1] = lockedCache + 12288;
	SKAccBuffers[1][2] = lockedCache + 14336;
	GQRSetup6(8, 4, 8, 4);
}
