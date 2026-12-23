#include "common.h"
#include "dungeon/monster/beldo_large_data.h"
#include "dungeon/monster/beldo_large.h"
#include "sdk/libgte.h"
#include "dungeon/data.h"

/* Advances the phase-driven offset and writes the adjusted output value. */
/* Updates Beldo's vertical bob from the current sprite table, with different phase speeds and amplitudes
 * by frame. */
void update_phase_driven_motion_offset(ActorRecord *actor, ObjectPosition *position, SpriteFrameState *sprite) {
    ActorRecord *owner;
    void *command_table;
    s32 phase;
    s32 fast_count;
    s16 fast_wide_count;
    s32 slow_count;
    s16 signed_count;

    command_table = sprite->frameTable;
    if (command_table == &beldo_large_frame_set_8) {
        if (sprite->frame_index == 0 && sprite->frame_ticks == 1) {
            actor->action_count = 0;
            actor->action_work.height = 0;
        }
        if (sprite->frame_index >= 1 && sprite->frame_index <= 4) {
            slow_count = actor->action_count++;
            signed_count = slow_count;
            phase = signed_count * 0xAA;
            actor->action_work.height += rsin(phase) << 5;
        } else {
            slow_count = actor->action_count++;
            signed_count = slow_count;
            phase = signed_count * 0xAA;
            actor->action_work.height += rsin(phase) << 6;
        }
    } else if (command_table == &beldo_large_frame_set_14) {
        if (sprite->frame_index == 0 && sprite->frame_ticks == 1) {
            actor->action_count = 0;
            actor->action_work.height = 0;
        }
        if (sprite->frame_index >= 1 && sprite->frame_index <= 4) {
            fast_count = actor->action_count++;
            signed_count = fast_count;
            phase = signed_count * 0x155;
            fast_count++;
            actor->action_work.height += rsin(phase) << 5;
        } else {
            fast_wide_count = actor->action_count;
            signed_count = fast_wide_count++;
            phase = signed_count * 0x155;
            actor->action_count = fast_wide_count;
            actor->action_work.height += rsin(phase) << 6;
        }
    }
    owner = NODE_BODY(beldo_script_node);
    position->z.w.i = (owner->ground_height + actor->height_offset.parts.high) - actor->action_work.parts.high;
}
