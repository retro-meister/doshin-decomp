#ifndef DOSHIN_DISC_H
#define DOSHIN_DISC_H

#include <charPipeline/actor.h>

#ifdef __cplusplus
extern "C" {
#endif

typedef struct {
	const void *data;
	u32 size;
} DiscFile;

DiscFile PCReadFile(char *name);
ActorLayout *PCDecodeActor(DiscFile file);
GEOPalette *PCDecodeGeometry(DiscFile file);
ANIMBank *PCDecodeAnimation(DiscFile file);
TEXPalette *PCDecodeTexture(DiscFile file);

#ifdef __cplusplus
}
#endif
#endif
