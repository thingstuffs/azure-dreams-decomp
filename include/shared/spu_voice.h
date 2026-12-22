#ifndef SHARED_SPU_VOICE_H
#define SHARED_SPU_VOICE_H

#include "common.h"

/* Existing setter layout and observed eight-halfword voice registers. */
/* PsyQ LIBSPU volume pair (SpuVoiceAttr and SpuCommonAttr use it). */
typedef struct {
    s16 left;
    s16 right;
} SpuVolume;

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

/* One SPU hardware voice: eight halfword registers at a 16-byte stride from the SPU register base. */
typedef struct SpuVoiceRegisters {
    u16 volume_left;
    u16 volume_right;
    u16 pitch;
    u16 start_address;
    u16 adsr1;
    u16 adsr2;
    u16 adsr_volume;
    u16 repeat_address;
} SpuVoiceRegisters;


#endif
