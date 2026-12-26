#ifndef SHARED_SPU_VOICE_H
#define SHARED_SPU_VOICE_H

#include "common.h"

/* Existing setter layout and observed eight-halfword voice registers. */
/* PsyQ LIBSPU volume pair (SpuVoiceAttr and SpuCommonAttr use it). */
typedef struct {
    s16 left;
    s16 right;
} SpuVolume;

/* SpuVoiceAttr_.mask: the members that a call sets. */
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

/* Modes of a volume (volmode) and of the attack, sustain and release (a_mode, s_mode, r_mode). */
#define SPU_VOICE_DIRECT 0
#define SPU_VOICE_LINEARIncN 1
#define SPU_VOICE_LINEARIncR 2
#define SPU_VOICE_LINEARDecN 3
#define SPU_VOICE_LINEARDecR 4
#define SPU_VOICE_EXPIncN 5
#define SPU_VOICE_EXPIncR 6
#define SPU_VOICE_EXPDec 7

typedef struct SpuVoiceAttr_ {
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
} SpuVoiceAttr_;


#endif
