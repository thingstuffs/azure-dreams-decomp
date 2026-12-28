#include "engine/graphics/select_sprite_entry_api.h"
#include "engine/entity.h"
#include "shared/dungeon_floor.h"
#include "shared/game_state.h"
#include "dungeon/monster/baloon_frames.h"
#include "common.h"
#include "dungeon/actor/action_control_dispatch_g00352.h"
#include "dungeon/monster/baloon.h"
#include "shared/sprite_frame_state.h"
#include "shared/object_node.h"
#include "shared/tile_object.h"
#include "shared/entity_objects.h"
#include "shared/entity.h"
#include "shared/record_ptrs.h"
#include "shared/game_work.h"
#include "shared/dungeon_status.h"
#include "dungeon/player.h"
#include "dungeon/player/item.h"
#include "engine/texture.h"
#include "engine/resource.h"
#include "dungeon/item/effect.h"
#include "dungeon/item.h"
#include "dungeon/item/message.h"
#include "dungeon/system.h"
#include "dungeon/data.h"





#include "dungeon/actor/spend_actor_mp_api.h"
#include "shared/actor_action_flags.h"
#include "shared/actor_status_flags.h"
#include "dungeon/actor/state_ids.h"
#include "dungeon/level/movement_limits.h"
#include "dungeon/level/terrain_surface_height_api.h"

/* ActorRecord.action_phase of the ride: Baloon carries the player to the next floor. */
enum BaloonRidePhase {
    BALOON_RIDE_BEGIN = 0, /* set the ticks by the distance to the player, spend MP */
    BALOON_RIDE_APPROACH = 1, /* fly to the player */
    BALOON_RIDE_POSE = 2, /* set the hop frames */
    BALOON_RIDE_GRAB = 3, /* hold the pose for eight ticks, then hold the player */
    BALOON_RIDE_LIFT = 4, /* rise with the player for 28 ticks */
    BALOON_RIDE_LIFTED = 5, /* one tick more */
    BALOON_RIDE_NEXT_FLOOR = 6, /* ask for the next floor */
    BALOON_RIDE_REFUSE = 7, /* the level is too low or this is the top floor: let the player go with a message */
    BALOON_RIDE_RETURN = 8, /* fly back to the own tile */
    BALOON_RIDE_FINISH = 9, /* stand on the own tile, give control back */
    BALOON_RIDE_LEAVING = 20, /* wait until the floor changes */
};

/* Runs Baloon's ride up the tower for 32 MP: flies to the player, lifts them, saves the party and moves to the next
 * floor. On the story's top floor, or with a level below the floor number, it refuses with a message and flies
 * back. */
