#include "shared/item_ids.h"
#include "engine/graphics/select_sprite_entry_api.h"
#include "engine/entity/effect_slots.h"
#include "shared/entity.h"
#include "shared/actor_status_flags.h"
#include "shared/actor_status_ids.h"
/* Troll's sleep, MP recovery and motion while carried, with facing frames for the weapon it holds (sword, hammer or
 * bow gun). */
#include "shared/sprite_frame_state.h"
#include "dungeon/actor/state_ids.h"
#include "dungeon/monster/troll/troll_sleep_mp_recovery_and_carried_motion.h"
#include "dungeon/level.h"
#include "shared/sprite_frame_state.h"
#include "dungeon/monster/troll.h"
#include "dungeon/actor/state.h"
#include "dungeon/actor/awareness.h"

/* Runs Troll's sleep and waking with the frames of its weapon. */
void update_sleeping_troll(ActorRecord *body, ObjectPosition *position, SpriteFrameState *sprite,
                           ActorRecord *actor_in) {
    u8 *next_anim_table;
    u8 *old_anim_table;
    ActorRecord *actor;
    s32 actor_flags;
    s32 weapon_subtype;
    s8 room_index;

    actor = actor_in;
    switch (body->action_phase) {
    case ACTOR_REST_BEGIN:
        if (!(sprite->flags & (SPRITE_ANIM_DONE | SPRITE_OFFSCREEN))) {
            return;
        }
        weapon_subtype = actor->creature.carried_item.subtype;
        switch (weapon_subtype) {
        case ITEM_TROLL_SWORD:
            SELECT_VIEW_FRAMES(sprite, troll_sword_sleep_direction_frames, actor->creature.facing);
            break;
        case ITEM_HAMMER:
            SELECT_VIEW_FRAMES(sprite, troll_hammer_sleep_direction_frames, actor->creature.facing);
            break;
        case ITEM_BOW_GUN:
            SELECT_VIEW_FRAMES(sprite, troll_bow_gun_sleep_direction_frames, actor->creature.facing);
            break;
        }
        g_dungeon_status.activity_counts.parts.pending_action_count--;
        body->action_phase++;
        create_tracked_attachment_sprite(body, position, sprite);
        return;

    case ACTOR_REST_WAIT:
        weapon_subtype = actor->creature.carried_item.subtype;
        switch (weapon_subtype) {
        case ITEM_TROLL_SWORD:
            old_anim_table = sprite->frameTable;
            next_anim_table = troll_sword_sleep_direction_frames;
            if (old_anim_table != next_anim_table) {
                SELECT_VIEW_FRAMES(sprite, next_anim_table, actor->creature.facing);
            }
            break;
        case ITEM_HAMMER:
            old_anim_table = sprite->frameTable;
            next_anim_table = troll_hammer_sleep_direction_frames;
            if (old_anim_table != next_anim_table) {
                SELECT_VIEW_FRAMES(sprite, next_anim_table, actor->creature.facing);
            }
            break;
        case ITEM_BOW_GUN:
            old_anim_table = sprite->frameTable;
            next_anim_table = troll_bow_gun_sleep_direction_frames;
            if (old_anim_table != next_anim_table) {
                SELECT_VIEW_FRAMES(sprite, next_anim_table, actor->creature.facing);
            }
            break;
        }

        if (get_entity_effect_value(&actor->creature, STATUS_SLEEP) == 0) {
            weapon_subtype = actor->creature.carried_item.subtype;
            switch (weapon_subtype) {
            case ITEM_TROLL_SWORD:
                SELECT_VIEW_FRAMES(sprite, troll_sword_wake_direction_frames, actor->creature.facing);
                break;
            case ITEM_HAMMER:
                sprite->frameTable = troll_sword_wake_direction_frames + 8;
                select_sprite_entry(sprite,
                                    troll_sword_wake_direction_frames[VIEW_DIRECTION(actor->creature.facing) + 8], 0);
                break;
            case ITEM_BOW_GUN:
                SELECT_VIEW_FRAMES(sprite, troll_bow_gun_wake_direction_frames, actor->creature.facing);
                break;
            }
        } else {
            if (g_dungeon_status.flags & TURN_ACTORS_MOVE) {
                return;
            }
            if (actor->creature.hp_delta != 0 && apply_healing_or_begin_recoil(body, position, sprite, NULL) != 0) {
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
            actor_flags = actor->creature.state_flags;
            if (actor_flags & ACTOR_PUSH_PENDING) {
                begin_pushed_actor_move(body, position, sprite, actor);
                return;
            }
            if (actor_flags & ACTOR_LIFTED) {
                begin_carried_actor_state(body, position, sprite, actor);
                update_carried_troll(body, position, sprite, actor);
                return;
            }
            if (actor->creature.pending_turn_updates == 0) {
                return;
            }
            if (has_pending_actor_or_turn_action(actor) != 0) {
                if (move_actor_after_in_turn_order(
                        actor, NODE_BODY(primary_actor_record->creature.previous_actor_header)) != 0) {
                    return;
                }
            }
            update_actor_status_and_mp(actor);
            on_actor_status_updated(actor);
            if (get_entity_effect_value(&actor->creature, STATUS_SLEEP) != 0) {
                SpriteFrameState *player_sprite;
                player_sprite = &reference_tile_object;
                room_index = sprite->room_index;
                if ((room_index == player_sprite->room_index && room_index >= 0) ||
                    get_tile_chebyshev_distance(player_sprite, sprite) < WAKE_RANGE_TILES) {
                    if (!(generate_random_value() & SLEEP_WAKE_ROLL_MASK)) {
                        end_actor_status_effects(actor, STATUS_SLEEP);
                    }
                }
            }

            if (get_entity_effect_value(&actor->creature, STATUS_SLEEP) != 0) {
                return;
            }
            weapon_subtype = actor->creature.carried_item.subtype;
            switch (weapon_subtype) {
            case ITEM_TROLL_SWORD:
                SELECT_VIEW_FRAMES(sprite, troll_sword_wake_direction_frames, actor->creature.facing);
                break;
            case ITEM_HAMMER:
                SELECT_VIEW_FRAMES(sprite, troll_hammer_wake_direction_frames, actor->creature.facing);
                break;
            case ITEM_BOW_GUN:
                SELECT_VIEW_FRAMES(sprite, troll_bow_gun_wake_direction_frames, actor->creature.facing);
                break;
            }
        }

        if (sprite->flags & SPRITE_OFFSCREEN) {
            body->action_callback.handler = update_troll_turn;
            return;
        }
        g_dungeon_status.activity_counts.parts.pending_action_count++;
        body->action_phase++;

        return;

    case ACTOR_REST_END:
        if (sprite->flags & (SPRITE_ANIM_DONE | SPRITE_OFFSCREEN)) {
            g_dungeon_status.activity_counts.parts.pending_action_count--;
            body->action_callback.handler = update_troll_turn;
        }
        return;

    default:
        return;
    }
}

/* Keeps Troll in the frames for its weapon while its MP is zero, handling damage, pushes, lifts and turns; then
 * recovers and resumes its behavior. */
void wait_troll_mp_recovery(ActorRecord *body, ObjectPosition *position, SpriteFrameState *sprite, ActorRecord *actor) {
    switch (body->action_phase) {
    case ACTOR_REST_BEGIN:
        if (!(sprite->flags & (SPRITE_ANIM_DONE | SPRITE_OFFSCREEN))) {
            return;
        }
        g_dungeon_status.activity_counts.parts.pending_action_count--;

        switch (actor->creature.carried_item.subtype) {
        default:
            break;
        case ITEM_TROLL_SWORD:
            SELECT_VIEW_FRAMES(sprite, troll_sword_sleep_direction_frames, actor->creature.facing);
            break;
        case ITEM_HAMMER:
            SELECT_VIEW_FRAMES(sprite, troll_hammer_sleep_direction_frames, actor->creature.facing);
            break;
        case ITEM_BOW_GUN:
            SELECT_VIEW_FRAMES(sprite, troll_bow_gun_sleep_direction_frames, actor->creature.facing);
            break;
        }
        body->action_phase++;
        return;

    case ACTOR_REST_WAIT:
        switch (actor->creature.carried_item.subtype) {
        default:
            break;
        case ITEM_TROLL_SWORD:
            if (sprite->frameTable != troll_sword_sleep_direction_frames) {
                SELECT_VIEW_FRAMES(sprite, troll_sword_sleep_direction_frames, actor->creature.facing);
            }
            break;
        case ITEM_HAMMER:
            if (sprite->frameTable != troll_hammer_sleep_direction_frames) {
                SELECT_VIEW_FRAMES(sprite, troll_hammer_sleep_direction_frames, actor->creature.facing);
            }
            break;
        case ITEM_BOW_GUN:
            if (sprite->frameTable != troll_bow_gun_sleep_direction_frames) {
                SELECT_VIEW_FRAMES(sprite, troll_bow_gun_sleep_direction_frames, actor->creature.facing);
            }
            break;
        }

        if (actor->creature.mp != 0) {
            switch (actor->creature.carried_item.subtype) {
            case ITEM_TROLL_SWORD:
                SELECT_VIEW_FRAMES(sprite, troll_sword_wake_direction_frames, actor->creature.facing);
                break;
            case ITEM_HAMMER:
                SELECT_VIEW_FRAMES(sprite, troll_hammer_wake_direction_frames, actor->creature.facing);
                break;
            case ITEM_BOW_GUN:
                SELECT_VIEW_FRAMES(sprite, troll_bow_gun_wake_direction_frames, actor->creature.facing);
                break;
            }
        } else {
            s32 actor_flags;

            if (g_dungeon_status.flags & TURN_ACTORS_MOVE) {
                return;
            }
            if (actor->creature.hp_delta != 0) {
                if (apply_healing_or_begin_recoil(body, position, sprite, NULL) != 0) {
                    return;
                }
            }
            if (has_pending_actor_or_turn_action(actor) != 0) {
                return;
            }
            actor_flags = actor->creature.state_flags;

            if (actor_flags & ACTOR_PUSH_PENDING) {
                begin_pushed_actor_move(body, position, sprite, actor);
                return;
            }
            if (actor_flags & ACTOR_LIFTED) {
                begin_carried_actor_state(body, position, sprite, actor);
                update_carried_troll(body, position, sprite, actor);
                return;
            }
            if (actor->creature.pending_turn_updates == 0) {
                return;
            }
            if (has_pending_actor_or_turn_action(actor) != 0) {
                if (move_actor_after_in_turn_order(
                        actor, NODE_BODY(primary_actor_record->creature.previous_actor_header)) != 0) {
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
                SELECT_VIEW_FRAMES(sprite, troll_sword_wake_direction_frames, actor->creature.facing);
                break;
            case ITEM_HAMMER:
                SELECT_VIEW_FRAMES(sprite, troll_hammer_wake_direction_frames, actor->creature.facing);
                break;
            case ITEM_BOW_GUN:
                SELECT_VIEW_FRAMES(sprite, troll_bow_gun_wake_direction_frames, actor->creature.facing);
                break;
            }
        }

increment_counter:
        g_dungeon_status.activity_counts.parts.pending_action_count++;
increment_state:
        body->action_phase++;
        return;

    case ACTOR_REST_END:
        if (!(sprite->flags & (SPRITE_ANIM_DONE | SPRITE_OFFSCREEN))) {
            return;
        }
        g_dungeon_status.activity_counts.parts.pending_action_count--;
        body->action_callback.handler = update_troll_turn;
        return;

    default:
        return;
    }
}

/*
 * Selects Troll's normal or status frames for the sword (SwordId) and current MP, then updates
 * movement and floor traps.
 */
void update_carried_troll(ActorRecord *body, ObjectPosition *position, SpriteFrameState *sprite, ActorRecord *actor) {
    u8 weapon_subtype;
    s32 direction_index;

    weapon_subtype = actor->creature.carried_item.subtype;
    switch (weapon_subtype) {
    case ITEM_TROLL_SWORD:
        if ((actor->creature.state_flags & ACTOR_ASLEEP) != 0 || actor->creature.mp == 0) {
            if (sprite->frameTable != troll_sword_sleep_direction_frames) {
                SELECT_VIEW_FRAMES(sprite, troll_sword_sleep_direction_frames, actor->creature.facing);
            }
        } else {
            if (sprite->frameTable != troll_sword_idle_direction_frames) {
                SELECT_VIEW_FRAMES(sprite, troll_sword_idle_direction_frames, actor->creature.facing);
            }
        }
        break;

    case ITEM_HAMMER:
        if ((actor->creature.state_flags & ACTOR_ASLEEP) != 0 || actor->creature.mp == 0) {
            if (sprite->frameTable != troll_hammer_sleep_direction_frames) {
                SELECT_VIEW_FRAMES(sprite, troll_hammer_sleep_direction_frames, actor->creature.facing);
            }
        } else {
            if (sprite->frameTable != troll_hammer_idle_direction_frames) {
                SELECT_VIEW_FRAMES(sprite, troll_hammer_idle_direction_frames, actor->creature.facing);
            }
        }
        break;

    case ITEM_BOW_GUN:
        if ((actor->creature.state_flags & ACTOR_ASLEEP) != 0 || actor->creature.mp == 0) {
            if (sprite->frameTable != troll_bow_gun_sleep_direction_frames) {
                SELECT_VIEW_FRAMES(sprite, troll_bow_gun_sleep_direction_frames, actor->creature.facing);
            }
        } else {
            if (sprite->frameTable != troll_bow_gun_idle_direction_frames) {
                SELECT_VIEW_FRAMES(sprite, troll_bow_gun_idle_direction_frames, actor->creature.facing);
            }
        }
        break;

    default:
        break;
    }

    if (update_carried_actor(body, position, sprite, actor) != 0) {
        if (check_actor_floor_trap(sprite, actor) > 0) {
            body->action_callback.handler = update_troll_turn;
        }
        return;
    }

    switch (actor->creature.carried_item.subtype) {
    case ITEM_TROLL_SWORD:
        if (sprite->frameTable != troll_sword_sleep_direction_frames ||
            (actor->creature.state_flags & (ACTOR_MP_EMPTY | ACTOR_ASLEEP)) != 0) {
            return;
        }
        sprite->frameTable = troll_sword_move_direction_frames;
        direction_index =
            (g_game_work.view.camera_rotation.parts.viewAngle + actor->creature.facing + ANGLE_STEP / 2) >>
            DIRECTION_SHIFT;
        select_sprite_entry(sprite, troll_sword_move_direction_frames[direction_index & DIRECTION_MASK], 0);
        return;
    case ITEM_HAMMER:
        if (sprite->frameTable != troll_hammer_sleep_direction_frames ||
            (actor->creature.state_flags & (ACTOR_MP_EMPTY | ACTOR_ASLEEP)) != 0) {
            return;
        }
        sprite->frameTable = troll_hammer_move_direction_frames;
        direction_index =
            (g_game_work.view.camera_rotation.parts.viewAngle + actor->creature.facing + ANGLE_STEP / 2) >>
            DIRECTION_SHIFT;
        select_sprite_entry(sprite, troll_hammer_move_direction_frames[direction_index & DIRECTION_MASK], 0);
        return;
    case ITEM_BOW_GUN:
        if (sprite->frameTable != troll_bow_gun_sleep_direction_frames ||
            (actor->creature.state_flags & (ACTOR_MP_EMPTY | ACTOR_ASLEEP)) != 0) {
            return;
        }
        sprite->frameTable = troll_bow_gun_move_direction_frames;
        direction_index =
            (g_game_work.view.camera_rotation.parts.viewAngle + actor->creature.facing + ANGLE_STEP / 2) >>
            DIRECTION_SHIFT;
        select_sprite_entry(sprite, troll_bow_gun_move_direction_frames[direction_index & DIRECTION_MASK], 0);
        return;
    default:
        return;
    }
}
