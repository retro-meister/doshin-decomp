#include <charPipeline/GQRSetup.h>
#include <dolphin/base/PPCArch.h>

static asm void __MTGQR6(register u32 value)
{
	nofralloc
	mtspr GQR6, value
	blr
}

static asm void __MTGQR7(register u32 value)
{
	nofralloc
	mtspr GQR7, value
	blr
}

void GQRSetup7(u32 loadScale, u32 loadType, u32 storeScale, u32 storeType)
{
	__MTGQR7((((loadScale << 8) + loadType) << 16) | ((storeScale << 8) + storeType));
}

void GQRSetup6(u32 loadScale, u32 loadType, u32 storeScale, u32 storeType)
{
	__MTGQR6((((loadScale << 8) + loadType) << 16) | ((storeScale << 8) + storeType));
}
