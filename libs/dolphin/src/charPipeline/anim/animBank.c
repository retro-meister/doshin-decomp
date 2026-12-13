#include <charPipeline/anim.h>
#include <charPipeline/file.h>
#include <charPipeline/structures/dolphinString.h>
#include <dolphin/os/OSAlloc.h>

void ANIMGetKeyFrameFromTrack(ANIMTrack *track, f32 time, ANIMKeyFrame **current, ANIMKeyFrame **next)
{
	u16 i;

	for (i = 0; i < track->frameCount; ++i) {
		if (track->frames[i].time <= time) {
			if (i < track->frameCount - 1) {
				if (track->frames[i + 1].time > time) {
					if (current != NULL) {
						*current = &track->frames[i];
					}
					if (next != NULL) {
						*next = &track->frames[i + 1];
					}
					return;
				}
			} else {
				if (current != NULL) {
					*current = &track->frames[i];
				}
				if (next != NULL) {
					*next = track->frames;
				}
				return;
			}
		}
	}
}

ANIMTrack *ANIMGetTrackFromSeq(ANIMSequence *seq, u16 id)
{
	u32 i;

	for (i = 0; i < seq->trackCount; ++i) {
		if (id == seq->tracks[i].id) {
			return &seq->tracks[i];
		}
	}
	return NULL;
}

ANIMSequence *ANIMGetSequence(ANIMBank *bank, char *name, u16 id)
{
	u32 i;

	if (name != NULL) {
		for (i = 0; i < bank->sequenceCount; ++i) {
			if (Strcmp(bank->sequences[i].name, name) == 0) {
				return &bank->sequences[i];
			}
		}
	} else {
		return &bank->sequences[id];
	}
	return NULL;
}

void ANIMRelease(ANIMBank **bank)
{
	OSFree(*bank);
	*bank = NULL;
}

void ANIMGet(ANIMBank **bank, char *name)
{
	ANIMBank *loaded = (ANIMBank *)_readFile(name);
	ANIMSequence *sequence;
	ANIMTrack *track;
	ANIMKeyFrame *frame;
	u32 i;

	if (loaded->version != 0x7B7960) {
		_error("ANIMGet: Incompatible version number");
	}
	if (loaded->userDataSize != 0 && loaded->userData != NULL) {
		loaded->userData = (Ptr)loaded + (u32)loaded->userData;
	}
	loaded->sequences = (ANIMSequence *)((u32)loaded->sequences + (Ptr)loaded);
	sequence = (ANIMSequence *)(loaded + 1);
	track = (ANIMTrack *)(sequence + loaded->sequenceCount);
	frame = (ANIMKeyFrame *)(track + loaded->trackCount);
	for (i = 0; i < loaded->sequenceCount; ++i, ++sequence) {
		sequence->name = (Ptr)loaded + (u32)sequence->name;
		sequence->tracks = (ANIMTrack *)((Ptr)loaded + (u32)sequence->tracks);
	}
	for (i = 0; i < loaded->trackCount; ++i, ++track) {
		track->frames = (ANIMKeyFrame *)((Ptr)loaded + (u32)track->frames);
	}
	for (i = 0; i < loaded->frameCount; ++i, ++frame) {
		frame->value = (Ptr)loaded + (u32)frame->value;
		frame->tangent = (Ptr)loaded + (u32)frame->tangent;
	}
	*bank = loaded;
}
