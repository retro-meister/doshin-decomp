#include <charPipeline/actor.h>
#include <charPipeline/file.h>
#ifdef TARGET_PC
#include "disc.h"
#endif
#include <charPipeline/fileCache.h>
#include <dolphin/os/OSAlloc.h>

static void LoadActorLayout(ActorLayout **layout, char *name);
static void InitActorWithLayout(Actor *actor, ActorLayout *layout);

void ACTSetEffectsShader(Actor *actor, DOEffectsShader shader, Ptr data)
{
	u16 i = 0;

	if (actor->skin != NULL) {
		DOSetEffectsShader(actor->skin, shader, data);
	}
	for (; i < actor->boneCount; ++i) {
		if (actor->bones[i]->display != NULL) {
			DOSetEffectsShader(actor->bones[i]->display, shader, data);
		}
	}
}

#ifndef TARGET_PC
#pragma dont_inline on
#endif
void ACTSort(Actor *actor)
{
	u16 i;
	Bone *cursor;

	actor->drawList.Head = NULL;
	actor->drawList.Tail = NULL;
	for (i = 0; i < actor->boneCount; ++i) {
		if (actor->bones[i]->display != NULL) {
			cursor = (Bone *)actor->drawList.Head;
			while (cursor != NULL) {
				if (cursor->drawOrder > actor->bones[i]->drawOrder) {
					break;
				}
				cursor = (Bone *)cursor->drawLink.Next;
			}
			DSInsertListObject(&actor->drawList, (Ptr)cursor, (Ptr)actor->bones[i]);
		}
	}
}

#ifndef TARGET_PC
#pragma dont_inline reset
#endif

static void FreeActorLayout(Ptr *layout)
{
	OSFree(*layout);
	*layout = NULL;
}

Control *ACTGetControl(Actor *actor)
{
	return &actor->control;
}

void ACTBuildMatrices(Actor *actor)
{
	Mtx actorMatrix, local, rest;
	u16 i;

	CTRLBuildMatrix(&actor->control, actorMatrix);
	for (i = 0; i < actor->boneCount; ++i) {
		Bone *bone = actor->bones[i];
		Bone *parent;

		if (bone->animControl.type != 0) {
			CTRLBuildMatrix(&bone->animControl, local);
			if (!bone->animation->loop) {
				CTRLBuildMatrix(&bone->restControl, rest);
				MTXConcat(rest, local, local);
			}
		} else {
			CTRLBuildMatrix(&bone->restControl, local);
		}
		parent = (Bone *)bone->branch.Parent;
		if (bone->inheritsTransform == 1 && parent != NULL) {
			MTXConcat(parent->world, local, bone->world);
		} else {
			MTXConcat(actorMatrix, local, bone->world);
		}
		if (bone->display != NULL) {
			DOSetWorldMatrix(bone->display, bone->world);
		}
		if (actor->skin != NULL) {
			MTXConcat(bone->world, bone->bindInverse, bone->skinForward);
			if (actor->skin->normals != NULL) {
				MTXInverse(bone->skinForward, local);
				MTXTranspose(local, bone->skinInverse);
			}
		}
	}
	if (actor->skinData != NULL) {
		SKNIt(actor->bones, actor->skinData);
	}
}

static void BuildBoneSkinOrientationMatrix(Bone *bone, Mtx parent)
{
	Mtx local, world;

	while (bone != NULL) {
		Bone *child;

		if (bone->inheritsTransform == 1) {
			CTRLBuildMatrix(&bone->restControl, local);
			MTXConcat(parent, local, world);
			MTXInverse(world, bone->bindInverse);
		} else {
			CTRLBuildInverseMatrix(&bone->restControl, bone->bindInverse);
		}
		if ((child = (Bone *)bone->branch.Children) != NULL) {
			while (child != NULL) {
				Mtx childWorld, childLocal;

				if (child->inheritsTransform == 1) {
					CTRLBuildMatrix(&child->restControl, childLocal);
					MTXConcat(world, childLocal, childWorld);
					MTXInverse(childWorld, child->bindInverse);
				} else {
					CTRLBuildInverseMatrix(&child->restControl, child->bindInverse);
				}
				if (child->branch.Children != NULL) {
					BuildBoneSkinOrientationMatrix((Bone *)child->branch.Children, childWorld);
				}
				child = (Bone *)child->branch.Next;
			}
		}
		bone = (Bone *)bone->branch.Next;
	}
}

