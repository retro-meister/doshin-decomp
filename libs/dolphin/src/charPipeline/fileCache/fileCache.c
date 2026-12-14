#include <charPipeline/fileCache.h>
#include <charPipeline/structures/dolphinString.h>
#include <dolphin/os/OSAlloc.h>
#ifdef TARGET_PC
#include <string.h>
#endif

DSCache DODisplayCache;
u8 DOCacheInitialized;

static inline void DSInitCache(DSCachePtr cache)
{
	DSCacheNode node;

	cache->PurgeFlag = DS_AUTO_PURGE;
	DSInitList(&cache->CacheNodeList, (Ptr)&node, &node.Link);
}

void CSHInitDisplayCache(void)
{
	DSInitCache(&DODisplayCache);
	DOCacheInitialized = 1;
}

static inline DSCacheNodePtr FindCacheData(DSCachePtr cache, Ptr data)
{
	DSCacheNodePtr node = (DSCacheNodePtr)cache->CacheNodeList.Head;

	if (data != NULL) {
		while (node != NULL) {
			if (data == node->Data) {
				return node;
			}
			node = (DSCacheNodePtr)node->Link.Next;
		}
	}
	return NULL;
}

static inline void FreeCacheNode(DSCacheNodePtr node)
{
	if (node != NULL) {
		if (node->Free != NULL) {
			node->Free(&node->Data);
		}
		OSFree(node->Name);
		OSFree(node);
	}
}

void DSReleaseCacheObj(DSCachePtr cache, Ptr data)
{
	DSCacheNodePtr node = FindCacheData(cache, data);

	if (node != NULL) {
		if (node->ReferenceCount != 0) {
			node->ReferenceCount--;
		}
		if (node->ReferenceCount == 0 && cache->PurgeFlag == DS_AUTO_PURGE) {
			DSRemoveListObject(&cache->CacheNodeList, (Ptr)node);
			FreeCacheNode(node);
		}
	}
}

static inline DSCacheNodePtr FindCacheName(DSCachePtr cache, char *name)
{
	DSCacheNodePtr node = (DSCacheNodePtr)cache->CacheNodeList.Head;

	if (name != NULL) {
		while (node != NULL) {
#ifdef TARGET_PC
			if (strcmp(name, node->Name) == 0) {
#else
			if (Strcmp(name, node->Name) == 0) {
#endif
				return node;
			}
			node = (DSCacheNodePtr)node->Link.Next;
		}
	}
	return NULL;
}

Ptr DSGetCacheObj(DSCachePtr cache, char *name)
{
	DSCacheNodePtr node = FindCacheName(cache, name);

	if (node != NULL) {
		node->ReferenceCount++;
		return node->Data;
	}
	return NULL;
}

static inline u8 AllocCacheNode(DSCacheNodePtr *node, char *name)
{
	*node = OSAlloc(sizeof(**node));
	if (*node == NULL) {
		return 0;
	}
	(*node)->Name = OSAlloc(Strlen(name) + 1);
	if ((*node)->Name == NULL) {
		return 0;
	}
	return 1;
}

DSCacheNodePtr DSAddCacheNode(DSCachePtr cache, char *name, Ptr data, void (*freeFunc)(Ptr *))
{
	DSCacheNodePtr node;

	if (!AllocCacheNode(&node, name)) {
		return NULL;
	}
#ifdef TARGET_PC
	memcpy(node->Name, name, strlen(name) + 1);
#else
	Strcpy(node->Name, name);
#endif
	node->Data = data;
	node->Free = freeFunc;
	node->ReferenceCount = 0;
	DSInsertListObject(&cache->CacheNodeList, NULL, (Ptr)node);
	return node;
}
