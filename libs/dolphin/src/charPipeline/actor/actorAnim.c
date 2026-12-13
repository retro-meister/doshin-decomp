#include <charPipeline/actor.h>

void ACTTick(Actor *actor)
{
	u16 i;

	for (i = 0; i < actor->boneCount; ++i) {
		ACTTickBone(actor->bones[i]);
	}
}

void ACTSetSpeed(Actor *actor, f32 speed)
{
	u16 i;

	for (i = 0; i < actor->boneCount; ++i) {
		ACTSetBoneSpeed(actor->bones[i], speed);
	}
}

void ACTSetTime(Actor *actor, f32 time)
{
	u16 i;

	for (i = 0; i < actor->boneCount; ++i) {
		ACTSetBoneTime(actor->bones[i], time);
	}
}

void ACTSetAnimation(Actor *actor, ANIMBank *bank, char *name, u16 id, f32 time)
{
	u16 i;
	ANIMSequence *sequence = ANIMGetSequence(bank, name, id);

	for (i = 0; i < actor->boneCount; ++i) {
		ANIMTrack *track = ANIMGetTrackFromSeq(sequence, actor->bones[i]->id);
		ACTSetBoneTrack(actor->bones[i], track, time);
	}
}
