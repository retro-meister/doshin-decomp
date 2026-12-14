#include "game_sections.h"
#include <stdint.h>

static uint32_t next = 1;

int doshin_rand(void)
{
	next = next * 1103515245u + 12345u;
	return (int)((next >> 16) & 0x7fff);
}

void doshin_srand(unsigned int seed) { next = seed; }
