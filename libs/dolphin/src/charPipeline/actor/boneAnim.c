#include <charPipeline/actor.h>
#include <dolphin/os/OSAlloc.h>

static inline void AllocAnimation(ANIMState **animation)
{
	*animation = OSAlloc(sizeof(**animation));
	(*animation)->time = 0.0f;
	(*animation)->speed = 1.0f;
	(*animation)->track = NULL;
	(*animation)->control = NULL;
	(*animation)->loop = 0;
}

void ACTSetBoneTrack(Bone *bone, ANIMTrack *track, f32 time)
{
	u8 type;
	f32 w, z, y, x;

	if (track != NULL) {
		if (bone->animation == NULL) {
			AllocAnimation(&bone->animation);
		}
		ANIMBind(bone->animation, &bone->animControl, track, time);
		type = bone->restControl.type;
		if ((type & CTRL_TRANSLATION) && !(track->type & ANIM_TRANSLATION)) {
			CTRLGetTranslation(&bone->restControl, &x, &y, &z);
			CTRLSetTranslation(&bone->animControl, x, y, z);
		}
		if ((type & CTRL_SCALE) && !(track->type & ANIM_SCALE)) {
			CTRLGetScale(&bone->restControl, &x, &y, &z);
			CTRLSetScale(&bone->animControl, x, y, z);
		}
		if ((type & CTRL_ROTATION) && !(track->type & ANIM_ROTATION)) {
			CTRLGetRotation(&bone->restControl, &x, &y, &z);
			CTRLSetRotation(&bone->animControl, x, y, z);
		} else if ((type & CTRL_QUAT) && !(track->type & ANIM_QUAT)) {
			CTRLGetQuat(&bone->restControl, &x, &y, &z, &w);
			CTRLSetQuat(&bone->animControl, x, y, z, w);
		}
	}
}

void ACTTickBone(Bone *bone)
{
	ANIMTick(bone->animation);
}

void ACTSetBoneSpeed(Bone *bone, f32 speed)
{
	ANIMSetSpeed(bone->animation, speed);
}

void ACTSetBoneTime(Bone *bone, f32 time)
{
	ANIMSetTime(bone->animation, time);
}
