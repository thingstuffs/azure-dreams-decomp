#include "shared/entity.h"
#include "shared/sprite_frame_state.h"
#include "common.h"
#include "shared/dungeon_status.h"
#include "engine/node.h"
#include "dungeon/actor/spell_resource_ids_g01008.h"

#include "dungeon/effect/tracked_sprite.h"


#include "dungeon/monster/stealth.h"
#include "shared/actor_action_flags.h"

/* Darkens Stealth until its animation ends, then takes its node off the draw list and spends 8 MP. It stays unseen
 * until the floor shows its monsters; no other actor becomes visible here. */
void update_stealth_disappear(ActorRecord *body, ObjectPosition *unused_position, SpriteFrameState *sprite, ActorRecord *actor) {
    u8 intensity;
    void *effect_object;

    if (body->action_phase == 0) {
        intensity = sprite->color.c.r - 0x10;
        sprite->color.c.b = intensity;
        sprite->color.c.g = intensity;
        sprite->color.c.r = intensity;
        if (sprite->flags & (SPRITE_ANIM_DONE | SPRITE_OFFSCREEN)) {
            effect_object = NODE_HEADER(body);
            unlink_node(effect_object);
            retire_first_tracked_effect_by_owner(effect_object);
            spend_actor_mp(actor, MP_POINTS(8));
            g_dungeon_status.activity_counts.parts.pending_action_count--;
            sprite->color.word = 0;
            actor->creature.pending_turn_updates = 0;
            actor->creature.action_flags &= ACTOR_ACTION_CLEAR_PENDING_MASK;
            body->action_callback.handler = dispatch_monster_actions_with_special;
        }
    }
}
