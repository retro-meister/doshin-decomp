#ifndef _CHARPIPELINE_ACTOR_H_
#define _CHARPIPELINE_ACTOR_H_

#include <charPipeline/anim.h>
#include <charPipeline/geoPalette.h>
#include <charPipeline/structures/Tree.h>
#include <charPipeline/structures/List.h>

typedef struct Bone {
	u16 id;
	u8 inheritsTransform;
	u8 drawOrder;
	DSBranch branch;
	DisplayObject *display;
	Control restControl;
	Control animControl;
	ANIMState *animation;
	MtxPtr world;
	MtxPtr skinForward;
	MtxPtr skinInverse;
	MtxPtr bindInverse;
	DSLink drawLink;
} Bone;

typedef struct BoneLayout {
	Control *control;
	DSBranch branch;
	u16 geometryId;
	u16 boneId;
	u8 inheritsTransform;
	u8 drawOrder;
} BoneLayout;

typedef struct {
	u32 version;
	u16 id;
	u16 boneCount;
	u32 reserved;
	BoneLayout *root;
	char *geometryName;
	u16 skinId;
	u32 userDataSize;
	Ptr userData;
} ActorLayout;

typedef struct Actor {
	ActorLayout *layout;
	u16 id;
	u16 boneCount;
	DSTree skeleton;
	GEOPalette *geometry;
	DisplayObject *skin;
	Bone **bones;
	Control control;
	Mtx *world;
	Mtx *skinForward;
	Mtx *skinInverse;
	Mtx *bindInverse;
	DSList drawList;
	SKNFile *skinData;
} Actor;

void ACTSetEffectsShader(Actor *actor, DOEffectsShader shader, Ptr data);
void ACTSort(Actor *actor);
Control *ACTGetControl(Actor *actor);
void ACTBuildMatrices(Actor *actor);
void ACTRender(Actor *actor, Mtx view, u32 lightCount, ...);
void ACTRelease(Actor **actor);
void ACTGet(Actor **actor, char *name);
void ACTTick(Actor *actor);
void ACTSetSpeed(Actor *actor, f32 speed);
void ACTSetTime(Actor *actor, f32 time);
void ACTSetAnimation(Actor *actor, ANIMBank *bank, char *name, u16 id, f32 time);
void ACTSetBoneTrack(Bone *bone, ANIMTrack *track, f32 time);
void ACTTickBone(Bone *bone);
void ACTSetBoneSpeed(Bone *bone, f32 speed);
void ACTSetBoneTime(Bone *bone, f32 time);

#endif
