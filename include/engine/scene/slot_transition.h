#ifndef SLUS_SLOT_TRANSITION_H
#define SLUS_SLOT_TRANSITION_H
#include "common.h"
typedef struct { s32 field0; s32 pad4; s32 pad8; } SlotTransitionWords3;
#include "shared/transition_slots.h"
#include "shared/runtime_dispatch.h"
extern volatile s32 gpu_scratch_write_pointer;
extern volatile s32 gpu_scratch_buffer_base;
extern s16 transition_runtime_slot_index;
extern u8 D_80082E6E[];
#include "engine/scene.h"
#include "engine/resource.h"
extern void scene_save_previous_mode_and_reset_callbacks(void);
extern void set_scene_phase_callback(s32);
#include "engine/camera.h"
extern s16 secondary_transition_slot_index;
#endif
