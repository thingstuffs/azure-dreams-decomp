#ifndef SLUS_SOUND_DMA_LIFECYCLE_H
#define SLUS_SOUND_DMA_LIFECYCLE_H

#include "common.h"
#include "sdk/libc.h"
#include "slus.h"
#include "engine/audio/spu.h"

typedef volatile u16 SoundTransferRegister16;
/* UNION: the status and transfer address registers of the one register block behind spu_registers are read
 * and written through the volatile member (ordered) by _spu_init, _spu_Fr_ and _spu_t and through the plain
 * member (value) by _spu_FwriteByIO, which polls the status it first read plainly. No function uses both
 * members; the object is the same hardware block in all four. Byte trial: with both registers declared
 * volatile alone, or plain alone, the unit compiles differently. */
typedef union SoundHalfwordCell {
    u16 value;
    SoundTransferRegister16 ordered;
} SoundHalfwordCell;

typedef struct SoundVoiceRegisters {
    SoundTransferRegister16 voll;
    SoundTransferRegister16 volr;
    SoundTransferRegister16 pitch;
    SoundTransferRegister16 addr;
    SoundTransferRegister16 adsr1;
    SoundTransferRegister16 adsr2;
    SoundTransferRegister16 curvol;
    SoundTransferRegister16 repaddr;
} SoundVoiceRegisters;
typedef struct SoundTransferRegisters {
    SoundVoiceRegisters voice[24];
    SoundTransferRegister16 mvoll;
    SoundTransferRegister16 mvolr;
    u16 rvoll;
    u16 rvolr;
    u16 keyon_lo;
    SoundTransferRegister16 keyon_hi;
    u16 keyoff_lo;
    SoundTransferRegister16 keyoff_hi;
    u16 fm_lo;
    u16 fm_hi;
    u16 noise_lo;
    u16 noise_hi;
    u16 rev_lo;
    u16 rev_hi;
    u8 pad19C[0x1A6 - 0x19C];
    SoundHalfwordCell transfer_address;
    SoundTransferRegister16 transfer_fifo;
    SoundTransferRegister16 control;
    u16 transfer_control;
    SoundHalfwordCell status;
    u16 cdvoll;
    u16 cdvolr;
    u16 extvoll;
    SoundTransferRegister16 extvolr;
    u8 pad1B8[0x1C0 - 0x1B8];
    u16 reverb[32];
} SoundTransferRegisters;

extern SoundTransferRegisters *spu_registers;
extern s32 *spu_dma_ram_address_register;
extern s32 * volatile spu_dma_block_control_register;
extern s32 *spu_dma_channel_control_register;
extern s32 spu_dma_read_direction;
extern s32 spu_dma_ram_address;
extern s32 spu_dma_block_count;
extern s32 D_80079978;
#include "slus/data.h"
#include "engine/audio/spu/sound_range_records.h"
extern volatile s32 D_80079994;
extern u16 spu_cold_start_sample[8];
extern char spu_init_timeout_label[];
extern char spu_timeout_format[];
extern char spu_fifo_busy_timeout_label[];
extern char spu_fifo_status_timeout_label[];

void DeliverEvent(u32 event_class, u32 event_spec);

/* Address of the first variadic argument after the named parameter p.  Walking off &p only works where the
 * caller's argument area holds p (MIPS homes a0-a3); host gcc copies p to a local, so it uses its builtin,
 * and clang, which has no such builtin, keeps the walk. */
#if defined(__GNUC__) && !defined(__clang__)
#define NEXT_ARG(p) ((char *)__builtin_next_arg(p))
#else
#define NEXT_ARG(p) ((char *)&(p) + sizeof(p))
#endif

#endif
