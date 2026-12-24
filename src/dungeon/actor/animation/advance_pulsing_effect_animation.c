#include "dungeon/level/unlink_entity_node_api.h"
#include "common.h"
#include "shared/object_flags.h"
#include "shared/object_node.h"
#include "shared/dungeon_status.h"
#include "sdk/libgte.h"

/* The timer and the phase take the slots of ActorRecord.action_timer and action_phase. */
typedef struct PulsingShrinkBody {
    u8 pad_00[0x96];
    s16 action_timer;
    u8 pad_98[3];
    u8 action_phase;
    u8 pad_9c[0x16];
    u16 grow_ticks;
} PulsingShrinkBody;

#include "dungeon/player/object/action_state.h"
#include "dungeon/player/object.h"

/* Animate a staged shrinking and fading effect, then release its object. */
void advance_pulsing_effect_animation(PulsingShrinkBody *body, ObjectPosition *position, SpriteFrameState *sprite, void *actor) {
    u16 counter;
    u8 shade;

    switch (body->action_phase) {
    case 0:
        if (has_active_actor_or_pending_action(actor) != 0) {
            return;
        }
        g_dungeon_status.activity_counts.parts.pending_action_count++;
        body->grow_ticks = 4;
        body->action_timer = 0;
        body->action_phase++;
    /* fallthrough */
    case 1:
        counter = ++body->action_timer;
        sprite->scale_x = sprite->scale_x + rsin((counter << 16) >> 11);
        sprite->scale_y -= rsin(body->action_timer << 5);
        body->grow_ticks--;
        if ((s16)body->grow_ticks <= 0) {
            body->action_phase++;
        }
        return;
    case 2:
        body->action_timer--;
        if (body->action_timer <= 0) {
            body->action_timer = 1;
        }
        sprite->scale_x -= rsin(body->action_timer << 5) * 2;
        sprite->scale_y += rsin(body->action_timer << 5) * 4;
        position->velocity_z.v += 0xfffe0000;
        shade = sprite->color.c.b - 4;
        sprite->color.c.r = sprite->color.c.g = sprite->color.c.b = shade;
        if ((s16)sprite->scale_x <= 0) {
            g_dungeon_status.activity_counts.parts.pending_action_count--;
            detach_record_and_update_slot_state(actor);
            unlink_entity_node(actor);
            NODE_MARK_REMOVE(actor);
        }
        return;
    }
}
