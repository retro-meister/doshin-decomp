#include "audio.h"
#include <musyx/sal.h>
#include <musyx/stream.h>
#include <string.h>

enum { frames = PC_AUDIO_FRAMES, channels = 3, block = frames * channels, ms = frames / 5 };

typedef struct {
  s16 y1, y2;
  u8 ps;
  s16 history[4];
  s16 delay[64];
  u32 write;
  s32 gain[9];
  s32 tail[9];
} Source;

static Source sources[SYNTH_MAX_VOICES];
static DSPvoice voices[SYNTH_MAX_VOICES];
static s32 buffers[SND_STUDIO_MAXNUM][8][block];
static float filters[3][256][4];
static s32 residual[SND_STUDIO_MAXNUM][9];

extern u8 salFrame, salAuxFrame;
DSPvoice* dspVoice = voices;
DSPstudioinfo dspStudio[SND_STUDIO_MAXNUM];
SND_MESSAGE_CALLBACK salMessageCallback;
u32 dspHRTFOn;

static s16 clip(s64 x) {
  return (s16)CLAMP(x, -32768, 32767);
}

static void makeFilters(void) {
  const float cutoff[] = {1.0f, 0.95f, 0.5f};
  for (int f = 0; f < 3; ++f) {
    for (int phase = 0; phase < 256; ++phase) {
      float sum = 0;
      for (int i = 0; i < 4; ++i) {
        float x = 3.14159265f * (i - 1 - phase / 256.0f);
        float s = x == 0 ? cutoff[f] : sinf(x * cutoff[f]) / x;
        sum += filters[f][phase][i] = s * (0.5f + 0.5f * cosf(x * 0.5f));
      }
      for (int i = 0; i < 4; ++i)
        filters[f][phase][i] /= sum;
    }
  }
}

bool salInitDsp(u32 flags) {
  makeFilters();
  return true;
}

bool salExitDsp(void) { return true; }
bool salExitDspCtrl(void) { return true; }

void salInitHRTFBuffer(void) {
  for (unsigned i = 0; i < salNumVoices; ++i)
    memset(sources[i].delay, 0, sizeof(sources[i].delay));
}

bool salInitDspCtrl(u8 count, u8 studios, u32 dpl2) {
  salNumVoices = count;
  salMaxStudioNum = studios;
  memset(voices, 0, sizeof(voices));
  memset(sources, 0, sizeof(sources));
  memset(dspStudio, 0, sizeof(dspStudio));
  dspHRTFOn = 0;
  salActivateStudio(0, true, dpl2 ? SND_STUDIO_TYPE_DPL2 : SND_STUDIO_TYPE_STD);
  return true;
}

void salActivateStudio(u8 id, u32 master, SND_STUDIO_TYPE type) {
  DSPstudioinfo* st = &dspStudio[id];
  memset(st, 0, sizeof(*st));
  memset(buffers[id], 0, sizeof(buffers[id]));
  memset(residual[id], 0, sizeof(residual[id]));
  st->type = type;
  st->state = 1;
  st->isMaster = master != 0;
  for (int i = 0; i < 2; ++i)
    st->main[i] = buffers[id][i];
  for (int i = 0; i < 3; ++i) {
    st->auxA[i] = buffers[id][2 + i];
    st->auxB[i] = buffers[id][5 + i];
  }
}

void salDeactivateStudio(u8 id) { dspStudio[id].state = 0; }

bool salAddStudioInput(DSPstudioinfo* st, SND_STUDIO_INPUT* in) {
  if (st->numInputs >= 7 || in->srcStudio >= salMaxStudioNum)
    return false;
  DSPinput* slot = &st->in[st->numInputs++];
  slot->desc = in;
  slot->studio = in->srcStudio;
  slot->vol = in->vol * 258;
  slot->volA = in->volA * 258;
  slot->volB = in->volB * 258;
  return true;
}

