#include "shared/item_ids.h"
#include "engine/graphics/select_sprite_entry_api.h"
#include "engine/entity/effect_slots.h"
#include "shared/entity.h"
#include "shared/actor_status_flags.h"
#include "shared/actor_status_ids.h"
/* Troll activity state, action animation, and directional display updates. */
#include "shared/sprite_frame_state.h"
#include "dungeon/actor/state_ids.h"
#include "dungeon/monster/troll/update_actor_activity_state.h"
#include "dungeon/level.h"
#include "shared/sprite_frame_state.h"
#include "dungeon/monster/troll.h"
#include "dungeon/actor/state.h"

/* Updates actor state, directional animations, and the shared activity count. */
void update_sleeping_troll(ActorRecord *body, ObjectPosition *position, SpriteFrameState *sprite, ActorRecord *actor_in) {
    u8 *next_anim_table;
    u8 *old_anim_table;
    ActorRecord *actor;
    s32 flags;
    s32 kind;
    s8 floor;

    actor = actor_in;
    switch (body->action_phase) {
    case ACTOR_REST_BEGIN:
        if (!(sprite->flags & (SPRITE_ANIM_DONE | SPRITE_OFFSCREEN))) {
            return;
        }
        kind = actor->creature.carried_item.subtype;
        switch (kind) {
        case ITEM_TROLL_SWORD:
            SELECT_VIEW_FRAMES(sprite, troll_kind13_direction_frames, actor->creature.facing);
            break;
        case ITEM_HAMMER:
            SELECT_VIEW_FRAMES(sprite, troll_kind14_direction_frames, actor->creature.facing);
            break;
        case ITEM_BOW_GUN:
            SELECT_VIEW_FRAMES(sprite, troll_kind15_direction_frames, actor->creature.facing);
            break;
        }
        g_dungeon_status.activity_counts.parts.pending_action_count--;
        body->action_phase++;
        create_tracked_attachment_sprite(body, position, sprite);
        return;

    case ACTOR_REST_WAIT:
        kind = actor->creature.carried_item.subtype;
        switch (kind) {
        case ITEM_TROLL_SWORD:
            old_anim_table = sprite->frameTable;
            next_anim_table = troll_kind13_direction_frames;
            if (old_anim_table != next_anim_table) {
                SELECT_VIEW_FRAMES(sprite, next_anim_table, actor->creature.facing);
            }
            break;
        case ITEM_HAMMER:
            old_anim_table = sprite->frameTable;
            next_anim_table = troll_kind14_direction_frames;
            if (old_anim_table != next_anim_table) {
                SELECT_VIEW_FRAMES(sprite, next_anim_table, actor->creature.facing);
            }
            break;
        case ITEM_BOW_GUN:
            old_anim_table = sprite->frameTable;
            next_anim_table = troll_kind15_direction_frames;
            if (old_anim_table != next_anim_table) {
                SELECT_VIEW_FRAMES(sprite, next_anim_table, actor->creature.facing);
            }
            break;
        }

        if (get_entity_effect_value(&actor->creature, STATUS_SLEEP) == 0) {
            kind = actor->creature.carried_item.subtype;
            switch (kind) {
            case ITEM_TROLL_SWORD:
                SELECT_VIEW_FRAMES(sprite, troll_kind13_recovery_frames, actor->creature.facing);
                break;
            case ITEM_HAMMER:
                sprite->frameTable = troll_kind13_recovery_frames + 8;
                select_sprite_entry(sprite, troll_kind13_recovery_frames[VIEW_DIRECTION(actor->creature.facing) + 8], 0);
                break;
            case ITEM_BOW_GUN:
                SELECT_VIEW_FRAMES(sprite, troll_kind15_recovery_frames, actor->creature.facing);
                break;
            }
        } else {
            if (g_dungeon_status.flags & TURN_ACTORS_MOVE) {
                return;
            }
            if (actor->creature.hp_delta != 0 && apply_healing_or_begin_recoil(body, position, sprite, 0) != 0) {
                return;
            }
            if (actor->creature.mp == 0) {
                if (g_dungeon_status.flags & (TURN_ACTORS_CHOOSE | TURN_PLAYER_STEP)) {
                    return;
                }
                begin_actor_out_of_mp(body, position, sprite, actor);
                return;
            }
            if (has_pending_actor_or_turn_action(actor) != 0) {
                return;
            }
            flags = actor->creature.state_flags;
            if (flags & ACTOR_PUSH_PENDING) {
                begin_pushed_actor_move(body, position, sprite, actor);
                return;
            }
            if (flags & ACTOR_LIFTED) {
                begin_carried_actor_state(body, position, sprite, actor);
                update_troll_parent_motion(body, position, sprite, actor);
                return;
            }
            if (actor->creature.pending_turn_updates == 0) {
                return;
            }
            if (has_pending_actor_or_turn_action(actor) != 0) {
                if (move_actor_after_in_turn_order(actor, NODE_BODY(primary_actor_record->creature.previous_actor_header)) != 0) {
                    return;
                }
            }
            update_actor_status_and_mp(actor);
            on_actor_status_updated(actor);
            if (get_entity_effect_value(&actor->creature, STATUS_SLEEP) != 0) {
                SpriteFrameState *player;
                player = &reference_tile_object;
                floor = sprite->room_index;
                if ((floor == player->room_index && floor >= 0) || get_tile_chebyshev_distance(player, sprite) < 2) {
                    if (!(generate_random_value() & 7)) {
                        end_actor_status_effects(actor, STATUS_SLEEP);
                    }
                }
            }

            if (get_entity_effect_value(&actor->creature, STATUS_SLEEP) != 0) {
                return;
            }
            kind = actor->creature.carried_item.subtype;
            switch (kind) {
            case ITEM_TROLL_SWORD:
                SELECT_VIEW_FRAMES(sprite, troll_kind13_recovery_frames, actor->creature.facing);
                break;
            case ITEM_HAMMER:
                SELECT_VIEW_FRAMES(sprite, troll_kind14_recovery_frames, actor->creature.facing);
                break;
            case ITEM_BOW_GUN:
                SELECT_VIEW_FRAMES(sprite, troll_kind15_recovery_frames, actor->creature.facing);
                break;
            }
        }

        if (sprite->flags & SPRITE_OFFSCREEN) {
            body->action_callback.handler = update_troll_behavior;
            return;
        }
        g_dungeon_status.activity_counts.parts.pending_action_count++;
        body->action_phase++;

        return;

    case ACTOR_REST_END:
        if (sprite->flags & (SPRITE_ANIM_DONE | SPRITE_OFFSCREEN)) {
            g_dungeon_status.activity_counts.parts.pending_action_count--;
            body->action_callback.handler = update_troll_behavior;
        }
        return;

    default:
        return;
    }

}