void ACTRender(Actor *actor, Mtx view, u32 lightCount, ...)
{
	va_list lights;
	Bone *bone;

	if (actor->skin != NULL) {
		va_start(lights, lightCount);
		if (actor->skinData != NULL) {
			DOVARender(actor->skin, view, lightCount, lights);
		} else {
			DOVARenderSkin(actor->skin, view, actor->skinForward, actor->skinInverse, lightCount, lights);
		}
		va_end(lights);
	}
	for (bone = (Bone *)actor->drawList.Head; bone != NULL; bone = (Bone *)bone->drawLink.Next) {
		va_start(lights, lightCount);
		DOVARender(bone->display, view, lightCount, lights);
		va_end(lights);
	}
}

void ACTRelease(Actor **actor)
{
	u16 i;

	for (i = 0; i < (*actor)->boneCount; ++i) {
		if ((*actor)->bones[i]->display != NULL) {
			DORelease(&(*actor)->bones[i]->display);
		}
		if ((*actor)->bones[i]->animation != NULL) {
			OSFree((*actor)->bones[i]->animation);
			(*actor)->bones[i]->animation = NULL;
		}
		OSFree((*actor)->bones[i]);
	}
	if ((*actor)->skin != NULL) {
		OSFree((*actor)->skinForward);
		OSFree((*actor)->bindInverse);
		if ((*actor)->skin->normals != NULL) {
			OSFree((*actor)->skinInverse);
		}
		DORelease(&(*actor)->skin);
	}
	if ((*actor)->geometry != NULL) {
		GEOReleasePalette(&(*actor)->geometry);
	}
	OSFree((*actor)->world);
	OSFree((*actor)->bones);
	if (DOCacheInitialized) {
		if ((*actor)->layout != NULL) {
			DSReleaseCacheObj(&DODisplayCache, (Ptr)(*actor)->layout);
		}
	} else {
		if ((*actor)->layout != NULL) {
			OSFree((*actor)->layout);
			(*actor)->layout = NULL;
		}
	}
	OSFree(*actor);
	*actor = NULL;
}

void ACTGet(Actor **actor, char *name)
{
	ActorLayout *layout = NULL;

	if (*actor != NULL) {
		ACTRelease(actor);
	}
	*actor = OSAlloc(sizeof(**actor));
	if (DOCacheInitialized) {
		layout = (ActorLayout *)DSGetCacheObj(&DODisplayCache, name);
	}
	if (layout == NULL) {
		LoadActorLayout(&layout, name);
		if (DOCacheInitialized) {
			DSAddCacheNode(&DODisplayCache, name, (Ptr)layout, FreeActorLayout);
			DSGetCacheObj(&DODisplayCache, name);
		}
	}
	InitActorWithLayout(*actor, layout);
}

static void LoadActorLayout(ActorLayout **layout, char *name)
{
#ifdef TARGET_PC
	*layout = PCDecodeActor(PCReadFile(name));
#else
	ActorLayout *loaded = (ActorLayout *)_readFile(name);
	BoneLayout *bone;
	u32 i;
	f32 pad[2];

	if (loaded->version != 0x7B7960) {
		_error("LoadActorLayout: Incompatible version number");
	}
	if (loaded->userDataSize != 0 && loaded->userData != NULL) {
		loaded->userData = (Ptr)((u32)loaded->userData + (u32)loaded);
	}
	if (loaded->root != NULL) {
		loaded->root = (BoneLayout *)((u32)loaded->root + (u32)loaded);
	}
	if (loaded->geometryName != NULL) {
		loaded->geometryName = (Ptr)((u32)loaded->geometryName + (u32)loaded);
	}

	bone = (BoneLayout *)(loaded + 1);
	for (i = 0; i < loaded->boneCount; ++bone, ++i) {
		if (bone->control != NULL) {
			bone->control = (Control *)((u32)loaded + (u32)bone->control);
		}
		if (bone->branch.Prev != NULL) {
			bone->branch.Prev = (Ptr)((u32)loaded + (u32)bone->branch.Prev);
		}
		if (bone->branch.Next != NULL) {
			bone->branch.Next = (Ptr)((u32)loaded + (u32)bone->branch.Next);
		}
		if (bone->branch.Parent != NULL) {
			bone->branch.Parent = (Ptr)((u32)loaded + (u32)bone->branch.Parent);
		}
		if (bone->branch.Children != NULL) {
			bone->branch.Children = (Ptr)((u32)loaded + (u32)bone->branch.Children);
		}
	}
	*layout = loaded;
#endif
}