bool salRemoveStudioInput(DSPstudioinfo* st, SND_STUDIO_INPUT* in) {
  for (int i = 0; i < st->numInputs; ++i) {
    if (st->in[i].desc == in) {
      --st->numInputs;
      memmove(&st->in[i], &st->in[i + 1], (st->numInputs - i) * sizeof(DSPinput));
      return true;
    }
  }
  return false;
}

u32 salSynthSendMessage(DSPvoice* v, u32 msg) {
  if (!salMessageCallback || v->mesgCallBackUserValue == SND_ID_ERROR)
    return 0;
  return salMessageCallback(msg, v->mesgCallBackUserValue);
}

static void fadeTail(DSPvoice* v) {
  Source* src = &sources[v - voices];
  for (int i = 0; i < 9; ++i) {
    residual[v->studio][i] += src->tail[i];
    src->tail[i] = 0;
  }
}

void salDeactivateVoice(DSPvoice* v) {
  if (v->state == 2)
    fadeTail(v);
  v->state = 0;
}

void salActivateVoice(DSPvoice* v, u8 studio) {
  salDeactivateVoice(v);
  v->state = 1;
  v->studio = studio;
  v->postBreak = 0;
#ifdef VERSION_PAL
  v->startupBreak = 0;
  v->virtualSampleID = SND_ID_ERROR;
#endif
}

void salReconnectVoice(DSPvoice* v, u8 studio) {
  if (v->state == 2)
    fadeTail(v);
  v->studio = studio;
}

static bool startVoice(DSPvoice* v, Source* src) {
  SAMPLE_INFO* smp = &v->smp_info;
  if (!smp->addr || !smp->length)
    return false;
  memset(src, 0, sizeof(*src));
  v->playInfo.pitch = 65536;
  v->playInfo.posLo = 0;
  v->playInfo.posHi = smp->offset;
  if (smp->compType == 1) {
    DSPADPCMplusInfo* info = smp->extraData;
    unsigned frame = (smp->offset + 13) / 14;
    v->playInfo.posHi = frame * 14;
    src->y1 = info->blk[frame].Y1;
    src->y2 = info->blk[frame].Y0;
    src->ps = info->blk[frame].PS;
  } else if (smp->compType != 2 && smp->compType != 3) {
    v->playInfo.posHi = 0;
    src->ps = ((SNDADPCMinfo*)smp->extraData)->initialPS;
  }
#ifdef VERSION_PAL
  if (smp->compType == 5) {
    v->vSampleInfo.inLoopBuffer = 0;
    v->vSampleInfo.loopBufferLength = 0;
    v->virtualSampleID = salSynthSendMessage(v, 2);
    if (!v->vSampleInfo.loopBufferLength)
      return false;
  }
#endif
  v->state = 2;
  return true;
}

static s16 decode(DSPvoice* v, Source* src) {
  const SAMPLE_INFO* smp = &v->smp_info;
  const u8* data = smp->addr;
  u32 pos = v->playInfo.posHi;
  if (smp->compType == 2) {
    if (v->smp_id == 0xffff) {
      s16 sample;
      memcpy(&sample, data + 2 * pos, sizeof(sample));
      return sample;
    }
    return (s16)(data[2 * pos] << 8 | data[2 * pos + 1]);
  }
  if (smp->compType == 3)
    return (s8)data[pos] * 256;
  const SNDADPCMinfo* info = smp->extraData;
  const u8* frame = data + pos / 14 * 8;
  if (pos % 14 == 0 && (pos || smp->compType >= 4))
    src->ps = frame[0];
  const s16* coef = info->coefTab[(src->ps >> 4) & 7];
  int nibble = frame[1 + pos % 14 / 2];
  nibble = pos & 1 ? nibble & 15 : nibble >> 4;
  if (nibble >= 8)
    nibble -= 16;
  s64 predicted = (s64)src->y1 * coef[0] + (s64)src->y2 * coef[1];
  s16 sample = clip(nibble * (1 << (src->ps & 15)) + ((predicted + 1024) >> 11));
  src->y2 = src->y1;
  src->y1 = sample;
  return sample;
}

