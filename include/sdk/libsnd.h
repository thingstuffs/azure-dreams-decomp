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

/* VagAtr.mode supplies the default reverb setting for a tone. */
enum VabToneMode {
    VAB_TONE_REVERB = 4, /* The tone asks for reverb; a caller may override it */
};

/* The tone editor and the voice starters use different bits of VagAtr.adsr1 for exponential attack. */
enum VabAttackBits {
    VAB_EXP_ATTACK_TEST_BIT = 0x80, /* Choose exponential attack when the voice starter sees this bit in adsr1 */
    VAB_EXP_ATTACK_WRITE_BIT = 0x8000, /* Set the high attack bit when writing an exponential attack command */
};

/* The VAB sample size table measures offsets in units of eight bytes. */
enum VabSampleUnit {
    VAB_SAMPLE_UNIT_SHIFT = 3, /* Convert accumulated sample lengths to a byte offset in SPU memory */
};

/* Each populated VAB program reserves a fixed group of VagAtr records. */
enum VabToneLayout {
    VAB_TONE_BLOCK_SHIFT = 9, /* Convert the program count to the byte length of the tone groups */
    VAB_TONES_PER_PROGRAM = 16, /* Step one group of tone records for each program */
};

#endif
