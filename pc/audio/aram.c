#include "audio.h"
#include <musyx/hardware.h>
#include <string.h>

static u8 memory[16 * 1024 * 1024];
static struct { u32 start, size; } streams[SYNTH_MAX_VOICES];
static u32 cursor;
static ARAMUploadCallback upload;
static u32 chunk;
u8* aramBase = memory;
u32 aramSize;

void aramInit(unsigned long length) {
  aramSize = length < sizeof(memory) ? (u32)length : sizeof(memory);
  cursor = 0;
  upload = NULL;
  memset(streams, 0, sizeof(streams));
}

void aramExit(void) { pcFreeGroups(); }

void aramSetUploadCallback(ARAMUploadCallback callback, unsigned long size) {
  upload = callback;
  chunk = (u32)size;
}

void* aramStoreData(void* src, unsigned long len) {
  u32 limit = aramSize;
  for (unsigned i = 0; i < SYNTH_MAX_VOICES; ++i)
    if (streams[i].size && streams[i].start < limit)
      limit = streams[i].start;
  if (cursor > limit || len > limit - cursor)
    return NULL;
  u8* out = memory + cursor;
  if (upload && chunk) {
    for (u32 off = 0; off < len;) {
      u32 n = len - off < chunk ? (u32)len - off : chunk;
      memcpy(out + off, upload((u32)(uintptr_t)src + off, n), n);
      off += n;
    }
  } else {
    memcpy(out, src, len);
  }
  cursor += ((u32)len + 31) & ~31u;
  return out;
}

void aramRemoveData(void* address, unsigned long len) {
  u32 size = ((u32)len + 31) & ~31u;
  if (size <= cursor && memory + cursor - size == address)
    cursor -= size;
}

u8 aramAllocateStreamBuffer(u32 len) {
  if (!len || len > aramSize)
    return 0xff;
  len = (len + 31) & ~31u;
  u8 id = 0;
  while (id < SYNTH_MAX_VOICES && streams[id].size)
    ++id;
  if (id == SYNTH_MAX_VOICES)
    return 0xff;
  u32 top = aramSize;
  while (top >= cursor && top - cursor >= len) {
    unsigned i;
    for (i = 0; i < SYNTH_MAX_VOICES; ++i) {
      if (streams[i].size && streams[i].start < top &&
          streams[i].start + streams[i].size > top - len) {
        top = streams[i].start;
        break;
      }
    }
    if (i == SYNTH_MAX_VOICES) {
      streams[id].start = top - len;
      streams[id].size = len;
      memset(memory + top - len, 0, len);
      return id;
    }
  }
  return 0xff;
}

void aramFreeStreamBuffer(u8 id) { streams[id].size = 0; }

size_t aramGetStreamBufferAddress(u8 id, size_t* len) {
  if (len)
    *len = streams[id].size;
  return (size_t)(memory + streams[id].start);
}

void aramUploadData(void* src, size_t dst, unsigned long len, unsigned long priority,
                    void (*callback)(size_t), unsigned long user) {
  if (dst < (size_t)memory || len > aramSize || dst - (size_t)memory > aramSize - len)
    return;
  memcpy((void*)dst, src, len);
  if (callback)
    callback(user);
}

void aramSyncTransferQueue(void) {}

uint8_t* pcAramMemory(size_t* size) {
  *size = sizeof(memory);
  return memory;
}

uint32_t pcAramSamples(void) { return cursor; }

size_t pcAramStreams(PcAramRegion* regions, size_t max) {
  size_t count = 0;
  for (unsigned i = 0; i < SYNTH_MAX_VOICES; ++i) {
    if (streams[i].size) {
      if (count < max)
        regions[count] = (PcAramRegion){streams[i].start, streams[i].size};
      ++count;
    }
  }
  return count;
}