static bool advance(DSPvoice* v, Source* src) {
  SAMPLE_INFO* smp = &v->smp_info;
  u32 end = smp->loopLength ? smp->loop + smp->loopLength : smp->length;
  if (v->playInfo.posHi >= end)
    return false;
  memmove(src->history, src->history + 1, 3 * sizeof(s16));
  src->history[3] = decode(v, src);
  if (++v->playInfo.posHi == end && smp->loopLength) {
    if (smp->compType <= 1) {
      const SNDADPCMinfo* info = smp->extraData;
      src->y1 = info->loopY1;
      src->y2 = info->loopY0;
      src->ps = info->loopPS;
    }
#ifdef VERSION_PAL
    if (smp->compType == 5) {
      v->vSampleInfo.inLoopBuffer = 1;
      smp->addr = v->vSampleInfo.loopBufferAddr;
      smp->loop = 0;
      smp->loopLength = v->vSampleInfo.loopBufferLength;
    }
#endif
    v->playInfo.posHi = smp->loop;
  }
  return true;
}

static bool resample(DSPvoice* v, Source* src, s16* out) {
  u32 phase = v->playInfo.posLo + (v->srcTypeSelect == 2 ? 65536 : v->playInfo.pitch);
  while (phase >= 65536) {
    if (!advance(v, src))
      return false;
    phase -= 65536;
  }
  v->playInfo.posLo = phase;
  const s16* h = src->history;
  if (v->srcTypeSelect == 2) {
    *out = h[3];
  } else if (v->srcTypeSelect == 1) {
    *out = h[2] + (s32)(((s64)(h[3] - h[2]) * phase) >> 16);
  } else {
    const float* w = filters[v->srcCoefSelect][phase >> 8];
    *out = clip(lrintf(w[0] * h[0] + w[1] * h[1] + w[2] * h[2] + w[3] * h[3]));
  }
  return true;
}

static void mixVoice(DSPvoice* v, s32** bus) {
  Source* src = &sources[v - voices];
  bool start = v->state == 1;
  if (v->postBreak || (!start && (v->changed[0] & 0x20))
#ifdef VERSION_PAL
      || v->startupBreak
#endif
  ) {
#ifdef VERSION_PAL
    if (v->virtualSampleID != SND_ID_ERROR)
      salSynthSendMessage(v, 3);
#endif
    salDeactivateVoice(v);
    return;
  }
  if (start && !startVoice(v, src)) {
    salSynthSendMessage(v, 1);
    salDeactivateVoice(v);
    return;
  }
  if ((start || (v->changed[0] & 0x10)) && adsrSetup(&v->adsr))
    goto done;
  const s32 target[9] = {v->volL, v->volR, v->volS, v->volLa, v->volRa, v->volSa,
                         v->volLb, v->volRb, v->volSb};
  if (start)
    memcpy(src->gain, target, sizeof(target));
  for (int tick = start ? v->singleOffset : 0; tick < 5; ++tick) {
    u32 change = v->changed[tick];
    if (tick && (change & 0x20)) {
      adsrStartRelease(&v->adsr, 10);
      v->postBreak = 1;
    } else if (!v->postBreak) {
      if (change & 0x40)
        adsrRelease(&v->adsr);
      if (change & 8)
        v->playInfo.pitch = v->pitch[tick];
    }
    u16 level, delta;
    bool finished = adsrHandle(&v->adsr, &level, &delta) != 0;
    for (int j = 0; j < ms; ++j) {
      int i = tick * ms + j;
      s16 sample;
      if (!resample(v, src, &sample))
        goto done;
      s32 envelope = CLAMP(level + j * (s16)delta, 0, 32767);
      s32 value = (sample * envelope) >> 15;
      s32 input[] = {value, value, value};
      if (v->flags & 0x80000000) {
        src->delay[src->write & 63] = (s16)value;
        input[0] = src->delay[(src->write - v->itdShiftL) & 63];
        input[1] = src->delay[(src->write - v->itdShiftR) & 63];
        ++src->write;
      }
      for (int k = 0; k < 9; ++k) {
        s32 gain = src->gain[k] + (target[k] - src->gain[k]) * (i + 1) / frames;
        src->tail[k] = (input[k % 3] * gain) >> 15;
        bus[k / 3][(k % 3) * frames + i] += src->tail[k];
      }
    }
    if (finished)
      goto done;
  }
  memcpy(src->gain, target, sizeof(target));
  return;
done:
  salSynthSendMessage(v, 0);
  salDeactivateVoice(v);
}

