#include "audio.h"
#include <SDL3/SDL.h>
#include <musyx/musyx.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

bool verifyAudio(const char* root);

static const struct { u16 id; const char* name; } banks[] = {
    {0, "sfx/ysfx"}, {1, "bgm/bg0001l"}, {2, "bgm/bg0001r"}, {3, "bgm/bg2001"},
    {4, "bgm/bg2002"}, {5, "bgm/bg2003"}, {6, "bgm/bg2004"}, {7, "bgm/bg2005"},
    {8, "bgm/bg2006"}, {10, "bgm/bg2008"}, {11, "bgm/bg2009"}, {13, "bgm/bg3015"},
    {14, "bgm/bg3017"}, {12, "bgm/bg2014"}, {16, "ev/ev0002l"}, {17, "ev/ev0002r"},
    {23, "ev/ev0007l"}, {24, "ev/ev0007r"}, {25, "ev/ev0012l"}, {26, "ev/ev0012r"}};

static bool loadBank(const char* root, u16 id, const char* name) {
  const char* ext[] = {"pro", "poo", "sdi", "sam"};
  size_t size[4] = {0};
  void* files[4] = {0};
  char path[2048];
  bool ok = false;
  for (int i = 0; i < 4; ++i) {
    snprintf(path, sizeof(path), "%s/%s.%s", root, name, ext[i]);
    files[i] = SDL_LoadFile(path, &size[i]);
    if (!files[i]) {
      fprintf(stderr, "%s: %s\n", path, SDL_GetError());
      goto cleanup;
    }
  }
  ok = pcPushGroup(id, files[0], size[0], files[1], size[1], files[2], size[2], files[3], size[3]);
  if (!ok)
    fprintf(stderr, "Cannot load group %d (%s)\n", id, name);
cleanup:
  for (int i = 0; i < 4; ++i)
    SDL_free(files[i]);
  return ok;
}

static void write16(FILE* file, u16 x) {
  fputc(x & 255, file);
  fputc(x >> 8, file);
}

static void write32(FILE* file, u32 x) {
  write16(file, (u16)x);
  write16(file, (u16)(x >> 16));
}

static void header(FILE* file, u32 bytes) {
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

static bool play(u16 id, u8 volume, u8 pan) {
  u32 voice = sndFXStartEx(id, 127, 64, 0);
  if (voice == SND_ID_ERROR) {
    fprintf(stderr, "Cannot start effect %u\n", id);
    return false;
  }
  sndFXVolume(voice, volume);
  sndFXPanning(voice, pan);
  return true;
}

static bool run(const char* root, FILE* file, int seconds, bool verify) {
  if (!file && !verify && !pcAudioPlaying())
    return false;
  for (unsigned i = 0; i < sizeof(banks) / sizeof(*banks); ++i)
    if (!loadBank(root, banks[i].id, banks[i].name))
      return false;
  sndVolume(127, 0, SND_ALL_VOLGROUPS);
  if (verify)
    return verifyAudio(root);
  if (!play(198, 100, 0) || !play(199, 100, 126))
    return false;
  printf("Loaded 20 banks, playing bg0001l/r (198/199) and effects 0, 1, 2\n");
  if (file)
    header(file, seconds * PC_AUDIO_RATE * 4);
  unsigned peak[2] = {0};
  Uint64 start = SDL_GetTicks();
  for (int tick = 0; tick < seconds * 200; ++tick) {
    if (tick == 100 && !play(0, 100, 20))
      return false;
    if (tick == 300 && !play(1, 100, 110))
      return false;
    if (tick == 500 && !play(2, 100, 64))
      return false;
    if (file) {
      s16 block[2 * PC_AUDIO_FRAMES];
      pcAudioTick(block);
      for (int i = 0; i < 2 * PC_AUDIO_FRAMES; ++i) {
        unsigned level = abs(block[i]);
        if (level > peak[i & 1])
          peak[i & 1] = level;
      }
      if (fwrite(block, sizeof(block), 1, file) != 1)
        return false;
    } else {
      Uint64 next = start + (tick + 1) * 5;
      Uint64 now = SDL_GetTicks();
      if (next > now)
        SDL_Delay((Uint32)(next - now));
    }
  }
  if (file) {
    printf("%d frames at %d Hz, peak L %u R %u\n", seconds * PC_AUDIO_RATE, PC_AUDIO_RATE,
           peak[0], peak[1]);
    return peak[0] && peak[1];
  }
  return true;
}

int main(int argc, char** argv) {
  const char* root = AUDIO_ROOT;
  const char* path = NULL;
  bool verify = false;
  int seconds = 10;
  for (int i = 1; i < argc; ++i) {
    if (!strcmp(argv[i], "--verify"))
      verify = true;
    else if (i + 1 < argc && !strcmp(argv[i], "--root"))
      root = argv[++i];
    else if (i + 1 < argc && !strcmp(argv[i], "--wav"))
      path = argv[++i];
    else if (i + 1 < argc && !strcmp(argv[i], "--seconds")) {
      char* end;
      long n = strtol(argv[++i], &end, 10);
      if (*end || n < 1 || n > 3600)
        return 2;
      seconds = (int)n;
    } else {
      fprintf(stderr, "Usage: audio_test [--root path] [--seconds N] [--wav file | --verify]\n");
      return 2;
    }
  }
  if (verify && path)
    return 2;
  FILE* file = path ? fopen(path, "wb") : NULL;
  if (path && !file) {
    perror(path);
    return 1;
  }
  SND_HOOKS hooks = {malloc, free};
  sndSetHooks(&hooks);
  pcAudioOffline(file != NULL || verify);
  if (sndInit(64, 0, 60, 1, 0, 0xffbb00))
    return 1;
  bool ok = run(root, file, seconds, verify);
  sndQuit();
  if (file && fclose(file))
    ok = false;
  SDL_Quit();
  return ok ? 0 : 1;
}