void update_baloon_floor_ascent(ActorRecord *body, ObjectPosition *motion, SpriteFrameState *sprite, ActorRecord *actor)
{
    ActorRecord *effect_actor;
    s32 tile_dx;
    s32 tile_dy;
    s16 old_timer;
    ActorRecord *player;
    ObjectPosition *scene;
    s32 fall_speed;
    GameState *counter_page;
    u8 map_id;
    s32 next_floor;
    ActorRecord *scene_actor;
    ObjectNodeHeader *scene_base;
    u16 height;
    /* Written this way to match the original; the simpler form does not. */
    s32 slot;
    s32 companion_type;
    s32 facing;
    void *text_end;
    s32 ticks_left;
    s32 target_x;
    s32 target_y;
    s32 target_z;
    s32 approach_ticks;
    s32 return_ticks;
    s32 direction;
    void *text_start;
    ActorRecord *companion;

    switch (body->action_phase) {
    case BALOON_RIDE_BEGIN:
        effect_actor = actor;
        tile_dx = reference_tile_object.tile_x - sprite->tile_x;
        tile_dx = __builtin_abs(tile_dx);
        tile_dy = reference_tile_object.tile_y - sprite->tile_y;
        tile_dy = __builtin_abs(tile_dy);
        body->action_timer = ((tile_dx + tile_dy) * 4) + 9;
        body->action_phase++;
        spend_actor_mp(effect_actor, MP_POINTS(32));

        if (reference_tile_object.tile_x == sprite->tile_x) {
            if (reference_tile_object.tile_y > sprite->tile_y) {
                direction = 2;
            } else {
                direction = 6;
            }
        } else if (reference_tile_object.tile_y == sprite->tile_y) {
            direction = (sprite->tile_x >= reference_tile_object.tile_x) * 4;
        } else if (sprite->tile_x < reference_tile_object.tile_x) {
            if (sprite->tile_y < reference_tile_object.tile_y) {
                direction = 1;
            } else {
                direction = 7;
            }
        } else if (sprite->tile_y < reference_tile_object.tile_y) {
            direction = 3;
        } else {
            direction = 5;
        }
        actor->creature.facing = direction << 9;

        if ((GAME_STATE->dungeon_mode_state != DUNGEON_MODE_STORY) || (current_dungeon_floor != DUNGEON_TOP_FLOOR)) {
            if (actor->creature.level >= current_dungeon_floor) {
                for (slot = 0; slot < 2; slot++) {
                    companion = dungeon_player_actor->tail.player.familiars[slot];
                    if ((companion != 0) && (companion != actor)) {
                        companion_type = get_entity_class(companion);
                        create_orbiting_teleport_effect(companion, teleport_hue_by_class[companion_type], slot, 0);
                    }
                }
            }
        }

    /* fallthrough */
    case BALOON_RIDE_APPROACH:
        target_x = tile_center(reference_tile_object.tile_x) << 16;
        target_y = tile_center(reference_tile_object.tile_y) << 16;
        target_z = view_reference_entity.z.v - 0x600000;
        approach_ticks = body->action_timer;
        if (approach_ticks >= 0xE) {
            motion->velocity_x.v = (target_x
                - motion->x.v) / (approach_ticks - 9);
            motion->velocity_y.v = (target_y - motion->y.v) /
                (body->action_timer - 9);
            motion->velocity_z.v = (target_z - body->height_offset.value) /
                (body->action_timer - 9);
        } else if (approach_ticks >= 0xB) {
            motion->velocity_x.v = (target_x
                - motion->x.v) / (approach_ticks - 7);
            motion->velocity_y.v = (target_y - motion->y.v) /
                (body->action_timer - 7);
            motion->velocity_z.v = (target_z - body->height_offset.value) /
                (body->action_timer - 7);
        } else if (approach_ticks >= 5) {
            motion->velocity_x.v = (target_x
                - motion->x.v) / (approach_ticks - 2);
            motion->velocity_y.v = (target_y - motion->y.v) /
                (body->action_timer - 2);
            motion->velocity_z.v = (target_z - body->height_offset.value) /
                (body->action_timer - 2);
        } else {
            motion->velocity_x.v = (target_x
                - motion->x.v) / approach_ticks;
            motion->velocity_y.v = (target_y - motion->y.v) /
                body->action_timer;
            motion->velocity_z.v = (target_z - body->height_offset.value) /
                body->action_timer;
        }
        ticks_left = (u16)body->action_timer - 1;
        body->action_timer = ticks_left;
        if ((ticks_left << 16) != 0) {
            return;
        }
        body->action_timer = 0;
        body->action_phase++;
        motion->velocity_x.v = motion->velocity_y.v = motion->velocity_z.v = 0;
        return;

    case BALOON_RIDE_POSE:
        sprite->frameTable = baloon_hop_frames;
        facing = (g_game_work.view.camera_rotation.parts.viewAngle + actor->creature.facing + ANGLE_STEP / 2) >> DIRECTION_SHIFT;
        select_sprite_entry(sprite, baloon_hop_frames[facing & DIRECTION_MASK], 0);
        body->action_timer = 0;
        body->action_phase++;
        clear_player_linked_action_flags();
        return;

    case BALOON_RIDE_GRAB:
        old_timer = body->action_timer++;
        if (old_timer < 7) {
            return;
        }
        body->action_phase++;
        player = dungeon_player_actor;

        body->action_timer = 0;
        player->creature.property_flags |= ACTOR_MOTION_HELD;
        play_sound_if_enabled(0x603);
        return;

    case BALOON_RIDE_LIFT:
        scene = &view_reference_entity;
        fall_speed = 0xFFF40000;

        motion->velocity_z.v = fall_speed;
        scene->z.v += fall_speed;
        old_timer = body->action_timer++;
        if (old_timer < 0x1B) {
            return;
        }
        body->action_timer = 0;

        if ((GAME_STATE->dungeon_mode_state == DUNGEON_MODE_STORY) && (current_dungeon_floor == DUNGEON_TOP_FLOOR)) {
            body->action_phase = BALOON_RIDE_REFUSE;
        } else if (actor->creature.level >= current_dungeon_floor) {
            body->action_phase++;
        } else {
            body->action_phase = BALOON_RIDE_REFUSE;
        }
        return;

    case BALOON_RIDE_LIFTED:
        body->action_timer = 0;
        body->action_phase++;
        return;

    case BALOON_RIDE_NEXT_FLOOR:
        snapshot_inventory_and_familiars((dungeon_player_actor));
        snapshot_inventory_familiar_records();
        set_music_hold_for_floor_change();

        counter_page = GAME_STATE;
        map_id = current_scene;

        next_floor = (u16)floor_generation_state.floor_number + 1; counter_page->dungeon_floor++;
        floor_generation_state.floor_number = next_floor;
        request_scene_dispatch_state(map_id);
        mark_sprite_resources_for_purge();
        motion->velocity_z.v = 0;
        motion->velocity_y.v = 0;
        motion->velocity_x.v = 0;
        body->action_timer = 0;
        body->action_phase = BALOON_RIDE_LEAVING;
        actor->creature.action_flags &= ACTOR_ACTION_CLEAR_PENDING_MASK;
        break;

    case BALOON_RIDE_REFUSE:
        player = dungeon_player_actor;


        scene_base = &scene_object_list_anchor;
        scene_actor = NODE_BODY(scene_base);
        player->creature.property_flags &= ~ACTOR_MOTION_HELD;
        height = view_reference_entity.z.w.i - scene_actor->creature.ground_height;
        player->height_offset.parts.high = height;
        scene_actor->creature.ground_height = height;
        scene_actor->creature.state_flags |= ACTOR_REFRESH_GROUND;
        {
            s16 *timer = &body->action_timer;
            *timer = 0x28;
        }
        body->action_phase++;

        if ((GAME_STATE->dungeon_mode_state != DUNGEON_MODE_STORY) || (current_dungeon_floor != DUNGEON_TOP_FLOOR)) {
            text_start = get_unused_text_buffer();
            text_end = expand_text_control_codes(dungeon_baloon_ascent_lead_message, text_start);
            text_end = write_text_byte_and_advance(SCRIPT_OP_NEW_LINE, text_end);
            text_end = expand_text_control_codes(dungeon_baloon_ascent_impossible_message, text_end);
            text_end = write_text_byte_and_advance(SCRIPT_OP_NEW_LINE, text_end);
            text_end = expand_text_control_codes(dungeon_baloon_ascent_with_infix_message, text_end);
            text_end = append_entity_display_text(actor, text_end);
            text_end = expand_text_control_codes(dungeon_baloon_ascent_current_level_tail_message, text_end);
        } else {
            text_start = get_unused_text_buffer();
            text_end = expand_text_control_codes(dungeon_baloon_ascent_top_floor_message, text_start);
        }
        clear_byte_and_advance(text_end);
        display_text_with_fullwidth_adjustment(text_start);

    /* fallthrough */
    case BALOON_RIDE_RETURN:
        target_x = tile_center(sprite->tile_x) << 16;
        target_y = tile_center(sprite->tile_y) << 16;
        target_z = (body->tail.scratch.baloon.saved_ground_height + HOVER_HEIGHT) << 16;
        return_ticks = body->action_timer;
        if (return_ticks >= 0xE) {
            motion->velocity_x.v = (target_x - motion->x.v) / (return_ticks
                - 9);
            motion->velocity_y.v = (target_y - motion->y.v) /
                (body->action_timer - 9);
            motion->velocity_z.v = (target_z - body->height_offset.value) /
                (body->action_timer - 9);
        } else if (return_ticks >= 0xB) {
            motion->velocity_x.v = (target_x - motion->x.v) / (return_ticks
                - 7);
            motion->velocity_y.v = (target_y - motion->y.v) /
                (body->action_timer - 7);
            motion->velocity_z.v = (target_z - body->height_offset.value) /
                (body->action_timer - 7);
        } else if (return_ticks >= 5) {
            motion->velocity_x.v = (target_x - motion->x.v) / (return_ticks
                - 2);
            motion->velocity_y.v = (target_y - motion->y.v) /
                (body->action_timer - 2);
            motion->velocity_z.v = (target_z - body->height_offset.value) /
                (body->action_timer - 2);
        } else {
            motion->velocity_x.v = (target_x - motion->x.v) / return_ticks;
            motion->velocity_y.v = (target_y - motion->y.v) /
                body->action_timer;
            motion->velocity_z.v = (target_z - body->height_offset.value) /
                body->action_timer;
        }

        ticks_left = (u16)body->action_timer - 1;
        body->action_timer = ticks_left;
        if ((ticks_left << 16) != 0) {
            return;
        }
        body->action_timer = 0;
        body->action_phase++;
        motion->velocity_x.v = motion->velocity_y.v = motion->velocity_z.v = 0;
        return;

    case BALOON_RIDE_FINISH:
        motion->velocity_x.v = motion->velocity_y.v = motion->velocity_z.v = 0;
        body->action_callback.handler = update_baloon_turn_action;
        body->action_id = ACTOR_STATE_NO_OP;
        g_dungeon_status.active_actor = 0;
        actor->creature.state_flags |= ACTOR_HOVERING;
        body->action_state_flags &= ~ACTION_NO_GRAVITY;
        sprite->frameTable = baloon_default_frames;
        facing = (g_game_work.view.camera_rotation.parts.viewAngle + actor->creature.facing + ANGLE_STEP / 2) >> DIRECTION_SHIFT;
        select_sprite_entry(sprite, baloon_default_frames[facing & DIRECTION_MASK], 0);
        sprite->frame_ticks = 1;
        body->action_work.parts.high = 0;
        body->action_count = 0;
        body->height_offset.parts.high = HOVER_HEIGHT;
        actor->creature.ground_height = body->tail.scratch.baloon.saved_ground_height;
        motion->x.w.i = tile_center(sprite->tile_x);
        motion->y.w.i = tile_center(sprite->tile_y);
        motion->z.w.i = actor->creature.ground_height +
            body->height_offset.parts.high - body->action_work.parts.high;

        actor->creature.action_flags &= ACTOR_ACTION_CLEAR_PENDING_MASK;

    /* fallthrough */
    case BALOON_RIDE_LEAVING:
    default:
        break;
    }
}

#undef FIELD
