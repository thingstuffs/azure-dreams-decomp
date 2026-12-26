/* Stand-in declarations for the Psy-Q SDK library libspu. The SDK is copyrighted and not distributed here; builders who own it can replace this file with the SDK header. */
#ifndef SDK_LIBSPU_H
#define SDK_LIBSPU_H

#include "common.h"
#include "shared/spu_voice.h"

/* SpuSetKey, SpuSetReverb and SpuSetReverbVoice take the first two, SpuGetKeyStatus returns all four. */
#define SPU_OFF 0
#define SPU_ON 1
#define SPU_OFF_ENV_ON 2 /* key off, but the voice still sounds */
#define SPU_ON_ENV_OFF 3 /* key on, but the voice has ended */

/* SpuReverbAttr.mask names the members that SpuSetReverbModeParam applies, zero applies them all. */
#define SPU_REV_MODE (1 << 0)
#define SPU_REV_DEPTHL (1 << 1)
#define SPU_REV_DEPTHR (1 << 2)
#define SPU_REV_DELAYTIME (1 << 3)
#define SPU_REV_FEEDBACK (1 << 4)

/* SpuCommonAttr.mask */
#define SPU_COMMON_MVOLL (1 << 0)
#define SPU_COMMON_MVOLR (1 << 1)
#define SPU_COMMON_MVOLMODEL (1 << 2)
#define SPU_COMMON_MVOLMODER (1 << 3)
#define SPU_COMMON_RVOLL (1 << 4)
#define SPU_COMMON_RVOLR (1 << 5)
#define SPU_COMMON_CDVOLL (1 << 6)
#define SPU_COMMON_CDVOLR (1 << 7)
#define SPU_COMMON_CDREV (1 << 8)
#define SPU_COMMON_CDMIX (1 << 9)
#define SPU_COMMON_EXTVOLL (1 << 10)
#define SPU_COMMON_EXTVOLR (1 << 11)
#define SPU_COMMON_EXTREV (1 << 12)
#define SPU_COMMON_EXTMIX (1 << 13)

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
