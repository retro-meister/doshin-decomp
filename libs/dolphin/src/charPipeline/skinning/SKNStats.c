#include <charPipeline/SKNStats.h>
#include <dolphin/os.h>

char *StatNames[6] = {
	"SKN OUTER LOOP ",
	"SKN SK1 ",
	"SKN SK2 ",
	"SKN SKACC ",
	"SKN_BZERO ",
	"SKN_FLUSH ",
};

SKNStat SKNStatistics[6];

void SKNPrintStats(void)
{
	u32 i;
	f32 pad[2];

	OSReport("PMC counts\n");
	i = 0;
	do {
		OSReport("%s (%9d hits)\n", StatNames[i], SKNStatistics[i].hits);
		OSReport("   cycles\t%9d\t avg %9d\t frame pct %2.2f\n",
		         SKNStatistics[i].cycles, SKNStatistics[i].cycles / SKNStatistics[i].hits,
		         (100.0f * SKNStatistics[i].cycles / SKNStatistics[i].hits) / 6750000.0f);
		OSReport("   loadStores\t%9d\t avg %9d\n",
		         SKNStatistics[i].loadStores, SKNStatistics[i].loadStores / SKNStatistics[i].hits);
		OSReport("   missCycles\t%9d\t avg %9d pct %2.2f\n",
		         SKNStatistics[i].missCycles, SKNStatistics[i].missCycles / SKNStatistics[i].hits,
		         100.0f * SKNStatistics[i].missCycles / SKNStatistics[i].cycles);
		OSReport("   instructions\t%9d\t avg %9d\n",
		         SKNStatistics[i].instructions, SKNStatistics[i].instructions / SKNStatistics[i].hits);
		++i;
	} while (i < 6);
}
