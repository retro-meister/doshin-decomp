#ifndef _CHARPIPELINE_SKNCONTROL_H_
#define _CHARPIPELINE_SKNCONTROL_H_

#include <dolphin/mtx.h>

typedef struct {
	ROMtx matrix;
	Ptr source;
	Ptr destination;
	u16 bone;
	u16 count;
	u8 offset;
} SKN1List;

typedef struct {
	ROMtx matrix[2];
	Ptr source;
	u8 *weights;
	Ptr destination;
	u16 bones[2];
	u16 count;
	u8 offset;
} SKN2List;

typedef struct {
	ROMtx matrix;
	Ptr source;
	u16 *indices;
	Ptr destination;
	u8 *weights;
	u16 bone;
	u16 count;
} SKNAccList;

typedef struct {
	u16 singleCount;
	u16 doubleCount;
	u16 accumulateCount;
	u8 quantization;
	SKN1List *singles;
	SKN2List *doubles;
	SKNAccList *accumulates;
	Ptr clearBase;
	u32 clearSize;
	u16 *flushIndices;
	u32 flushCount;
} SKNFile;

typedef struct {
	s16 *source;
	u16 *indices;
	u8 *weights;
} SKNAccBuffers;

extern SKNAccBuffers SKAccBuffers[2];
extern Ptr SKBuffers[4];

void SKNBzero32B(void *data, u32 size);
void SKNInit(void);
struct Bone;
void SKNIt(struct Bone **bones, SKNFile *file);

#endif
