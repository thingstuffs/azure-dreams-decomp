#include "engine/graphics/select_sprite_entry_api.h"
#include "engine/entity.h"
#include "shared/dungeon_floor.h"
#include "shared/game_state.h"
#include "dungeon/monster/baloon_frames.h"
#include "common.h"
#include "dungeon/level/request_summit_movie_or_load_floor_module.h"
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
    BALOON_RIDE_REFUSE = 7, /* the level is too low or this is the story tower's top floor: let the player go with a message */
    BALOON_RIDE_RETURN = 8, /* fly back to the own tile */
    BALOON_RIDE_FINISH = 9, /* hover over the own tile again and give control back */
    BALOON_RIDE_LEAVING = 20, /* wait until the floor changes */
};

enum {
    BALOON_RIDE_BASE_MP = MP_POINTS(32),
    BALOON_TICKS_PER_TILE = 4,
    BALOON_APPROACH_BASE_TICKS = 9,
    BALOON_GRAB_HEIGHT = WORLD_UNITS(96),
    BALOON_GRAB_TICKS = 8,
    BALOON_GRAB_SOUND = 0x603,
    BALOON_LIFT_TICKS = 28,
    BALOON_LIFT_VELOCITY = WORLD_UNITS(-12),
    BALOON_RETURN_TICKS = 40,
    BALOON_IDLE_FIRST_FRAME_TICKS = 1
};

static __inline__ void start_next_ride_phase(ActorRecord *body, s16 ticks) {
    body->action_timer = ticks;
    body->action_phase++;
}

/* Count the current tick and report whether the wait continues. */
static __inline__ s32 advance_ride_wait(ActorRecord *body, s16 duration) {
    return body->action_timer++ < duration - 1;
}

/* Count horizontal and vertical tile steps separately, even on a diagonal. */
static __inline__ s32 baloon_approach_ticks(const SpriteFrameState *sprite) {
    s32 tile_dx = __builtin_abs(reference_tile_object.tile_x - sprite->tile_x);
    s32 tile_dy = __builtin_abs(reference_tile_object.tile_y - sprite->tile_y);

    return (tile_dx + tile_dy) * BALOON_TICKS_PER_TILE + BALOON_APPROACH_BASE_TICKS;
}

static __inline__ s32 direction_to_player(const SpriteFrameState *sprite) {
    /* Direction indices in dir_step_x and dir_step_y, relative to Baloon. */
    enum {
        NEG_X_NEG_Y = 5, NEG_Y = 6, POS_X_NEG_Y = 7,
        NEG_X       = 4,            POS_X       = 0,
        NEG_X_POS_Y = 3, POS_Y = 2, POS_X_POS_Y = 1
    };
    s32 direction;

    if (reference_tile_object.tile_x == sprite->tile_x) {
        /* Baloon faces -Y if the two tiles coincide. */
        direction = reference_tile_object.tile_y > sprite->tile_y ? POS_Y : NEG_Y;
    } else if (reference_tile_object.tile_y == sprite->tile_y) {
        direction = reference_tile_object.tile_x > sprite->tile_x ? POS_X : NEG_X;
    } else if (reference_tile_object.tile_x > sprite->tile_x) {
        direction = reference_tile_object.tile_y > sprite->tile_y ? POS_X_POS_Y : POS_X_NEG_Y;
    } else {
        direction = reference_tile_object.tile_y > sprite->tile_y ? NEG_X_POS_Y : NEG_X_NEG_Y;
    }
    return direction;
}

/* Only the first two slots are for deployed familiars. Their effects orbit
 * the player without counting down to an exit. */
static __inline__ void start_other_familiar_orbits(const ActorRecord *baloon) {
    enum { DEPLOYED_FAMILIAR_SLOTS = 2, ORBIT_NO_TIMEOUT = 0 };
    s32 slot;

    for (slot = 0; slot < DEPLOYED_FAMILIAR_SLOTS; slot++) {
        ActorRecord *companion = dungeon_player_actor->actor.tail.player.familiars[slot];

        if (companion != NULL && companion != baloon) {
            create_orbiting_teleport_effect(companion,
                                            teleport_hue_by_class[get_entity_class(companion)],
                                            slot, ORBIT_NO_TIMEOUT);
        }
    }
}

static __inline__ s32 fixed_tile_center(s32 tile) {
    return WORLD_UNITS(tile_center(tile));
}

static __inline__ void stop_baloon_motion(ObjectPosition *motion) {
    motion->velocity_x.v = motion->velocity_y.v = motion->velocity_z.v = 0;
}

/* begin_baloon_carry_up folds ground height into height_offset. Use it for Z
 * because the displayed position also includes the idle bob. */
static __inline__ void set_baloon_velocity(const ActorRecord *body, ObjectPosition *motion,
                                           s32 x, s32 y, s32 z, s32 reserved_ticks) {
    motion->velocity_x.v = (x - motion->x.v) / (body->action_timer - reserved_ticks);
    motion->velocity_y.v = (y - motion->y.v) / (body->action_timer - reserved_ticks);
    motion->velocity_z.v = (z - body->height_offset.value) / (body->action_timer - reserved_ticks);
}