/* Keeps Troll in the frames for its weapon while its MP is zero, handling damage, pushes, lifts and turns; then
 * recovers and resumes its behavior. */
void wait_troll_mp_recovery(ActorRecord *body, ObjectPosition *position, SpriteFrameState *animation, ActorRecord *actor)
{
    unsigned long frame_index;
    u8 *frame;
    u8 *dir_table;
    void *current_table;

    switch (body->action_phase) {
    case ACTOR_REST_BEGIN:
        if (!(animation->flags & (SPRITE_ANIM_DONE | SPRITE_OFFSCREEN))) {
            return;
        }
        g_dungeon_status.activity_counts.parts.pending_action_count--;

        switch (actor->creature.carried_item.subtype) {
        default:
            break;
        case ITEM_TROLL_SWORD:
            animation->frameTable = troll_kind13_direction_frames;
            frame_index = VIEW_DIRECTION(actor->creature.facing);
            frame = frame_index + troll_kind13_direction_frames;
            select_sprite_entry(animation,
                *frame,
                0);
            break;
        case ITEM_HAMMER:
            animation->frameTable = troll_kind14_direction_frames;
            frame_index = VIEW_DIRECTION(actor->creature.facing);
            frame = frame_index + troll_kind14_direction_frames;
            select_sprite_entry(animation,
                *frame,
                0);
            break;
        case ITEM_BOW_GUN:
            animation->frameTable = troll_kind15_direction_frames;
            frame_index = VIEW_DIRECTION(actor->creature.facing);
            frame = frame_index + troll_kind15_direction_frames;
            select_sprite_entry(animation,
                *frame,
                0);
            break;
        }
        body->action_phase++;
        return;

    case ACTOR_REST_WAIT:
        switch (actor->creature.carried_item.subtype) {
        default:
            break;
        case ITEM_TROLL_SWORD:
            current_table = animation->frameTable;
            dir_table = troll_kind13_direction_frames;
            if (current_table != dir_table) {
                animation->frameTable = dir_table;
                frame_index = VIEW_DIRECTION(actor->creature.facing);
                frame = frame_index + dir_table;
                select_sprite_entry(animation,
                    *frame,
                    0);
            }
            break;
        case ITEM_HAMMER:
            current_table = animation->frameTable;
            dir_table = troll_kind14_direction_frames;
            if (current_table != dir_table) {
                animation->frameTable = dir_table;
                frame_index = VIEW_DIRECTION(actor->creature.facing);
                frame = frame_index + dir_table;
                select_sprite_entry(animation,
                    *frame,
                    0);
            }
            break;
        case ITEM_BOW_GUN:
            current_table = animation->frameTable;
            dir_table = troll_kind15_direction_frames;
            if (current_table != dir_table) {
                animation->frameTable = dir_table;
                frame_index = VIEW_DIRECTION(actor->creature.facing);
                frame = frame_index + dir_table;
                select_sprite_entry(animation,
                    *frame,
                    0);
            }
            break;
        }

        if (actor->creature.mp != 0) {
            switch (actor->creature.carried_item.subtype) {
            case ITEM_TROLL_SWORD:
                animation->frameTable = troll_kind13_recovery_frames;
                frame_index = VIEW_DIRECTION(actor->creature.facing);
                frame = frame_index + troll_kind13_recovery_frames;
                select_sprite_entry(animation,
                    *frame,
                    0);
                break;
            case ITEM_HAMMER:
                animation->frameTable = troll_kind14_recovery_frames;
                frame_index = VIEW_DIRECTION(actor->creature.facing);
                frame = frame_index + troll_kind14_recovery_frames;
                select_sprite_entry(animation,
                    *frame,
                    0);
                break;
            case ITEM_BOW_GUN:
                animation->frameTable = troll_kind15_recovery_frames;
                frame_index = VIEW_DIRECTION(actor->creature.facing);
                frame = frame_index + troll_kind15_recovery_frames;
                select_sprite_entry(animation,
                    *frame,
                    0);
                break;
            }
        } else {
            s32 actor_flags;

            if (g_dungeon_status.flags & TURN_ACTORS_MOVE) {
                return;
            }
            if (actor->creature.hp_delta != 0) {
                if (apply_healing_or_begin_recoil(body, position, animation, 0) != 0) {
                    return;
                }
            }
            if (has_pending_actor_or_turn_action(actor) != 0) {
                return;
            }
            actor_flags = actor->creature.state_flags;

            if (actor_flags & ACTOR_PUSH_PENDING) {
                begin_pushed_actor_move(body, position, animation, actor);
                return;
            }
            if (actor_flags & ACTOR_LIFTED) {
                begin_carried_actor_state(body, position, animation, actor);
                update_troll_parent_motion(body, position, animation, actor);
                return;
            }
            if (actor->creature.pending_turn_updates == 0) {
                return;
            }
            if (has_pending_actor_or_turn_action(actor) != 0) {
                if (move_actor_after_in_turn_order(actor,
                        NODE_BODY(primary_actor_record->creature.previous_actor_header)) != 0) {
                    return;
                }
            }
            update_actor_status_and_mp(actor);
            on_actor_status_updated(actor);
            if (actor->creature.mp == 0) {
                return;
            }
            switch (actor->creature.carried_item.subtype) {
            case ITEM_TROLL_SWORD:
                animation->frameTable = troll_kind13_recovery_frames;
                frame_index = VIEW_DIRECTION(actor->creature.facing);
                frame = frame_index + troll_kind13_recovery_frames;
                select_sprite_entry(animation,
                    *frame,
                    0);
                break;
            case ITEM_HAMMER:
                (animation ->frameTable) = troll_kind14_recovery_frames;
                frame_index = VIEW_DIRECTION(actor->creature.facing);
                frame = frame_index + troll_kind14_recovery_frames;
                select_sprite_entry(animation,
                    *frame,
                    0);
                break;
            case ITEM_BOW_GUN:
                (animation ->frameTable) = troll_kind15_recovery_frames;
                frame_index = VIEW_DIRECTION(actor->creature.facing);
                frame = frame_index + troll_kind15_recovery_frames;
                select_sprite_entry(animation,
                    *frame,
                    0);
                break;
            }
        }

increment_counter:
        g_dungeon_status.activity_counts.parts.pending_action_count++;
increment_state:
        body->action_phase++;
        return;

    case ACTOR_REST_END:
        if (!(animation->flags & (SPRITE_ANIM_DONE | SPRITE_OFFSCREEN))) {
            return;
        }
        g_dungeon_status.activity_counts.parts.pending_action_count--;
        body->action_callback.handler = update_troll_behavior;
        return;

    default:
        return;
    }
}

