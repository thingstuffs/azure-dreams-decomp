#include "engine/graphics/select_sprite_entry_api.h"
#include "common.h"
#include "shared/sprite_frame_state.h"
#include "shared/entity.h"
#include "shared/record_ptrs.h"
#include "shared/game_work.h"
#include "shared/dungeon_status.h"
#include "dungeon.h"
#include "dungeon/level.h"
#include "dungeon/monster/beldo_large.h"



#include "dungeon/player/object/action_state.h"
#include "dungeon/actor.h"
#include "dungeon/actor/motion.h"
#include "dungeon/monster/beldo_large_frames.h"

#include "dungeon/actor/state.h"
#include "shared/actor_status_flags.h"
#include "dungeon/actor/state_ids.h"

/* Advance the actor state, updating directional tables and the shared counter. */
void wait_multi_form_actor_mp(ActorRecord *body, ObjectPosition *position, SpriteFrameState *sprite, ActorRecord *actor) {
    SpriteFrameState *object;   /* UNRESOLVED C shape (pin): removing it changes the whole function shape; the source shape that makes it unnecessary has not been found */

    u8 *expected_table;
    u8 *current_table;
    s32 kind;
    s32 actor_flags;
    s32 direction_index;

    switch (body->action_phase) {
    case ACTOR_REST_BEGIN:
        if (!(sprite->flags & (SPRITE_ANIM_DONE | SPRITE_OFFSCREEN))) {
            return;
        }
        g_dungeon_status.activity_counts.parts.pending_action_count--;
        kind = body->tail.scratch.beldo_large.pose;
        if (kind == 0xE || (kind < 0xF ? kind == 0xD : kind == 0xF)) {
            sprite->frameTable = beldo_large_frame_set_4;
            direction_index = (g_game_work.view.camera_rotation.parts.viewAngle + actor->facing + 0x100) >> 9;
            select_sprite_entry(sprite, beldo_large_frame_set_4[direction_index & 7], 0);
        }
        body->action_phase++;
        return;
    case ACTOR_REST_WAIT:
        kind = body->tail.scratch.beldo_large.pose;
        if (kind == 0xE || (kind < 0xF ? kind == 0xD : kind == 0xF)) {
            current_table = sprite->frameTable;
            expected_table = beldo_large_frame_set_4;
            if (current_table != expected_table) {
                sprite->frameTable = expected_table;
                direction_index = (g_game_work.view.camera_rotation.parts.viewAngle + actor->facing + 0x100) >> 9;
                select_sprite_entry(sprite, expected_table[direction_index & 7], 0);
            }
        }
        object = sprite;
        if (actor->mp != 0) {
            kind = body->tail.scratch.beldo_large.pose;
            if (kind == 0xE || (kind < 0xF ? kind == 0xD : kind == 0xF)) {
                object->frameTable = beldo_large_frame_set_7;
                select_sprite_entry(object,
                    beldo_large_frame_set_7[VIEW_DIRECTION(actor->facing)], 0);
            }
            g_dungeon_status.activity_counts.parts.pending_action_count++;
            body->action_phase++;
            return;
        }
        if (g_dungeon_status.flags & TURN_ACTORS_MOVE) {
            return;
        }
        if (actor->hp_delta != 0) {
            if (begin_ready_actor_directional_action(body, position, object, 0) != 0) {
                return;
            }
        }
        if (has_pending_actor_or_turn_action(actor) != 0) {
            return;
        }
        actor_flags = actor->flags1C;
        if (actor_flags & ACTOR_PUSH_PENDING) {
            begin_pushed_actor_move(body, position, object, actor);
            return;
        }
        if (actor_flags & ACTOR_LIFTED) {
            begin_actor_move_to_target_facing(body, position, object, actor);
            update_multi_form_actor_movement(body, position, object, actor);
            return;
        }
        if (actor->pending_turn_updates == 0) {
            return;
        }
        if (has_pending_actor_or_turn_action(actor) != 0) {
            if (check_entity_relation(actor, NODE_BODY(primary_actor_record->previous_actor_header)) != 0) {
                return;
            }
        }
        update_actor_status_and_mp(actor);
        on_actor_status_updated(actor);
        if (actor->mp == 0) {
            return;
        }
        kind = body->tail.scratch.beldo_large.pose;
        if (kind == 0xE || (kind < 0xF ? kind == 0xD : kind == 0xF)) {
            object->frameTable = beldo_large_frame_set_7;
            select_sprite_entry(object,
                beldo_large_frame_set_7[VIEW_DIRECTION(actor->facing)], 0);
        }
        g_dungeon_status.activity_counts.parts.pending_action_count++;
        body->action_phase++;
        return;
    case ACTOR_REST_END:
        object = sprite;
        if (object->flags & (SPRITE_ANIM_DONE | SPRITE_OFFSCREEN)) {
            g_dungeon_status.activity_counts.parts.pending_action_count--;
            body->action_callback.handler = beldo_large_action_resume_address;
        }
        return;
    }
}