/* Each leg starts with a shortened divisor. As the timer counts down,
 * reduce the reserve until the last four ticks use the full time left. */
static __inline__ void advance_baloon_flight(ActorRecord *body, ObjectPosition *motion,
                                             s32 target_x, s32 target_y, s32 target_z) {
    enum {
        EARLY_MIN_TICKS = 14, EARLY_RESERVE = 9,
        MID_MIN_TICKS   = 11, MID_RESERVE   = 7,
        LATE_MIN_TICKS  =  5, LATE_RESERVE  = 2
    };

    if (body->action_timer >= EARLY_MIN_TICKS) {
        set_baloon_velocity(body, motion, target_x, target_y, target_z, EARLY_RESERVE);
    } else if (body->action_timer >= MID_MIN_TICKS) {
        set_baloon_velocity(body, motion, target_x, target_y, target_z, MID_RESERVE);
    } else if (body->action_timer >= LATE_MIN_TICKS) {
        set_baloon_velocity(body, motion, target_x, target_y, target_z, LATE_RESERVE);
    } else {
        set_baloon_velocity(body, motion, target_x, target_y, target_z, 0);
    }

    /* The caller applies velocity after this update. Stop on the last tick. */
    if (--body->action_timer == 0) {
        start_next_ride_phase(body, 0);
        stop_baloon_motion(motion);
    }
}

static __inline__ void start_baloon_animation(SpriteFrameState *sprite, const ActorRecord *actor,
                                              u8 *frames) {
    s32 view_direction;

    sprite->frameTable = frames;
    view_direction = (g_game_work.view.camera_rotation.parts.viewAngle +
                      actor->creature.facing + ANGLE_STEP / 2) >> DIRECTION_SHIFT;
    select_sprite_entry(sprite, frames[view_direction & DIRECTION_MASK], 0);
}

static __inline__ void save_party_and_check_floor_music(void) {
    snapshot_inventory_and_familiars(dungeon_player_actor);
    snapshot_inventory_familiar_records();

    /* Decide whether to keep the music before either floor counter changes. */
    set_music_hold_for_floor_change();
}

/* The scene node also belongs to the player. Both height fields get the
 * same difference here. The player update adds them to calculate Z. */
static __inline__ void release_baloon_passenger(ActorRecord *player, ObjectNodeHeader *scene_node) {
    ActorRecord *scene_actor = NODE_BODY(scene_node);

    player->creature.property_flags &= ~ACTOR_MOTION_HELD;
    player->height_offset.parts.high = view_reference_entity.z.w.i - scene_actor->creature.ground_height;
    scene_actor->creature.ground_height = player->height_offset.parts.high;
    scene_actor->creature.state_flags |= ACTOR_REFRESH_GROUND;
}

static __inline__ u8 *append_baloon_message_line(const u8 *line, u8 *cursor) {
    cursor = expand_text_control_codes(line, cursor);
    return write_text_byte_and_advance(SCRIPT_OP_NEW_LINE, cursor);
}

/* Insert Baloon's display text only in the explanation about its level. */
static __inline__ void show_baloon_refusal(ActorRecord *actor) {
    void *message;
    u8 *cursor;

    if (GAME_STATE->dungeon_mode_state != DUNGEON_MODE_STORY ||
        current_dungeon_floor != DUNGEON_TOP_FLOOR) {
        message = get_unused_text_buffer();
        cursor = append_baloon_message_line(dungeon_baloon_ascent_lead_message, message);
        cursor = append_baloon_message_line(dungeon_baloon_ascent_impossible_message, cursor);
        cursor = expand_text_control_codes(dungeon_baloon_ascent_with_infix_message, cursor);
        cursor = append_entity_display_text(actor, cursor);
        cursor = expand_text_control_codes(dungeon_baloon_ascent_current_level_tail_message,
                                           cursor);
    } else {
        message = get_unused_text_buffer();
        cursor = expand_text_control_codes(dungeon_baloon_ascent_top_floor_message, message);
    }

    clear_byte_and_advance(cursor);
    display_text_with_fullwidth_adjustment(message);
}

/* Reset the idle bob and put Baloon over its own tile center. */
static __inline__ void restore_baloon_hover(ActorRecord *body, ObjectPosition *position,
                                            SpriteFrameState *sprite, ActorRecord *actor) {
    actor->creature.state_flags |= ACTOR_HOVERING;
    body->action_state_flags &= ~ACTION_NO_GRAVITY;
    start_baloon_animation(sprite, actor, baloon_direction_frames);
    sprite->frame_ticks = BALOON_IDLE_FIRST_FRAME_TICKS;
    body->action_work.parts.high = 0;
    body->action_count = 0;

    body->height_offset.parts.high = HOVER_HEIGHT;
    actor->creature.ground_height = body->tail.scratch.baloon.saved_ground_height;
    position->x.w.i = tile_center(sprite->tile_x);
    position->y.w.i = tile_center(sprite->tile_y);
    position->z.w.i = actor->creature.ground_height + body->height_offset.parts.high -
                    body->action_work.parts.high;
}

