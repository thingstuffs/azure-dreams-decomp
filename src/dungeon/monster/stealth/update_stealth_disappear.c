#include "shared/entity.h"
#include "shared/sprite_frame_state.h"
#include "common.h"
#include "shared/dungeon_status.h"
#include "engine/node.h"
#include "dungeon/spell/casting_and_effect_loading.h"

#include "dungeon/effect/tracked_sprite.h"

#include "dungeon/monster/stealth.h"
#include "shared/actor_action_flags.h"

/* Darken Stealth each tick. On a loop or end signal, or when off screen, unlink it from the draw list,
 * mark its first tracked effect for removal if present and charge a base cost of 8 MP. */
void update_stealth_disappear(ActorRecord *body, ObjectPosition *unused_position, SpriteFrameState *sprite,
                              ActorRecord *actor) {
    u8 intensity;
    ObjectNodeHeader *node;

    if (body->action_phase == 0) {
        intensity = sprite->color.c.r - 0x10;
        sprite->color.c.b = intensity;
        sprite->color.c.g = intensity;
        sprite->color.c.r = intensity;
        if (sprite->flags & (SPRITE_ANIM_DONE | SPRITE_OFFSCREEN)) {
            node = NODE_HEADER(body);
            unlink_node(node);
            retire_first_tracked_effect_by_owner(node);
            spend_actor_mp(actor, MP_POINTS(8));
            g_dungeon_status.activity_counts.parts.pending_action_count--;
            sprite->color.word = 0;
            actor->creature.pending_turn_updates = 0;
            actor->creature.action_flags &= ACTOR_ACTION_CLEAR_PENDING_MASK;
            body->action_callback.handler = dispatch_monster_actions_with_special;
        }
    }
}
