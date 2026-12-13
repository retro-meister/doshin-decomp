#ifndef _CHARPIPELINE_SKNMATH_H_
#define _CHARPIPELINE_SKNMATH_H_

#include <dolphin/mtx.h>

void SKN1Vecs16Norms16(ROMtx matrix, const s16 *source, s16 *destination, u32 count);
void SKN2Vecs16Norms16NoTouch(ROMtx first, ROMtx second, const u8 *weights, const s16 *source, s16 *destination, u32 count);
void SKNAccVecs16Norms16Iu16(ROMtx matrix, u32 count, const s16 *source, s16 *destination, const u16 *indices, const u8 *weights);

#endif
