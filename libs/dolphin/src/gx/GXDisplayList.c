#include <string.h>

#include <dolphin/gx.h>
#include <dolphin/os.h>
#include <macros.h>

#include "__gx.h"

static struct __GXFifoObj DisplayListFifo;
static GXFifoObj* OldCPUFifo;
static struct __GXData_struct __savedGXdata;

void GXBeginDisplayList(void* list, u32 size)
{
	GXFifoObj* cpuFifo = GXGetCPUFifo();

	CHECK_GXBEGIN(0x7C, "GXBeginDisplayList");
	ASSERTMSGLINE(0x7D, !gx->inDispList, "GXBeginDisplayList: display list already in progress");
	ASSERTMSGLINE(0x7E, (size & 0x1F) == 0, "GXBeginDisplayList: size is not 32 byte aligned");
	ASSERTMSGLINE(0x7F, ((u32)list & 0x1F) == 0, "GXBeginDisplayList: list is not 32 byte aligned");
	if (gx->dirtyState != 0) {
		__GXSetDirtyState();
	}
	if (gx->dlSaveContext != 0) {
		memcpy(&__savedGXdata, gx, sizeof(__savedGXdata));
	}
	DisplayListFifo.base = (u8*)list;
	DisplayListFifo.top = (u8*)list + size - 4;
	DisplayListFifo.size = size;
	DisplayListFifo.count = 0;
	DisplayListFifo.rdPtr = list;
	DisplayListFifo.wrPtr = list;
	gx->inDispList = 1;
	GXSaveCPUFifo(cpuFifo);
	OldCPUFifo = cpuFifo;
	GXSetCPUFifo((GXFifoObj*)&DisplayListFifo);
}

u32 GXEndDisplayList(void)
{
	u32 ov;
	u32 reg;
	BOOL enabled;
	u32 cpenable;
#if !DEBUG
	u8 unused[4]; // Preserve the SDK stack frame size.
#endif

	CHECK_GXBEGIN(0xB5, "GXEndDisplayList");
	ASSERTMSGLINE(0xB6, gx->inDispList == TRUE, "GXEndDisplayList: no display list in progress");
	if (gx->dirtyState != 0) {
		__GXSetDirtyState();
	}
	reg = __piReg[5];
	ov = (reg >> 26) & 1;
	__GXSaveCPUFifoAux(&DisplayListFifo);
	ASSERTMSGLINE(0xC3, !ov, "GXEndDisplayList: display list commands overflowed buffer");
	GXSetCPUFifo(OldCPUFifo);
	if (gx->dlSaveContext != 0) {
		enabled = OSDisableInterrupts();
		cpenable = gx->cpEnable;
		memcpy(gx, &__savedGXdata, sizeof(*gx));
		gx->cpEnable = cpenable;
		OSRestoreInterrupts(enabled);
	}
	gx->inDispList = 0;
	if (!ov) {
		return DisplayListFifo.count;
	}
	return 0;
}

void GXCallDisplayList(void* list, u32 nbytes)
{
	CHECK_GXBEGIN(0xEC, "GXCallDisplayList");

	if (gx->dirtyState != 0) {
		__GXSetDirtyState();
	}

	if (*(u32*)&gx->vNum == 0) { // checks both vNum and bpSent
		__GXSendFlushPrim();
	}
	GX_WRITE_U8(0x40);
	GX_WRITE_U32(list);
	GX_WRITE_U32(nbytes);
}
