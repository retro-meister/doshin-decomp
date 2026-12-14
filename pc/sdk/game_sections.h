#ifndef DOSHIN_GAME_SECTIONS_H
#define DOSHIN_GAME_SECTIONS_H

#ifdef __cplusplus
#include <cstdlib>
extern "C" {
#else
#include <stdlib.h>
#endif
int doshin_rand(void);
void doshin_srand(unsigned int seed);
#ifdef __cplusplus
}
#endif
#define rand doshin_rand
#define srand doshin_srand

#if defined(__clang__)
#if defined(__APPLE__)
#pragma clang section data = "__DATA,__dsh_data" bss = "__DATA,__dsh_bss,zerofill"
#elif defined(_WIN32)
#pragma clang section data = ".dshdata" bss = ".dshbss"
#else
#pragma clang section data = "dsh_data" bss = "dsh_bss"
#endif
#elif defined(_MSC_VER)
#pragma data_seg(".dshdata")
#pragma bss_seg(".dshbss")
#endif

#endif