void salCtrlDsp(s16* dest) {
  s64 mix[frames * 2] = {0};
  for (int n = 0; n < salMaxStudioNum; ++n) {
    DSPstudioinfo* st = &dspStudio[n];
    if (!st->state)
      continue;
    s32* bus[] = {st->main[salFrame], st->auxA[salAuxFrame], st->auxB[salAuxFrame]};
    for (int b = 0; b < 3; ++b) {
      memset(bus[b], 0, block * sizeof(s32));
      for (int k = 0; k < channels; ++k) {
        int tail = residual[n][b * 3 + k];
        for (int i = 0; tail && i < frames; ++i)
          bus[b][k * frames + i] = tail * (frames - i) / frames;
        residual[n][b * 3 + k] = 0;
      }
    }
    for (int k = 0; k < st->numInputs; ++k) {
      DSPinput* in = &st->in[k];
      const s32* back = dspStudio[in->studio].main[salFrame ^ 1];
      if (!back)
        continue;
      for (int j = 0; j < block; ++j) {
        bus[0][j] += (s32)(((s64)back[j] * in->vol) >> 15);
        bus[1][j] += (s32)(((s64)back[j] * in->volA) >> 15);
        bus[2][j] += (s32)(((s64)back[j] * in->volB) >> 15);
      }
    }
    for (int i = 0; i < salNumVoices; ++i)
      if (voices[i].state && voices[i].studio == n)
        mixVoice(&voices[i], bus);
    int read = (salAuxFrame + 1) % 3;
    for (int i = 0; i < block; ++i) {
      if (st->auxAHandler)
        bus[0][i] += st->auxA[read][i];
      if (st->type == SND_STUDIO_TYPE_STD && st->auxBHandler)
        bus[0][i] += st->auxB[read][i];
    }
    if (st->isMaster) {
      for (int i = 0; i < frames; ++i) {
        s32 rearL = bus[0][2 * frames + i], rearR = rearL;
        if (st->type == SND_STUDIO_TYPE_DPL2) {
          rearL += bus[2][i];
          rearR += bus[2][frames + i];
        }
        mix[2 * i] += (s64)bus[0][i] + rearL;
        mix[2 * i + 1] += (s64)bus[0][frames + i] - rearR;
      }
    }
  }
  for (int i = 0; i < frames * 2; ++i)
    dest[i] = clip(mix[i]);
}

static void process(SND_AUX_CALLBACK callback, void* user, s32* work) {
  SND_AUX_INFO info;
  info.data.bufferUpdate.left = work;
  info.data.bufferUpdate.right = work + frames;
  info.data.bufferUpdate.surround = work + frames * 2;
  callback(SND_AUX_REASON_BUFFERUPDATE, &info, user);
}

void salHandleAuxProcessing(void) {
  int work = (salAuxFrame + 2) % 3;
  for (int i = 0; i < salMaxStudioNum; ++i) {
    DSPstudioinfo* st = &dspStudio[i];
    if (!st->state)
      continue;
    if (st->auxAHandler)
      process(st->auxAHandler, st->auxAUser, st->auxA[work]);
    if (st->type == SND_STUDIO_TYPE_STD && st->auxBHandler)
      process(st->auxBHandler, st->auxBUser, st->auxB[work]);
  }
}
