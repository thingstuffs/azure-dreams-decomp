#include "dungeon/level/unlink_entity_node_api.h"
#include "common.h"
#include "shared/object_flags.h"
#include "shared/dungeon_status.h"
#include "sdk/libgte.h"

typedef struct {
    u8 pad_00[0x96];
    u16 value_96;
    u8 pad_98[3];
    u8 state_9b;
    u8 pad_9c[0x16];
    u16 value_b2;
} State;

typedef struct {
    u8 pad_00[0x14];
    s32 value_14;
} Position;

typedef struct {
    u8 pad_00[0xc];
    u8 r;
    u8 g;
    u8 value_0e;
    u8 pad_0f[0xd];
    u16 value_1c;
    u16 value_1e;
} Motion;

#include "dungeon/player/object/action_state.h"
#include "dungeon/player/object.h"

/* Animate a staged shrinking and fading effect, then release its object. */
void advance_pulsing_effect_animation(State *state, ObjectPosition *position, SpriteFrameState *motion, void *object) {
    u16 counter;
    u8 shade;
    s32 one = 1;

    switch (state->state_9b) {
    case 0:
        if ((has_active_actor_or_pending_action(object) << 16) != 0) {
            return;
        }
        g_dungeon_status.activity_counts.parts.pending_action_count = ((u16)g_dungeon_status.activity_counts.parts.pending_action_count) + 1;
        state->value_b2 = 4;
        state->value_96 = 0;
        state->state_9b = state->state_9b + 1;
    case 1:
        counter = state->value_96 + 1;
        state->value_96 = counter;
        motion->scale_x = motion->scale_x + rsin((counter << 16) >> 11);
        motion->scale_y = motion->scale_y - rsin((s16)state->value_96 << 5);
        counter = state->value_b2 - 1;
        state->value_b2 = counter;
        if ((counter << 16) <= 0) {
            state->state_9b = state->state_9b + 1;
        }
        return;
    case 2:
        counter = state->value_96 - 1;
        state->value_96 = counter;
        if ((counter << 16) <= 0) {
            state->value_96 = one;
        }
        motion->scale_x = motion->scale_x - rsin((s16)state->value_96 << 5) * 2;
        motion->scale_y = motion->scale_y + rsin((s16)state->value_96 << 5) * 4;
        position->velocity_z.v = position->velocity_z.v + (s32)0xfffe0000;
        shade = motion->color.c.b - 4;
        motion->color.c.b = shade;
        motion->color.c.g = shade;
        motion->color.c.r = shade;
        if ((s16)motion->scale_x <= 0) {
            g_dungeon_status.activity_counts.parts.pending_action_count = ((u16)g_dungeon_status.activity_counts.parts.pending_action_count) - 1;
            detach_record_and_update_slot_state(object);
            unlink_entity_node(object);
            ((u16 *)object)[-1] = ((u16 *)object)[-1] | NODE_REMOVE;
            object_flag_block.flags = object_flag_block.flags | OBJECT_REMOVE_PENDING;
        }
        return;
    }
}
