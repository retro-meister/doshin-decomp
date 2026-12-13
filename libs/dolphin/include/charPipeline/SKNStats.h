#ifndef _CHARPIPELINE_SKNSTATS_H_
#define _CHARPIPELINE_SKNSTATS_H_

#include <dolphin/types.h>

typedef struct {
	u32 counters[4][2];
	u32 cycles;
	u32 loadStores;
	u32 missCycles;
	u32 instructions;
	u32 hits;
} SKNStat;

extern char *StatNames[6];
extern SKNStat SKNStatistics[6];

void SKNPrintStats(void);

#endif
