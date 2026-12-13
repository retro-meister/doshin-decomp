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

static inline void UnpackAnimBank(ANIMBank *loaded)
{
	ANIMSequence *sequences;
	ANIMTrack *tracks;
	Ptr record;
	u32 i;
	ANIMKeyFrame *frames;

	if (loaded->version != 0x7B7960) {
		_error("ANIMGet: Incompatible version number");
	}
	if (loaded->userDataSize != 0 && loaded->userData != NULL) {
		loaded->userData = (Ptr)((u32)loaded->userData + (u32)loaded);
	}
	sequences = (ANIMSequence *)(loaded + 1);
	tracks = (ANIMTrack *)(sequences + loaded->sequenceCount);
	frames = (ANIMKeyFrame *)(tracks + loaded->trackCount);
	loaded->sequences = (ANIMSequence *)((u32)loaded->sequences + (u32)loaded);
	for (record = (Ptr)sequences, i = 0; i < loaded->sequenceCount; ++i, record += sizeof(ANIMSequence)) {
		((ANIMSequence *)record)->name = (Ptr)loaded + (u32)((ANIMSequence *)record)->name;
		((ANIMSequence *)record)->tracks = (ANIMTrack *)((Ptr)loaded + (u32)((ANIMSequence *)record)->tracks);
	}
	for (record = (Ptr)tracks, i = 0; i < loaded->trackCount; ++i, record += sizeof(ANIMTrack)) {
		((ANIMTrack *)record)->frames = (ANIMKeyFrame *)((Ptr)loaded + (u32)((ANIMTrack *)record)->frames);
	}
	for (record = (Ptr)frames, i = 0; i < loaded->frameCount; ++i, record += sizeof(ANIMKeyFrame)) {
		((ANIMKeyFrame *)record)->value = (Ptr)loaded + (u32)((ANIMKeyFrame *)record)->value;
		((ANIMKeyFrame *)record)->tangent = (Ptr)loaded + (u32)((ANIMKeyFrame *)record)->tangent;
	}
}

void ANIMGet(ANIMBank **bank, char *name)
{
	ANIMBank *loaded = (ANIMBank *)_readFile(name);

	UnpackAnimBank(loaded);
	*bank = loaded;
}
