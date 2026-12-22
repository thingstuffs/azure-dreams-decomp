#include "shared/entity.h"
#include "shared/sprite_frame_state.h"
#include "common.h"
#include "shared/dungeon_status.h"
#include "engine/node.h"
#include "dungeon/actor/spell_resource_ids_g01008.h"

#include "dungeon/effect/tracked_sprite.h"


#include "dungeon/monster/stealth.h"
#include "shared/actor_action_flags.h"

/* Dims the effect and clears its object and owner state when flagged. */
void fade_out_stealth(ActorRecord *effect, ObjectPosition *unused, SpriteFrameState *primitive, ActorRecord *owner) {
    u8 intensity;
    void *effect_object;

    if (effect->action_phase == 0) {
        intensity = primitive->color.c.r - 0x10;
        primitive->color.c.b = intensity;
        primitive->color.c.g = intensity;
        primitive->color.c.r = intensity;
        if (primitive->flags & (SPRITE_ANIM_DONE | SPRITE_OFFSCREEN)) {
            effect_object = NODE_HEADER(effect);
            unlink_node(effect_object);
            retire_tracked_effect_by_id(effect_object);
            spend_actor_mp(owner, 0x800);
            g_dungeon_status.activity_counts.parts.pending_action_count--;
            primitive->color.word = 0;
            owner->pending_turn_updates = 0;
            owner->action_flags &= ACTOR_ACTION_CLEAR_PENDING_MASK;
            effect->unk_8C.handler = stealth_behavior_entry;
        }
    }
}
