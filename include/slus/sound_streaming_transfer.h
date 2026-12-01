#ifndef SLUS_SOUND_STREAMING_TRANSFER_H
#define SLUS_SOUND_STREAMING_TRANSFER_H

#include "common.h"

#include "engine/audio/spu/reverb_start_address.h"
extern s32 spu_transfer_uses_fifo;
#include "engine/audio/spu/sound_range_records.h"
extern void (* volatile spu_transfer_callback)(u32);
extern s32 spu_address_alignment_mask;
extern s32 spu_transfer_complete;
extern u8 spu_reverb_clear_buffer[];
#include "engine/audio/spu/event_service_data.h"

#include "slus/sound_dma_lifecycle.h"
extern s32 WaitEvent(s32 event);

#endif
