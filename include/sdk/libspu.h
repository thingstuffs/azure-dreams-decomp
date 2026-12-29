/* Stand-in declarations for the Psy-Q SDK library libspu. The SDK is copyrighted and not distributed here; builders who own it can replace this file with the SDK header. */
#ifndef SDK_LIBSPU_H
#define SDK_LIBSPU_H

#include "common.h"

/* SpuVoiceAttr.mask */
#define SPU_VOICE_VOLL (1 << 0)
#define SPU_VOICE_VOLR (1 << 1)
#define SPU_VOICE_VOLMODEL (1 << 2)
#define SPU_VOICE_VOLMODER (1 << 3)
#define SPU_VOICE_PITCH (1 << 4)
#define SPU_VOICE_NOTE (1 << 5)
#define SPU_VOICE_SAMPLE_NOTE (1 << 6)
#define SPU_VOICE_WDSA (1 << 7)
#define SPU_VOICE_ADSR_AMODE (1 << 8)
#define SPU_VOICE_ADSR_SMODE (1 << 9)
#define SPU_VOICE_ADSR_RMODE (1 << 10)
#define SPU_VOICE_ADSR_AR (1 << 11)
#define SPU_VOICE_ADSR_DR (1 << 12)
#define SPU_VOICE_ADSR_SR (1 << 13)
#define SPU_VOICE_ADSR_RR (1 << 14)
#define SPU_VOICE_ADSR_SL (1 << 15)
#define SPU_VOICE_LSAX (1 << 16)
#define SPU_VOICE_ADSR_ADSR1 (1 << 17)
#define SPU_VOICE_ADSR_ADSR2 (1 << 18)

/* Modes of a volume and of the envelope rates. */
#define SPU_VOICE_DIRECT 0
#define SPU_VOICE_LINEARIncN 1
#define SPU_VOICE_LINEARIncR 2
#define SPU_VOICE_LINEARDecN 3
#define SPU_VOICE_LINEARDecR 4
#define SPU_VOICE_EXPIncN 5
#define SPU_VOICE_EXPIncR 6
#define SPU_VOICE_EXPDec 7

/* A left and a right volume, or the modes of the two. */
typedef struct {
    s16 left;
    s16 right;
} SpuVolume;

/* Attributes of voices: voice has a bit for each voice, mask names the members to apply, zero applies them all. */
typedef struct SpuVoiceAttr {
    u32 voice;          /* 0x00 */
    u32 mask;           /* 0x04 */
    SpuVolume volume;   /* 0x08 */
    SpuVolume volmode;  /* 0x0C */
    SpuVolume volumex;  /* 0x10 */
    u16 pitch;          /* 0x14 */
    u16 note;           /* 0x16 */
    u16 sample_note;    /* 0x18 */
    s16 envx;           /* 0x1A */
    u32 addr;           /* 0x1C */
    u32 loop_addr;      /* 0x20 */
    s32 a_mode;         /* 0x24 */
    s32 s_mode;         /* 0x28 */
    s32 r_mode;         /* 0x2C */
    u16 ar;             /* 0x30 */
    u16 dr;             /* 0x32 */
    u16 sr;             /* 0x34 */
    u16 rr;             /* 0x36 */
    u16 sl;             /* 0x38 */
    u16 adsr1;          /* 0x3A */
    u16 adsr2;          /* 0x3C */
} SpuVoiceAttr;

/* SpuSetKey, SpuSetReverb and SpuSetReverbVoice take the first two, SpuGetKeyStatus returns all four. */
#define SPU_OFF 0
#define SPU_ON 1
#define SPU_OFF_ENV_ON 2 /* key off, but the voice still sounds */
#define SPU_ON_ENV_OFF 3 /* key on, but the voice has ended */
#define SPU_BIT 8        /* the voice bits are taken as they are: a bit that is set turns on, the others turn off */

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

/* SpuReverbAttr.mode selects the reverb preset and its work area. */
enum SpuReverbMode {
    SPU_REV_MODE_OFF = 0, /* No reverb */
    SPU_REV_MODE_STUDIO_C = 4, /* Select the Studio C reverb preset and its sound RAM work area */
};

typedef struct {
    SpuVolume volume;
    s32 reverb;
    s32 mix;
} SpuExtAttr;

/* Master, CD and external input settings of SpuSetCommonAttr: mask names the members to apply. */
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

void SpuInit(void);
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
void SpuSetKeyOnWithAttr(SpuVoiceAttr *attributes);
s32 SpuGetKeyStatus(s32 voices);
void SpuSetVoiceAttr(SpuVoiceAttr *attr);
void SpuGetVoiceAttr(SpuVoiceAttr *attributes);

s32 SpuSetTransferStartAddr(s32 address);
s32 SpuWrite(void *data, u32 size);
s32 SpuIsTransferCompleted(s32 wait);

/* The SPU voice count bounds hardware voice indices and the driver voice tables. */
enum SpuVoiceLimit {
    SPU_VOICE_COUNT = 0x18, /* The sound chip can play this many voices at once */
};

/* The low byte of SpuVoiceAttr.sample_note carries the fine pitch. */
enum SpuFineNote {
    /* Subtract a nonzero tuning offset from the maximum fine pitch before packing the note */
    SPU_FINE_NOTE_MAX = 0x7F,
};

#endif
