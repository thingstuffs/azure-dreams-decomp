#include "dungeon/monster/kewne.h"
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
#include "dungeon/actor/state.h"

#include "dungeon/monster/cyclone.h"
#include "dungeon/actor.h"
#include "dungeon/actor/motion.h"
#include "dungeon/monster/cyclone_frames.h"
#include "dungeon/actor/state_ids.h"

/* Update the actor action state, directional animation, and entity flags. */
void wait_cyclone_mp_and_animate(ActorRecord *actor, ObjectPosition *position, SpriteFrameState *anim, ActorRecord *entity) {
    u32 entity_flags;

    switch (actor->action_phase) {
    case ACTOR_REST_BEGIN:
    {
        u8 *direction_anims;

        if (!(anim->flags & (SPRITE_ANIM_DONE | SPRITE_OFFSCREEN))) {
            return;
        }

        g_dungeon_status.activity_counts.parts.pending_action_count--;
        direction_anims = cyclone_direction_frames;
        anim->frameTable = direction_anims;
        select_sprite_entry(anim,
            direction_anims[VIEW_DIRECTION(entity->facing)],
            0);
        actor->action_phase++;
        return;
    }

    case ACTOR_REST_WAIT:
        if (entity->mp != 0) {

            anim->frameTable = cyclone_frame_set_1;
            select_sprite_entry(anim,
                cyclone_frame_set_1[VIEW_DIRECTION(entity->facing)],
                0);
            entity->flags1C |= ACTOR_HOVERING;
            g_dungeon_status.activity_counts.parts.pending_action_count++;
            actor->action_phase++;
            return;
        }

        if (g_dungeon_status.flags & TURN_ACTORS_MOVE) {
            return;
        }

        if (entity->hp_delta != 0) {
            if (begin_ready_actor_directional_action(actor, position, anim, 0) != 0) {
                return;
            }
        }

        if (has_pending_actor_or_turn_action(entity) != 0) {
            return;
        }

        entity_flags = entity->flags1C;
        if (entity_flags & ACTOR_PUSH_PENDING) {
            begin_pushed_actor_move(actor, position, anim, entity);
            return;
        }

        if (entity_flags & ACTOR_LIFTED) {
            u16 stat_value;
            u16 stat_delta;

            begin_actor_move_to_target_facing(actor, position, anim, entity);
            stat_value = actor->height_offset.parts.high;
            stat_delta = actor->action_data.halves.high;
            actor->action_data.halves.high = 0;
            actor->tail.scratch.cyclone.correction_count = 0;
            actor->height_offset.parts.high = stat_value - stat_delta;
            func_80174520(actor, position, anim, entity);
            return;
        }

        if (entity->pending_turn_updates == 0) {
            return;
        }
        if (has_pending_actor_or_turn_action(entity) != 0) {

            if (check_entity_relation(entity,
                    NODE_BODY(primary_actor_record->previous_actor_header)) != 0) {
                return;
            }
        }

        update_actor_status_and_mp(entity);
        on_actor_status_updated(entity);
        if (entity->mp == 0) {
            return;
        }

        anim->frameTable = cyclone_frame_set_1;
        select_sprite_entry(anim,
            cyclone_frame_set_1[VIEW_DIRECTION(entity->facing)],
            0);
        entity->flags1C |= ACTOR_HOVERING;
        g_dungeon_status.activity_counts.parts.pending_action_count++;

        actor->action_phase++;
        return;
    case ACTOR_REST_END:
        if (anim->flags & (SPRITE_ANIM_DONE | SPRITE_OFFSCREEN)) {

            g_dungeon_status.activity_counts.parts.pending_action_count--;
            entity->flags1C &= ~ACTOR_MP_EMPTY;
            actor->action_callback.handler = dispatch_cyclone_actions;
        }

        return;
    }
}
