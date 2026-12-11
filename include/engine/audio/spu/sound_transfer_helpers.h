#ifndef SLUS_SOUND_TRANSFER_HELPERS_H
#define SLUS_SOUND_TRANSFER_HELPERS_H
#include "sdk/libspu.h"

#include "common.h"

#include "engine/audio/spu/sound_range_records.h"
extern s32 spu_transfer_complete;
extern void (*spu_transfer_callback)(u32);
#include "engine/audio/spu/sound_reset_state.h"
#include "engine/audio/spu/event_service_data.h"
extern u16 spu_transfer_address_units;

#include "engine/audio/spu.h"

#endif