/*
 * Selects Troll's normal or status frames for the sword (SwordId) and current MP, then updates
 * movement and floor traps.
 */
void update_troll_parent_motion(ActorRecord *body, ObjectPosition *position, SpriteFrameState *display, ActorRecord *actor)
{
    u8 kind;
    s32 direction_index;

    kind = actor->creature.carried_item.subtype;
    switch (kind) {
    case ITEM_TROLL_SWORD:
        if ((actor->creature.state_flags & ACTOR_ASLEEP) != 0 || actor->creature.mp == 0) {
            if (display->frameTable != troll_kind13_direction_frames) {
                SELECT_VIEW_FRAMES(display, troll_kind13_direction_frames, actor->creature.facing);
            }
        } else {
            if (display->frameTable != troll_form_13_idle_direction_frames) {
                SELECT_VIEW_FRAMES(display, troll_form_13_idle_direction_frames, actor->creature.facing);
            }
        }
        break;

    case ITEM_HAMMER:
        if ((actor->creature.state_flags & ACTOR_ASLEEP) != 0 || actor->creature.mp == 0) {
            if (display->frameTable != troll_kind14_direction_frames) {
                SELECT_VIEW_FRAMES(display, troll_kind14_direction_frames, actor->creature.facing);
            }
        } else {
            if (display->frameTable != troll_form_14_idle_direction_frames) {
                SELECT_VIEW_FRAMES(display, troll_form_14_idle_direction_frames, actor->creature.facing);
            }
        }
        break;

    case ITEM_BOW_GUN:
        if ((actor->creature.state_flags & ACTOR_ASLEEP) != 0 || actor->creature.mp == 0) {
            if (display->frameTable != troll_kind15_direction_frames) {
                SELECT_VIEW_FRAMES(display, troll_kind15_direction_frames, actor->creature.facing);
            }
        } else {
            if (display->frameTable != troll_ranged_form_idle_direction_frames) {
                SELECT_VIEW_FRAMES(display, troll_ranged_form_idle_direction_frames, actor->creature.facing);
            }
        }
        break;

    default:
        break;
    }

    if (update_carried_actor(body, position, display, actor) != 0) {
        if (check_actor_floor_trap(display, actor) > 0) {
            body->action_callback.handler = update_troll_behavior;
        }
        return;
    }

    switch (actor->creature.carried_item.subtype) {
    case ITEM_TROLL_SWORD:
        if (display->frameTable != troll_kind13_direction_frames ||
            (actor->creature.state_flags & (ACTOR_MP_EMPTY | ACTOR_ASLEEP)) != 0) {
            return;
        }
        display->frameTable = troll_stored_path_frames;
        direction_index = (g_game_work.view.camera_rotation.parts.viewAngle + actor->creature.facing + ANGLE_STEP / 2) >> DIRECTION_SHIFT;
        select_sprite_entry(display, troll_stored_path_frames[direction_index & DIRECTION_MASK], 0);
        return;
    case ITEM_HAMMER:
        if (display->frameTable != troll_kind14_direction_frames ||
            (actor->creature.state_flags & (ACTOR_MP_EMPTY | ACTOR_ASLEEP)) != 0) {
            return;
        }
        display->frameTable = troll_hammer_move_direction_frames;
        direction_index = (g_game_work.view.camera_rotation.parts.viewAngle + actor->creature.facing + ANGLE_STEP / 2) >> DIRECTION_SHIFT;
        select_sprite_entry(display, troll_hammer_move_direction_frames[direction_index & DIRECTION_MASK], 0);
        return;
    case ITEM_BOW_GUN:
        if (display->frameTable != troll_kind15_direction_frames ||
            (actor->creature.state_flags & (ACTOR_MP_EMPTY | ACTOR_ASLEEP)) != 0) {
            return;
        }
        display->frameTable = troll_bow_gun_move_direction_frames;
        direction_index = (g_game_work.view.camera_rotation.parts.viewAngle + actor->creature.facing + ANGLE_STEP / 2) >> DIRECTION_SHIFT;
        select_sprite_entry(display, troll_bow_gun_move_direction_frames[direction_index & DIRECTION_MASK], 0);
        return;
    default:
        return;
    }

}
