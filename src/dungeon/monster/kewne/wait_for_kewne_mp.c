#include "engine/graphics/select_sprite_entry_api.h"
#include "shared/object_node.h"
#include "shared/actor_status_flags.h"
#include "common.h"
#include "shared/sprite_frame_state.h"
#include "shared/record_ptrs.h"
#include "shared/game_work.h"
#include "shared/dungeon_status.h"
#include "shared/entity.h"
#include "dungeon.h"
#include "dungeon/level.h"

#include "dungeon/player/object/action_state.h"
#include "dungeon/actor.h"
#include "dungeon/actor/motion.h"
#include "dungeon/monster/kewne_frames.h"

#include "dungeon/actor/state.h"


#include "dungeon/monster/kewne.h"
#include "dungeon/actor/state_ids.h"

/* Keeps Kewne down while its MP is zero, handling damage, pushes, lifts and turns, then lets it hover and clears its
 * MP-empty flag. */
void wait_for_kewne_mp(ActorRecord *actor, ObjectPosition *position, SpriteFrameState *animation, ActorRecord *entity) {

    switch (actor->action_phase) {
    case ACTOR_REST_BEGIN:
    {
        u8 *direction_anims;

        if (!(animation->flags & (SPRITE_ANIM_DONE | SPRITE_OFFSCREEN))) {
            return;
        }

        g_dungeon_status.activity_counts.parts.pending_action_count--;
        direction_anims = kewne_sleep_direction_frames;
        if (animation->frameTable != direction_anims) {
            SELECT_VIEW_FRAMES(animation, direction_anims, entity->creature.facing);
        }
        actor->action_phase++;
        return;
    }
    case ACTOR_REST_WAIT:
    {
        u32 entity_flags;

        if (entity->creature.mp != 0) {

            SELECT_VIEW_FRAMES(animation, kewne_wake_direction_frames, entity->creature.facing);
            entity->creature.state_flags |= ACTOR_HOVERING;
            g_dungeon_status.activity_counts.parts.pending_action_count++;
            actor->action_phase++;
            return;
        }

        if (g_dungeon_status.flags & TURN_ACTORS_MOVE) {
            return;
        }

        if (entity->creature.hp_delta != 0) {
            if (apply_healing_or_begin_recoil(actor, position, animation, 0) != 0) {
                return;
            }
        }

        if (has_pending_actor_or_turn_action(entity) != 0) {
            return;
        }

        entity_flags = entity->creature.state_flags;
        if (entity_flags & ACTOR_PUSH_PENDING) {
            begin_pushed_actor_move(actor, position, animation, entity);
            return;
        }

        if (entity_flags & ACTOR_LIFTED) {
            u16 height_offset;
            u16 bob_offset;

            begin_carried_actor_state(actor, position, animation, entity);
            height_offset = actor->height_offset.parts.high;
            bob_offset = actor->action_work.parts.high;
            actor->action_work.parts.high = 0;
            actor->action_count = 0;
            actor->height_offset.parts.high = height_offset - bob_offset;
            update_carried_monster(actor, position, animation, entity);
            return;
        }

        if (entity->creature.pending_turn_updates == 0) {
            return;
        }
        if (has_pending_actor_or_turn_action(entity) != 0) {

            if (move_actor_after_in_turn_order(entity,
                    NODE_BODY(primary_actor_record->creature.previous_actor_header)) != 0) {
                return;
            }
        }

        update_actor_status_and_mp(entity);
        on_actor_status_updated(entity);
        if (entity->creature.mp == 0) {
            return;
        }

        SELECT_VIEW_FRAMES(animation, kewne_wake_direction_frames, entity->creature.facing);
        entity->creature.state_flags |= ACTOR_HOVERING;
        g_dungeon_status.activity_counts.parts.pending_action_count++;
        actor->action_phase++;
        return;
    }
    case ACTOR_REST_END:
        if (animation->flags & (SPRITE_ANIM_DONE | SPRITE_OFFSCREEN)) {

            g_dungeon_status.activity_counts.parts.pending_action_count--;
            entity->creature.state_flags &= ~ACTOR_MP_EMPTY;
            actor->action_callback.handler = dispatch_kewne_actions;
        }

        return;
    default:
        return;
    }
}
