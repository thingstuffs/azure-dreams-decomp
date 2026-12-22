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
void update_actor_activity_state(ActorRecord *body, ObjectPosition *position, SpriteFrameState *sprite, ActorRecord *actor_in) {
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
        kind = actor->carried_item.subtype;
        switch (kind) {
        case TROLL_SWORD_THIRD:
            sprite->frameTable = troll_kind13_direction_frames;
            select_sprite_entry(sprite, troll_kind13_direction_frames[VIEW_DIRECTION(actor->facing)], 0);
            break;
        case TROLL_SWORD_FIRST:
            sprite->frameTable = troll_kind14_direction_frames;
            select_sprite_entry(sprite, troll_kind14_direction_frames[VIEW_DIRECTION(actor->facing)], 0);
            break;
        case TROLL_SWORD_SECOND:
            sprite->frameTable = troll_kind15_direction_frames;
            select_sprite_entry(sprite, troll_kind15_direction_frames[VIEW_DIRECTION(actor->facing)], 0);
            break;
        }
        g_dungeon_status.activity_counts.parts.pending_action_count--;
        body->action_phase++;
        create_tracked_attachment_sprite(body, position, sprite);
        return;

    case ACTOR_REST_WAIT:
        kind = actor->carried_item.subtype;
        switch (kind) {
        case TROLL_SWORD_THIRD:
            old_anim_table = sprite->frameTable;
            next_anim_table = troll_kind13_direction_frames;
            if (old_anim_table != next_anim_table) {
                sprite->frameTable = next_anim_table;
                select_sprite_entry(sprite, next_anim_table[VIEW_DIRECTION(actor->facing)], 0);
            }
            break;
        case TROLL_SWORD_FIRST:
            old_anim_table = sprite->frameTable;
            next_anim_table = troll_kind14_direction_frames;
            if (old_anim_table != next_anim_table) {
                sprite->frameTable = next_anim_table;
                select_sprite_entry(sprite, next_anim_table[VIEW_DIRECTION(actor->facing)], 0);
            }
            break;
        case TROLL_SWORD_SECOND:
            old_anim_table = sprite->frameTable;
            next_anim_table = troll_kind15_direction_frames;
            if (old_anim_table != next_anim_table) {
                sprite->frameTable = next_anim_table;
                select_sprite_entry(sprite, next_anim_table[VIEW_DIRECTION(actor->facing)], 0);
            }
            break;
        }

        if ((s16)get_entity_effect_value(actor, STATUS_SLEEP) == 0) {
            kind = actor->carried_item.subtype;
            switch (kind) {
            case TROLL_SWORD_THIRD:
                sprite->frameTable = troll_kind13_recovery_frames;
                select_sprite_entry(sprite, troll_kind13_recovery_frames[VIEW_DIRECTION(actor->facing)], 0);
                break;
            case TROLL_SWORD_FIRST:
                sprite->frameTable = troll_kind13_recovery_frames + 8;
                select_sprite_entry(sprite, troll_kind13_recovery_frames[VIEW_DIRECTION(actor->facing) + 8], 0);
                break;
            case TROLL_SWORD_SECOND:
                sprite->frameTable = troll_kind15_recovery_frames;
                select_sprite_entry(sprite, troll_kind15_recovery_frames[VIEW_DIRECTION(actor->facing)], 0);
                break;
            }
        } else {
            if (g_dungeon_status.flags & 0x1000) {
                return;
            }
            if (actor->hp_delta != 0 && begin_ready_actor_directional_action(body, position, sprite, 0) != 0) {
                return;
            }
            if (actor->mp == 0) {
                if (g_dungeon_status.flags & 0x2008) {
                    return;
                }
                advance_actor_pending_action(body, position, sprite, actor);
                return;
            }
            if (has_pending_actor_or_turn_action(actor) != 0) {
                return;
            }
            flags = actor->flags1C;
            if (flags & ACTOR_PUSH_PENDING) {
                begin_pushed_actor_move(body, position, sprite, actor);
                return;
            }
            if (flags & ACTOR_LIFTED) {
                begin_actor_move_to_target_facing(body, position, sprite, actor);
                update_directional_action_display(body, position, sprite, actor);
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
            if ((s16)get_entity_effect_value(actor, STATUS_SLEEP) != 0) {
                SpriteFrameState *player;
                player = &reference_tile_object;
                floor = sprite->room_index;
                if ((floor == player->room_index && floor >= 0) || get_tile_chebyshev_distance(player, sprite) < 2) {
                    if (!(generate_random_value() & 7)) {
                        clear_slots_of_type(actor, STATUS_SLEEP);
                    }
                }
            }

            if ((s16)get_entity_effect_value(actor, STATUS_SLEEP) != 0) {
                return;
            }
            kind = actor->carried_item.subtype;
            switch (kind) {
            case TROLL_SWORD_THIRD:
                sprite->frameTable = troll_kind13_recovery_frames;
                select_sprite_entry(sprite, troll_kind13_recovery_frames[VIEW_DIRECTION(actor->facing)], 0);
                break;
            case TROLL_SWORD_FIRST:
                sprite->frameTable = troll_kind14_recovery_frames;
                select_sprite_entry(sprite, troll_kind14_recovery_frames[VIEW_DIRECTION(actor->facing)], 0);
                break;
            case TROLL_SWORD_SECOND:
                sprite->frameTable = troll_kind15_recovery_frames;
                select_sprite_entry(sprite, troll_kind15_recovery_frames[VIEW_DIRECTION(actor->facing)], 0);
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

/* Updates the actor's directional animation and advances its action state. */
void update_actor_action_animation_state(ActorRecord *body, ObjectPosition *position, SpriteFrameState *animation, ActorRecord *actor)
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

        switch (actor->carried_item.subtype) {
        default:
            break;
        case TROLL_SWORD_THIRD:
            animation->frameTable = troll_kind13_direction_frames;
            frame_index = VIEW_DIRECTION(actor->facing);
            frame = frame_index + troll_kind13_direction_frames;
            select_sprite_entry(animation,
                *frame,
                0);
            break;
        case TROLL_SWORD_FIRST:
            animation->frameTable = troll_kind14_direction_frames;
            frame_index = VIEW_DIRECTION(actor->facing);
            frame = frame_index + troll_kind14_direction_frames;
            select_sprite_entry(animation,
                *frame,
                0);
            break;
        case TROLL_SWORD_SECOND:
            animation->frameTable = troll_kind15_direction_frames;
            frame_index = VIEW_DIRECTION(actor->facing);
            frame = frame_index + troll_kind15_direction_frames;
            select_sprite_entry(animation,
                *frame,
                0);
            break;
        }
        body->action_phase++;
        return;

    case ACTOR_REST_WAIT:
        switch (actor->carried_item.subtype) {
        default:
            break;
        case TROLL_SWORD_THIRD:
            current_table = animation->frameTable;
            dir_table = troll_kind13_direction_frames;
            if (current_table != dir_table) {
                animation->frameTable = dir_table;
                frame_index = VIEW_DIRECTION(actor->facing);
                frame = frame_index + dir_table;
                select_sprite_entry(animation,
                    *frame,
                    0);
            }
            break;
        case TROLL_SWORD_FIRST:
            current_table = animation->frameTable;
            dir_table = troll_kind14_direction_frames;
            if (current_table != dir_table) {
                animation->frameTable = dir_table;
                frame_index = VIEW_DIRECTION(actor->facing);
                frame = frame_index + dir_table;
                select_sprite_entry(animation,
                    *frame,
                    0);
            }
            break;
        case TROLL_SWORD_SECOND:
            current_table = animation->frameTable;
            dir_table = troll_kind15_direction_frames;
            if (current_table != dir_table) {
                animation->frameTable = dir_table;
                frame_index = VIEW_DIRECTION(actor->facing);
                frame = frame_index + dir_table;
                select_sprite_entry(animation,
                    *frame,
                    0);
            }
            break;
        }

        if (actor->mp != 0) {
            switch (actor->carried_item.subtype) {
            case TROLL_SWORD_THIRD:
                animation->frameTable = troll_kind13_recovery_frames;
                frame_index = VIEW_DIRECTION(actor->facing);
                frame = frame_index + troll_kind13_recovery_frames;
                select_sprite_entry(animation,
                    *frame,
                    0);
                break;
            case TROLL_SWORD_FIRST:
                animation->frameTable = troll_kind14_recovery_frames;
                frame_index = VIEW_DIRECTION(actor->facing);
                frame = frame_index + troll_kind14_recovery_frames;
                select_sprite_entry(animation,
                    *frame,
                    0);
                break;
            case TROLL_SWORD_SECOND:
                animation->frameTable = troll_kind15_recovery_frames;
                frame_index = VIEW_DIRECTION(actor->facing);
                frame = frame_index + troll_kind15_recovery_frames;
                select_sprite_entry(animation,
                    *frame,
                    0);
                break;
            }
        } else {
            s32 actor_flags;

            if (g_dungeon_status.flags & 0x1000) {
                return;
            }
            if (actor->hp_delta != 0) {
                if (begin_ready_actor_directional_action(body, position, animation, 0) != 0) {
                    return;
                }
            }
            if (has_pending_actor_or_turn_action(actor) != 0) {
                return;
            }
            actor_flags = actor->flags1C;

            if (actor_flags & ACTOR_PUSH_PENDING) {
                begin_pushed_actor_move(body, position, animation, actor);
                return;
            }
            if (actor_flags & ACTOR_LIFTED) {
                begin_actor_move_to_target_facing(body, position, animation, actor);
                update_directional_action_display(body, position, animation, actor);
                return;
            }
            if (actor->pending_turn_updates == 0) {
                return;
            }
            if (has_pending_actor_or_turn_action(actor) != 0) {
                if (check_entity_relation(actor,
                        NODE_BODY(primary_actor_record->previous_actor_header)) != 0) {
                    return;
                }
            }
            update_actor_status_and_mp(actor);
            on_actor_status_updated(actor);
            if (actor->mp == 0) {
                return;
            }
            switch (actor->carried_item.subtype) {
            case TROLL_SWORD_THIRD:
                animation->frameTable = troll_kind13_recovery_frames;
                frame_index = VIEW_DIRECTION(actor->facing);
                frame = frame_index + troll_kind13_recovery_frames;
                select_sprite_entry(animation,
                    *frame,
                    0);
                break;
            case TROLL_SWORD_FIRST:
                (animation ->frameTable) = troll_kind14_recovery_frames;
                frame_index = VIEW_DIRECTION(actor->facing);
                frame = frame_index + troll_kind14_recovery_frames;
                select_sprite_entry(animation,
                    *frame,
                    0);
                break;
            case TROLL_SWORD_SECOND:
                (animation ->frameTable) = troll_kind15_recovery_frames;
                frame_index = VIEW_DIRECTION(actor->facing);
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
 * Selects Troll's normal or status frames for the sword (enum TrollSword) and current MP, then updates
 * movement and floor traps.
 */
void update_directional_action_display(ActorRecord *body, ObjectPosition *position, SpriteFrameState *display, ActorRecord *actor)
{
    u8 *selected_table;
    u8 *current_table;
    u8 kind;
    s32 direction_index;

    kind = actor->carried_item.subtype;
    switch (kind) {
    case TROLL_SWORD_THIRD:
        if ((actor->flags1C & ACTOR_ASLEEP) != 0 || actor->mp == 0) {
            current_table = display->frameTable;
            selected_table = troll_kind13_direction_frames;
        } else {
            current_table = display->frameTable;
            selected_table = troll_frame_set_1;
        }
        if (current_table != selected_table) {
            display->frameTable = selected_table;
            direction_index = (g_game_work.view.camera_rotation.parts.viewAngle + actor->facing + 0x100) >> 9;
            select_sprite_entry(display, selected_table[direction_index & 7], 0);
        }
        break;

    case TROLL_SWORD_FIRST:
        if ((actor->flags1C & ACTOR_ASLEEP) != 0 || actor->mp == 0) {
            current_table = display->frameTable;
            selected_table = troll_kind14_direction_frames;
        } else {
            current_table = display->frameTable;
            selected_table = troll_frame_set_2;
        }
        if (current_table != selected_table) {
            display->frameTable = selected_table;
            direction_index = (g_game_work.view.camera_rotation.parts.viewAngle + actor->facing + 0x100) >> 9;
            select_sprite_entry(display, selected_table[direction_index & 7], 0);
        }
        break;

    case TROLL_SWORD_SECOND:
        if ((actor->flags1C & ACTOR_ASLEEP) != 0 || actor->mp == 0) {
            current_table = display->frameTable;
            selected_table = troll_kind15_direction_frames;
        } else {
            current_table = display->frameTable;
            selected_table = troll_frame_set_3;
        }
        if (current_table != selected_table) {
            display->frameTable = selected_table;
            direction_index = (g_game_work.view.camera_rotation.parts.viewAngle + actor->facing + 0x100) >> 9;
            select_sprite_entry(display, *(u8 *)((direction_index & 7) + (unsigned long)selected_table), 0); /* BYTES: the offset is added to the table address by hand; indexing the table adds them in the other order. */
        }
        break;

    default:
        break;
    }

    if (update_actor_transform_from_parent(body, position, display, actor) != 0) {
        if (check_actor_floor_trap(display, actor) > 0) {
            body->action_callback.handler = update_troll_behavior;
        }
        return;
    }

    switch (actor->carried_item.subtype) {
    case TROLL_SWORD_THIRD:
        if (display->frameTable != troll_kind13_direction_frames ||
            (actor->flags1C & (ACTOR_MP_EMPTY | ACTOR_ASLEEP)) != 0) {
            return;
        }
        display->frameTable = troll_stored_path_frames;
        direction_index = (g_game_work.view.camera_rotation.parts.viewAngle + actor->facing + 0x100) >> 9;
        select_sprite_entry(display, troll_stored_path_frames[direction_index & 7], 0);
        return;
    case TROLL_SWORD_FIRST:
        if (display->frameTable != troll_kind14_direction_frames ||
            (actor->flags1C & (ACTOR_MP_EMPTY | ACTOR_ASLEEP)) != 0) {
            return;
        }
        display->frameTable = troll_frame_set;
        direction_index = (g_game_work.view.camera_rotation.parts.viewAngle + actor->facing + 0x100) >> 9;
        select_sprite_entry(display, troll_frame_set[direction_index & 7], 0);
        return;
    case TROLL_SWORD_SECOND:
        if (display->frameTable != troll_kind15_direction_frames ||
            (actor->flags1C & (ACTOR_MP_EMPTY | ACTOR_ASLEEP)) != 0) {
            return;
        }
        display->frameTable = troll_frame_set_4;
        direction_index = (g_game_work.view.camera_rotation.parts.viewAngle + actor->facing + 0x100) >> 9;
        select_sprite_entry(display, troll_frame_set_4[direction_index & 7], 0);
        return;
    default:
        return;
    }

}
