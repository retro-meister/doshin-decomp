#ifndef _CHARPIPELINE_ANIM_H_
#define _CHARPIPELINE_ANIM_H_

#include <charPipeline/control.h>

enum {
	ANIM_TRANSLATION = 1,
	ANIM_SCALE = 2,
	ANIM_ROTATION = 4,
	ANIM_QUAT = 8,
	ANIM_MATRIX = 16,
};

typedef struct {
	f32 time;
	Ptr value;
	Ptr tangent;
} ANIMKeyFrame;

typedef struct {
	f32 duration;
	ANIMKeyFrame *frames;
	u16 frameCount;
	u16 id;
	u8 quantization;
	u8 type;
	u8 interpolation;
	u8 loop;
} ANIMTrack;

typedef struct {
	char *name;
	ANIMTrack *tracks;
	u16 trackCount;
} ANIMSequence;

typedef struct {
	u32 version;
	ANIMSequence *sequences;
	u16 id;
	u16 sequenceCount;
	u16 trackCount;
	u16 frameCount;
	u32 userDataSize;
	Ptr userData;
} ANIMBank;

typedef struct {
	f32 time;
	f32 speed;
	ANIMTrack *track;
	Control *control;
	u8 loop;
} ANIMState;

void ANIMGetKeyFrameFromTrack(ANIMTrack *track, f32 time, ANIMKeyFrame **current, ANIMKeyFrame **next);
ANIMTrack *ANIMGetTrackFromSeq(ANIMSequence *seq, u16 id);
ANIMSequence *ANIMGetSequence(ANIMBank *bank, char *name, u16 id);
void ANIMRelease(ANIMBank **bank);
void ANIMGet(ANIMBank **bank, char *name);
void ANIMBind(ANIMState *state, Control *control, ANIMTrack *track, f32 time);
void ANIMSetTime(ANIMState *state, f32 time);
void ANIMSetSpeed(ANIMState *state, f32 speed);
void ANIMTick(ANIMState *state);

#endif