static void InitBone(Bone *parent, BoneLayout *layout, Actor *actor, u16 *index)
{
	while (layout != NULL) {
		Bone *bone = OSAlloc(sizeof(*bone));

		bone->branch.Children = NULL;
		DSInsertBranchBelow(&actor->skeleton, (Ptr)parent, (Ptr)bone);
		actor->bones[*index] = bone;
		bone->id = layout->boneId;
		bone->inheritsTransform = layout->inheritsTransform;
		bone->drawOrder = layout->drawOrder;
		bone->restControl.type = 0;
		if (layout->control != NULL) {
			bone->restControl = *layout->control;
		}
		bone->display = NULL;
		if (layout->geometryId != 0xFFFF) {
			DOGet(&bone->display, actor->geometry, layout->geometryId, NULL);
		}
		bone->animation = NULL;
		bone->animControl.type = 0;
		bone->world = actor->world[*index];
		MTXIdentity(bone->world);
		if (actor->skin != NULL) {
			bone->skinForward = actor->skinForward[*index];
			MTXIdentity(bone->skinForward);
			bone->bindInverse = actor->bindInverse[*index];
			MTXIdentity(bone->bindInverse);
			if (actor->skin->normals != NULL) {
				bone->skinInverse = actor->skinInverse[*index];
				MTXIdentity(bone->skinInverse);
			} else {
				bone->skinInverse = NULL;
			}
		} else {
			bone->skinForward = NULL;
			bone->bindInverse = NULL;
			bone->skinInverse = NULL;
		}
		++*index;
		if (layout->branch.Children != NULL) {
			InitBone(bone, (BoneLayout *)layout->branch.Children, actor, index);
		}
		layout = (BoneLayout *)layout->branch.Next;
	}
}

static void InitActorWithLayout(Actor *actor, ActorLayout *layout)
{
	u16 index = 0;
	Mtx identity;
	Bone *bone;

	actor->skinData = NULL;
	MTXIdentity(identity);
	actor->id = layout->id;
	actor->layout = layout;
	actor->boneCount = layout->boneCount;
#ifdef TARGET_PC
	Bone sample;
	DSInitTree(&actor->skeleton, (Ptr)&sample, &sample.branch);
	DSInitList(&actor->drawList, (Ptr)&sample, &sample.drawLink);
#else
	DSInitTree(&actor->skeleton, NULL, &((Bone *)0)->branch);
	DSInitList(&actor->drawList, NULL, &((Bone *)0)->drawLink);
#endif
	actor->geometry = NULL;
	if (layout->geometryName != NULL) {
		actor->skinData = GEOGetPalette(&actor->geometry, layout->geometryName);
	}
	actor->bones = OSAlloc(layout->boneCount * sizeof(*actor->bones));
	actor->world = OSAlloc(layout->boneCount * sizeof(*actor->world));
	if (layout->skinId != 0xFFFF) {
		DOGet(&actor->skin, actor->geometry, layout->skinId, NULL);
		DOSetWorldMatrix(actor->skin, identity);
		actor->skinForward = OSAlloc(layout->boneCount * sizeof(*actor->skinForward));
		actor->bindInverse = OSAlloc(layout->boneCount * sizeof(*actor->bindInverse));
		if (actor->skin->normals != NULL) {
			actor->skinInverse = OSAlloc(layout->boneCount * sizeof(*actor->skinInverse));
		} else {
			actor->skinInverse = NULL;
		}
	} else {
		actor->skin = NULL;
		actor->skinForward = NULL;
		actor->bindInverse = NULL;
		actor->skinInverse = NULL;
	}
	actor->control.type = 0;
	if (layout->root != NULL) {
		InitBone(NULL, layout->root, actor, &index);
	}
	if (index != actor->boneCount) {
		_error("Incorrect number of bones in actor");
	}
	if (actor->skin != NULL) {
		for (bone = (Bone *)actor->skeleton.Root; bone != NULL; bone = (Bone *)bone->branch.Next) {
			Mtx world, local;

			if (bone->inheritsTransform == 1) {
				CTRLBuildMatrix(&bone->restControl, local);
				MTXConcat(identity, local, world);
				MTXInverse(world, bone->bindInverse);
			} else {
				CTRLBuildInverseMatrix(&bone->restControl, bone->bindInverse);
			}
			if (bone->branch.Children != NULL) {
				BuildBoneSkinOrientationMatrix((Bone *)bone->branch.Children, world);
			}
		}
	}
	ACTSort(actor);
}
