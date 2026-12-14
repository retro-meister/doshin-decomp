#ifndef DOSHIN_WAV_H
#define DOSHIN_WAV_H

#include "audio.h"
#include <stdio.h>

static void write16(FILE* file, uint16_t x) {
  fputc(x & 255, file);
  fputc(x >> 8, file);
}

static void write32(FILE* file, uint32_t x) {
  write16(file, (uint16_t)x);
  write16(file, (uint16_t)(x >> 16));
}

static void wavHeader(FILE* file, uint32_t bytes) {
  fwrite("RIFF", 1, 4, file);
  write32(file, 36 + bytes);
  fwrite("WAVEfmt ", 1, 8, file);
  write32(file, 16);
  write16(file, 1);
  write16(file, 2);
  write32(file, PC_AUDIO_RATE);
  write32(file, PC_AUDIO_RATE * 4);
  write16(file, 4);
  write16(file, 16);
  fwrite("data", 1, 4, file);
  write32(file, bytes);
}

#endif