/* Runs Baloon's ride up the tower for 32 MP: flies to the player, lifts them, saves the party and moves to the next
 * floor. On the story's top floor, or with a level below the floor number, it refuses with a message and flies
 * back.
 * The dispatcher passes Baloon as both body (ride state) and actor (level, MP and facing). */
void update_baloon_floor_ascent(ActorRecord *body, ObjectPosition *position,
                                          SpriteFrameState *sprite, ActorRecord *actor) {
    s32 target_x;
    s32 target_y;
    s32 target_z;

    switch (body->action_phase) {
    case BALOON_RIDE_BEGIN:
        start_next_ride_phase(body, baloon_approach_ticks(sprite));

        /* The base cost applies even if Baloon must turn back. */
        spend_actor_mp(actor, BALOON_RIDE_BASE_MP);
        actor->creature.facing = direction_to_player(sprite) << DIRECTION_SHIFT;

        if ((GAME_STATE->dungeon_mode_state != DUNGEON_MODE_STORY ||
             current_dungeon_floor != DUNGEON_TOP_FLOOR) &&
            actor->creature.level >= current_dungeon_floor) {
            start_other_familiar_orbits(actor);
        }
        /* Fall through to start flying on this tick. */
    case BALOON_RIDE_APPROACH:
        /* Aim above the player's tile, following the player's current height. */
        target_x = fixed_tile_center(reference_tile_object.tile_x);
        target_y = fixed_tile_center(reference_tile_object.tile_y);
        target_z = view_reference_entity.z.v - BALOON_GRAB_HEIGHT;

        advance_baloon_flight(body, position, target_x, target_y, target_z);
        return;

    case BALOON_RIDE_POSE:
        start_baloon_animation(sprite, actor, baloon_hop_frames);
        start_next_ride_phase(body, 0);

        /* Clear the player's own carrying state before Baloon takes hold. */
        clear_player_linked_action_flags();
        return;

    case BALOON_RIDE_GRAB:
        if (advance_ride_wait(body, BALOON_GRAB_TICKS)) {
            return;
        }
        start_next_ride_phase(body, 0);
        dungeon_player_actor->actor.creature.property_flags |= ACTOR_MOTION_HELD;
        play_sound_if_enabled(BALOON_GRAB_SOUND);
        return;

    case BALOON_RIDE_LIFT:
        /* The caller moves Baloon. While held, the player skips its own
         * movement update, so lift the player directly. */
        position->velocity_z.v = BALOON_LIFT_VELOCITY;
        view_reference_entity.z.v += BALOON_LIFT_VELOCITY;

        if (advance_ride_wait(body, BALOON_LIFT_TICKS)) {
            return;
        }
        body->action_timer = 0;

        /* The first check controlled the orbits. This one decides the ride. */
        if ((GAME_STATE->dungeon_mode_state != DUNGEON_MODE_STORY ||
             current_dungeon_floor != DUNGEON_TOP_FLOOR) &&
            actor->creature.level >= current_dungeon_floor) {
            body->action_phase++;
        } else {
            body->action_phase = BALOON_RIDE_REFUSE;
        }
        return;

    case BALOON_RIDE_LIFTED:
        /* Baloon keeps its upward velocity for one more update. */
        start_next_ride_phase(body, 0);
        return;

    case BALOON_RIDE_NEXT_FLOOR:
        save_party_and_check_floor_music();
        GAME_STATE->dungeon_floor++;
        floor_generation_state.floor_number++;

        request_scene_dispatch_state(current_scene);
        mark_sprite_resources_for_purge();

        stop_baloon_motion(position);
        body->action_timer = 0;
        body->action_phase = BALOON_RIDE_LEAVING;
        actor->creature.action_flags &= ACTOR_ACTION_CLEAR_PENDING_MASK;
        return;

    case BALOON_RIDE_REFUSE:
        release_baloon_passenger(&dungeon_player_actor->actor, &scene_object_list_anchor);
        start_next_ride_phase(body, BALOON_RETURN_TICKS);
        show_baloon_refusal(actor);
        /* Fall through to start the return on this tick. */
    case BALOON_RIDE_RETURN:
        /* Fly home using the ground height saved at takeoff. */
        target_x = fixed_tile_center(sprite->tile_x);
        target_y = fixed_tile_center(sprite->tile_y);
        target_z = WORLD_UNITS(body->tail.scratch.baloon.saved_ground_height + HOVER_HEIGHT);

        advance_baloon_flight(body, position, target_x, target_y, target_z);
        return;

    case BALOON_RIDE_FINISH:
        /* Release the action slot and resume normal turns at home. */
        stop_baloon_motion(position);
        body->action_callback.handler = update_baloon_turn;
        body->action_id = ACTOR_STATE_NO_OP;
        g_dungeon_status.active_actor = NULL;
        restore_baloon_hover(body, position, sprite, actor);
        actor->creature.action_flags &= ACTOR_ACTION_CLEAR_PENDING_MASK;
        return;

    case BALOON_RIDE_LEAVING: /* Wait for the requested scene change. */
    default:
        return;
    }
}

#undef FIELD
