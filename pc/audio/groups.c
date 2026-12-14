#include "audio.h"
#include <musyx/stream.h>
#include <musyx/synthdata.h>
#include <stdlib.h>
#include <string.h>

typedef struct {
  u8* project;
  u8* pool;
  SDIR_DATA* dir;
} Group;

static Group groups[128];
static unsigned groupCount;
static void* (*allocHook)(size_t);
static void (*freeHook)(void*);

void pcAudioSetAllocator(void* (*allocate)(size_t), void (*release)(void*)) {
  allocHook = allocate;
  freeHook = release;
}

static void* allocate(size_t size) {
  return allocHook ? allocHook(size) : malloc(size);
}

static void release(void* ptr) {
  if (!ptr)
    return;
  if (freeHook)
    freeHook(ptr);
  else
    free(ptr);
}

static u16 read16(const u8* p) {
  return (u16)(p[0] << 8 | p[1]);
}

static u32 read32(const u8* p) {
  return (u32)read16(p) << 16 | read16(p + 2);
}

u32 pcReadAudioWord(const void* data) { return read32(data); }

void pcReadDspHeader(const void* data, u32* rate, s16 coef[8][2]) {
  const u8* p = data;
  *rate = read32(p + 8);
  for (int j = 0; j < 16; ++j)
    coef[j / 2][j % 2] = (s16)read16(p + 28 + j * 2);
}

static u16 native16(u8* p) {
  u16 value = read16(p);
  memcpy(p, &value, sizeof(value));
  return value;
}

static u32 native32(u8* p) {
  u32 value = read32(p);
  memcpy(p, &value, sizeof(value));
  return value;
}

static bool projectData(u8* p, size_t size, u16 id) {
  if (size < sizeof(GROUP_DATA) + 4)
    return false;
  size_t end = native32(p);
  if (end < sizeof(GROUP_DATA) || end > size - 4 ||
      native16(p + 4) != id || native16(p + 6) != 1 || read32(p + end) != UINT32_MAX)
    return false;
  for (int i = 8; i < 28; i += 4) {
    size_t pos = native32(p + i);
    if (pos < sizeof(GROUP_DATA) || pos % 2)
      return false;
    for (;;) {
      if (pos + 2 > end)
        return false;
      u16 first = native16(p + pos);
      pos += 2;
      if (first == 0xffff)
        break;
      if (first & 0x8000) {
        if (pos + 2 > end || native16(p + pos) >= 0x4000)
          return false;
        pos += 2;
      }
    }
  }
  size_t table = native32(p + 28);
  if (table % 2 || table + 4 > end)
    return false;
  unsigned count = native16(p + table);
  table += 4;
  if (table + count * sizeof(FX_TAB) > end)
    return false;
  for (unsigned i = 0; i < count; ++i, table += sizeof(FX_TAB)) {
    native16(p + table);
    native16(p + table + 2);
  }
  return true;
}

static bool poolData(u8* p, size_t size) {
  if (size < sizeof(POOL_DATA))
    return false;
  for (int table = 0; table < 4; ++table) {
    size_t pos = native32(p + table * 4);
    while (pos) {
      if (pos % 4 || pos + 4 > size)
        return false;
      u8* entry = p + pos;
      u32 len = native32(entry);
      if (len == UINT32_MAX)
        break;
      if (len < 8 || len % 4 || len > size - pos)
        return false;
      native16(entry + 4);
      switch (table) {
      case 0:
        if (len % sizeof(MSTEP))
          return false;
        for (unsigned j = 8; j < len; j += 4)
          native32(entry + j);
        break;
      case 1:
        if (len != 16)
          return false;
        break;
      case 2:
        if (len != 8 + 128 * sizeof(KEYMAP))
          return false;
        for (unsigned j = 8; j < len; j += sizeof(KEYMAP)) {
          native16(entry + j);
          native16(entry + j + 4);
        }
        break;
      case 3:
        if (len < 12 || native32(entry + 8) * sizeof(LAYER) != len - 12)
          return false;
        for (unsigned j = 12; j < len; j += sizeof(LAYER)) {
          native16(entry + j);
          native16(entry + j + 6);
        }
        break;
      }
      pos += len;
    }
  }
  return true;
}

static SDIR_DATA* sampleDir(const u8* data, size_t size, size_t sampleSize) {
  size_t count = 0;
  while (count * 32 + 4 <= size && read16(data + count * 32) != 0xffff)
    ++count;
  if (!count || count * 32 + 4 > size)
    return NULL;
  size_t dirSize = (count + 1) * (sizeof(SDIR_DATA) + sizeof(SNDADPCMinfo));
  SDIR_DATA* dir = allocate(dirSize);
  if (!dir)
    return NULL;
  memset(dir, 0, dirSize);
  SNDADPCMinfo* info = (SNDADPCMinfo*)(dir + count + 1);
  for (size_t i = 0; i < count; ++i) {
    const u8* p = data + i * 32;
    dir[i].id = read16(p);
    dir[i].offset = read32(p + 4);
    SAMPLE_HEADER* h = &dir[i].header;
    h->info = read32(p + 12);
    h->length = read32(p + 16);
    h->loopOffset = read32(p + 20);
    h->loopLength = read32(p + 24);
    u32 n = h->length & 0xffffff;
    u32 type = h->length >> 24;
    size_t bytes = type == 2 ? n * 2 : type == 3 ? n : (n + 13) / 14 * 8;
    if ((type != 0 && type != 2 && type != 3) || !n ||
        dir[i].offset + bytes > sampleSize || h->loopOffset > n ||
        h->loopLength > n - h->loopOffset)
      goto fail;
    if (type == 0) {
      size_t off = read32(p + 28);
      if (!off || off + sizeof(*info) > size)
        goto fail;
      const u8* a = data + off;
      dir[i].extraData = (u32)((u8*)&info[i] - (u8*)dir);
      info[i].numCoef = read16(a);
      info[i].initialPS = a[2];
      info[i].loopPS = a[3];
      info[i].loopY0 = (s16)read16(a + 4);
      info[i].loopY1 = (s16)read16(a + 6);
      for (int j = 0; j < 16; ++j)
        info[i].coefTab[j / 2][j % 2] = (s16)read16(a + 8 + 2 * j);
    }
  }
  dir[count].id = 0xffff;
  return dir;
fail:
  release(dir);
  return NULL;
}

static void freeGroup(Group g) {
  release(g.project);
  release(g.pool);
  release(g.dir);
}

void pcFreeGroups(void) {
  while (groupCount)
    freeGroup(groups[--groupCount]);
}

bool pcPushGroup(u16 id, const void* project, size_t projectSize, const void* pool, size_t poolSize,
                 const void* dir, size_t dirSize, const void* samples, size_t sampleSize) {
  if (!project || !pool || !dir || !samples || groupCount == 128)
    return false;
  Group g = {allocate(projectSize), allocate(poolSize), sampleDir(dir, dirSize, sampleSize)};
  if (!g.project || !g.pool || !g.dir)
    goto fail;
  memcpy(g.project, project, projectSize);
  memcpy(g.pool, pool, poolSize);
  if (!projectData(g.project, projectSize, id) || !poolData(g.pool, poolSize))
    goto fail;
  hwDisableIrq();
  bool ok = sndPushGroup(g.project, id, (void*)samples, g.dir, g.pool);
  hwEnableIrq();
  if (!ok)
    goto fail;
  groups[groupCount++] = g;
  return true;
fail:
  freeGroup(g);
  return false;
}
