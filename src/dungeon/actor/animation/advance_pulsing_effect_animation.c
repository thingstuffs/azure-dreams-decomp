#include "dungeon/level/unlink_entity_node_api.h"
#include "common.h"
#include "shared/object_flags.h"
#include "shared/object_node.h"
#include "shared/entity.h"
#include "shared/dungeon_status.h"
#include "sdk/libgte.h"

#include "dungeon/player/object/action_state.h"
#include "dungeon/player/object.h"

/* The actor action of slot 8 in actor_facing_callbacks: widen the sprite for four ticks, then narrow and lengthen it
 * as it rises and fades, and remove the actor. */
void shrink_and_remove_salaman_actor(ActorRecord *body, ObjectPosition *position, SpriteFrameState *sprite, ActorRecord *actor) {
    u16 counter;
    u8 shade;

    switch (body->action_phase) {
    case 0:
        if (has_active_actor_or_pending_action(actor) != 0) {
            return;
        }
        g_dungeon_status.activity_counts.parts.pending_action_count++;
        body->tail.scratch.salaman.grow_ticks = 4;
        body->action_timer = 0;
        body->action_phase++;
    /* fallthrough */
    case 1:
        counter = ++body->action_timer;
        sprite->scale_x = sprite->scale_x + rsin((counter << 16) >> 11);
        sprite->scale_y -= rsin(body->action_timer << 5);
        body->tail.scratch.salaman.grow_ticks--;
        if ((s16)body->tail.scratch.salaman.grow_ticks <= 0) {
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
        position->velocity_z.v += WORLD_UNITS(-2);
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
