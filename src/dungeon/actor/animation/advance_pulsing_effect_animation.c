#include "dungeon/level/unlink_entity_node_api.h"
#include "common.h"
#include "shared/object_flags.h"
#include "shared/object_node.h"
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

#include "dungeon/player/object/action_state.h"
#include "dungeon/player/object.h"

/* Animate a staged shrinking and fading effect, then release its object. */
void advance_pulsing_effect_animation(State *state, ObjectPosition *position, SpriteFrameState *sprite, void *actor) {
    u16 counter;
    u8 shade;

    switch (state->state_9b) {
    case 0:
        if (has_active_actor_or_pending_action(actor) != 0) {
            return;
        }
        g_dungeon_status.activity_counts.parts.pending_action_count++;
        state->value_b2 = 4;
        state->value_96 = 0;
        state->state_9b++;
    /* fallthrough */
    case 1:
        counter = ++state->value_96;
        sprite->scale_x = sprite->scale_x + rsin((counter << 16) >> 11);
        sprite->scale_y = sprite->scale_y - rsin((s16)state->value_96 << 5);
        state->value_b2--;
        if ((s16)state->value_b2 <= 0) {
            state->state_9b++;
        }
        return;
    case 2:
        state->value_96--;
        if ((s16)state->value_96 <= 0) {
            state->value_96 = 1;
        }
        sprite->scale_x = sprite->scale_x - rsin((s16)state->value_96 << 5) * 2;
        sprite->scale_y = sprite->scale_y + rsin((s16)state->value_96 << 5) * 4;
        position->velocity_z.v += (s32)0xfffe0000;
        shade = sprite->color.c.b - 4;
        sprite->color.c.r = sprite->color.c.g = sprite->color.c.b = shade;
        if ((s16)sprite->scale_x <= 0) {
            g_dungeon_status.activity_counts.parts.pending_action_count--;
            detach_record_and_update_slot_state(actor);
            unlink_entity_node(actor);
            NODE_HEADER(actor)->flags |= NODE_REMOVE;
            object_flag_block.flags |= OBJECT_REMOVE_PENDING;
        }
        return;
    }
}
