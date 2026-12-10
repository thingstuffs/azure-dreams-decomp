#include "common.h"
#include "dungeon/monster/beldo_large_data.h"
#include "m2c_compat.h"
#include "dungeon/monster/beldo_large.h"
#include "sdk/libgte.h"
#include "dungeon/data.h"

/* Advances the phase-driven offset and writes the adjusted output value. */
/* Updates Beldo's vertical bob from the current sprite table, with different phase speeds and amplitudes
 * by frame. */
void update_phase_driven_motion_offset(ActorRecord *state, ObjectPosition *output, SpriteFrameState *sprite) {
    ActorRecord *owner;
    void *command_table;
    s32 phase;
    s32 fast_count;
    s16 fast_wide_count;
    s32 slow_count;
    s16 signed_count;

    command_table = sprite->frameTable;
    if (command_table == &beldo_large_frame_set_8) {
        if (SPRITE_FRAME_PAIR(sprite) == 0x100) {
            state->unk_9E = 0U;
            state->unk_A0.value = 0;
        }
        if ((u32) ((u8) SPRITE_FRAME_PAIR(sprite) - 1) < 4U) {
            slow_count = state->unk_9E++;
            signed_count = slow_count;
            phase = signed_count * 0xAA;
            state->unk_A0.value += rsin(phase) << 5;
        } else {
            slow_count = state->unk_9E++;
            signed_count = slow_count;
            phase = signed_count * 0xAA;
            state->unk_A0.value += rsin(phase) << 6;
        }
    } else if (command_table == &beldo_large_frame_set_14) {
        if (SPRITE_FRAME_PAIR(sprite) == 0x100) {
            state->unk_9E = 0U;
            state->unk_A0.value = 0;
        }
        if ((u32) ((u8) SPRITE_FRAME_PAIR(sprite) - 1) < 4U) {
            fast_count = (u16)state->unk_9E;
            state->unk_9E = fast_count + 1;
            signed_count = fast_count;
            phase = signed_count * 0x155;
            fast_count++;
            state->unk_A0.value += rsin(phase) << 5;
        } else {
            fast_wide_count = state->unk_9E;
            signed_count = fast_wide_count++;
            phase = signed_count * 0x155;
            state->unk_9E = fast_wide_count;
            state->unk_A0.value += rsin(phase) << 6;
        }
    }
    owner = NODE_BODY(beldo_script_node);
    output->z.w.i = (s16) ((owner->ground_height + state->height_offset.parts.high) - state->unk_A0.parts.high);
}
