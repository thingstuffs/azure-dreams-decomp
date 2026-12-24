/* Stand-in declarations for the Psy-Q SDK library libspu. The SDK is copyrighted and not distributed here; builders who own it can replace this file with the SDK header. */
#ifndef SDK_LIBSPU_H
#define SDK_LIBSPU_H

#include "common.h"
#include "shared/spu_voice.h"

/* Reverb request of SpuSetReverbModeParam: mask names the members to apply, zero applies them all. */
typedef struct SpuReverbAttr {
    /* 0x00 */ u32 mask;
    /* 0x04 */ s32 mode;
    /* 0x08 */ SpuVolume depth;
    /* 0x0C */ s32 delay;
    /* 0x10 */ s32 feedback;
    /* 0x14 */ s32 unk_14;
} SpuReverbAttr;

/* Master, CD and external input settings of SpuSetCommonAttr: mask names the members to apply. */
typedef struct {
    SpuVolume volume;
    s32 reverb;
    s32 mix;
} SpuExtAttr;

typedef struct {
    u32 mask;            /* 0x00 */
    SpuVolume mvol;      /* 0x04 */
    SpuVolume mvolmode;  /* 0x08 */
    SpuVolume mvolx;     /* 0x0C */
    SpuExtAttr cd;       /* 0x10 */
    SpuExtAttr ext;      /* 0x1C */
} SpuCommonAttr;

/* One record of the sound memory list that SpuInitMalloc sets up. */
typedef struct SpuRamBlock {
    u32 flags;
    u32 size;
} SpuRamBlock;

void _SpuInit(s32 channel);
s32 SpuInitMalloc(s32 count, SpuRamBlock *records);
void SpuQuit(void);
void SpuSetCommonAttr(SpuCommonAttr *attributes);

s32 SpuSetReverb(s32 enable);
s32 SpuGetReverb(void);
s32 SpuSetReverbModeParam(SpuReverbAttr *attributes);
s32 SpuReserveReverbWorkArea(s32 enabled);
s32 SpuClearReverbWorkArea(s32 mode);
s32 SpuSetReverbVoice(s32 on_off, s32 voices);
s32 SpuGetReverbVoice(void);

void SpuSetKey(s32 on_off, u32 voices);
void SpuSetKeyOnWithAttr(SpuVoiceAttr_ *attributes);
s32 SpuGetKeyStatus(s32 voices);
void SpuGetVoiceAttr(SpuVoiceAttr_ *attributes);

s32 SpuSetTransferStartAddr(s32 address);
s32 SpuWrite(void *data, u32 size);
s32 SpuIsTransferCompleted(s32 wait);

s32 _spu_FsetRXXa(s32 index, u32 address);
u32 _spu_note2pitch(u16 center_note, u16 center_fine, u16 note, u16 fine);

#endif
