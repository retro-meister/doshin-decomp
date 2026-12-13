#ifndef _CHARPIPELINE_ACTOR_H_
#define _CHARPIPELINE_ACTOR_H_

#include <charPipeline/anim.h>
#include <charPipeline/structures/Tree.h>

typedef struct DisplayObject DisplayObject;

typedef struct Bone {
	u16 id;
	u8 reserved[22];
	Control restControl;
	Control animControl;
	ANIMState *animation;
} Bone;

typedef struct Actor {
	u8 reserved[6];
	u16 boneCount;
	u8 reserved2[16];
	Bone **bones;
} Actor;

void ACTTick(Actor *actor);
void ACTSetSpeed(Actor *actor, f32 speed);
void ACTSetTime(Actor *actor, f32 time);
void ACTSetAnimation(Actor *actor, ANIMBank *bank, char *name, u16 id, f32 time);
void ACTSetBoneTrack(Bone *bone, ANIMTrack *track, f32 time);
void ACTTickBone(Bone *bone);
void ACTSetBoneSpeed(Bone *bone, f32 speed);
void ACTSetBoneTime(Bone *bone, f32 time);

#endif
