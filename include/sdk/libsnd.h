/* Stand-in declarations for the Psy-Q SDK library libsnd. The SDK is copyrighted and not distributed here; builders who own it can replace this file with the SDK header. */
#ifndef SDK_LIBSND_H
#define SDK_LIBSND_H

#include "common.h"

/* Sound bank (VAB) header: 0x20 bytes, followed by 128 program records (ProgAtr, 0x10 bytes each) at 0x20, the
 * tone records (VagAtr, 16 per program, 0x20 bytes each) at 0x820, then the sample size table. */
typedef struct VabHdr {
    s32 form;
    s32 ver;
    s32 id;
    s32 fsize; /* header and sample body together */
    u16 reserved0;
    u16 ps; /* programs in the bank */
    u16 ts; /* tones in the bank */
    u16 vs; /* samples in the bank */
    u8 mvol;
    u8 pan;
    u8 attr1;
    u8 attr2;
    u32 reserved1;
} VabHdr;

/* Program record of a sound bank. */
typedef struct ProgAtr {
    u8 tones;
    u8 mvol;
    u8 prior;
    u8 mode;
    u8 mpan;
    s8 reserved0;
    s16 attr;
    u32 reserved1;
    u32 reserved2;
} ProgAtr;

/* Tone record of a sound bank: key range, pitch, volume, pan and envelope of one sample. */
typedef struct VagAtr {
    u8 prior;
    u8 mode;
    u8 vol;
    u8 pan;
    u8 center;
    u8 shift;
    u8 min;
    u8 max;
    u8 vibW;
    u8 vibT;
    u8 porW;
    u8 porT;
    u8 pbmin;
    u8 pbmax;
    u8 reserved1;
    u8 reserved2;
    u16 adsr1;
    u16 adsr2;
    s16 prog;
    s16 vag;
    s16 reserved[4];
} VagAtr;

#endif
