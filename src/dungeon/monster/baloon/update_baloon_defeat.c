#include "engine/graphics/select_sprite_entry_api.h"
#include "dungeon/level.h"
#include "shared/dungeon_height_query.h"
#include "dungeon/level/unlink_entity_node_api.h"
#include "common.h"
#include "dungeon/monster/baloon.h"
#include "shared/sprite_frame_state.h"
#include "shared/dungeon_floor.h"
#include "shared/game_work.h"
#include "shared/object_flags.h"
#include "shared/dungeon_status.h"
#include "dungeon/actor.h"
#include "dungeon/player/object.h"
#include "sdk/libgte.h"
#include "dungeon/system.h"
#include "dungeon/data.h"

#include "dungeon/level/update_map_cell_flags_with_item_limit_api.h"
#include "shared/actor_property_flags.h"
#include "shared/actor_status_flags.h"
#include "dungeon/level/floor_flags.h"
#include "dungeon/level/movement_limits.h"
#include "dungeon/level/terrain_surface_height_api.h"
#include "shared/direction.h"
#include "shared/audio_commands.h"

/* ActorRecord.action_phase of ACTOR_STATE_DEFEAT. */
enum BaloonDefeatPhase {
    BALOON_DEFEAT_TURN = 0, /* face the camera; off screen it is removed at once */
    BALOON_DEFEAT_SHRINK = 1, /* halve the width, start the count */
    BALOON_DEFEAT_CIRCLE = 2, /* fly about in circles for 46 ticks */
    BALOON_DEFEAT_FALL = 3, /* fall into a nearby gap for 31 ticks; left out when none is found */
    BALOON_DEFEAT_REMOVE = 4, /* wait eleven ticks, then remove */
};

/* Animates Baloon's spinning defeat, drops it into a nearby gap if one is found, then awards experience and removes
 * the actor. */
void update_baloon_defeat(ActorRecord *body, ObjectPosition *position, SpriteFrameState *sprite, ActorRecord *actor) {
    s32 occupant_mask;
    ActorDirectionStep direction;
    ActorDirectionStep direction_table[DIRECTION_COUNT];
    s16 facing_angle;
    s32 trig_value;
    s32 scaled_speed;
    enum { LANDING_EXHAUSTED = 10, LANDING_FOUND = 11 };
    s32 attempt;
    s32 random_x_or_found;
    s32 random_y;
    s32 x_offset;
    s32 y_offset;
    s32 x;
    s32 y;
    u8 tile_x;
    u8 tile_y;
    u16 height;
    s32 rebased_z;
    s16 angle;
    s32 lateral_speed;

    __builtin_memcpy(direction_table, baloon_motion_direction_vectors, sizeof(direction_table));

    switch (body->action_phase) {
    case BALOON_DEFEAT_TURN:
        if (sprite->flags & SPRITE_OFFSCREEN) {
            break;
        }

        for (facing_angle = 0; facing_angle < ANGLE_FULL_TURN; facing_angle += ANGLE_STEP) {
            if (VIEW_DIRECTION(facing_angle) == VIEW_DIRECTION_FRONT) {
                actor->creature.facing = facing_angle;
            }
        }

        SELECT_VIEW_FRAMES(sprite, baloon_hop_frames, actor->creature.facing);
        body->action_state_flags |= ACTION_NO_GRAVITY;
        actor->creature.state_flags &= ~ACTOR_HOVERING;
        body->height_offset.w.i += actor->creature.ground_height;
        actor->creature.ground_height = 0;
        rebased_z = (u16)body->height_offset.w.i;
        body->action_work.height = 0;
        body->action_phase++;
        height = position->z.w.i;
        height += rebased_z;
        body->tail.scratch.baloon.height = height;
        dungeon_floor_flags |= FLOOR_CAMERA_REFRESH;
        play_sound_if_enabled(AUDIO_BALOON_DEFEAT);

    /* fallthrough */
    case BALOON_DEFEAT_SHRINK:
        body->action_timer = 0;
        body->action_phase++;
        sprite->offset_y = -20;
        sprite->scale_x = ONE / 2;

    /* fallthrough */
    case BALOON_DEFEAT_CIRCLE:
        switch (body->action_timer) {
        case 0:
            break;

        case 1:
        case 2:
            body->tail.scratch.baloon.motion.w.i = 0x30;
            sprite->angle_z += 0x100;
            break;

        case 3:
        case 4:
        case 5:
        case 6:
        case 7:
        case 8:
            body->tail.scratch.baloon.motion.w.i = 0x28;
            sprite->angle_z += ANGLE_STEP;
            break;

        case 9:
        case 10:
            body->tail.scratch.baloon.motion.w.i = 0x30;
            sprite->angle_z += 0x100;
            break;

        case 11:
        case 12:
        case 13:
        case 14:
            body->tail.scratch.baloon.motion.w.i = 0x70;
            sprite->angle_z += 0x100;
            break;

        case 15:
        case 16:
        case 17:
            body->tail.scratch.baloon.motion.w.i = 0x60;
            sprite->angle_z += ANGLE_STEP;
            break;

        case 18:
        case 19:
        case 20:
        case 21:
            body->tail.scratch.baloon.motion.w.i = 0x50;
            sprite->angle_z += 0x80;
            break;

        default:
            sprite->angle_z += 0x20;
        }

        if (sprite->angle_z >= ANGLE_FULL_TURN) {
            sprite->angle_z -= ANGLE_FULL_TURN;
        }

        angle = sprite->angle_z;
        angle -= ANGLE_QUARTER_TURN;
        if (angle < 0) {
            angle += ANGLE_FULL_TURN;
        }

        trig_value = rcos(angle);
        scaled_speed = body->tail.scratch.baloon.motion.w.i * trig_value;

        lateral_speed = scaled_speed << 4;
        trig_value = rsin(angle);

        scaled_speed = body->tail.scratch.baloon.motion.w.i * trig_value;
        direction.x = direction_table[FACING_DIRECTION(actor->creature.facing - ANGLE_QUARTER_TURN)].x;
        direction.y = direction_table[FACING_DIRECTION(actor->creature.facing - ANGLE_QUARTER_TURN)].y;

        body->height_offset.v += scaled_speed << 4;
        position->velocity_x.v = (direction.x * lateral_speed) >> 4;
        position->velocity_y.v = (direction.y * lateral_speed) >> 4;

        if ((body->action_timer++) < 45) {
            return;
        }

        body->action_timer = 0;
        body->action_phase++;
        sprite->angle_z = ANGLE_HALF_TURN;
        position->velocity_x.v = position->velocity_y.v = 0;
        position->x.w.i = tile_center(sprite->tile_x);
        position->y.w.i = tile_center(sprite->tile_y);
        position->z.w.i = body->tail.scratch.baloon.height;
        position->velocity_z.v = WORLD_UNITS(40);
        body->action_work.height = 0;
        body->height_offset.w.i = body->tail.scratch.baloon.height - 300;
        sprite->scale_x = ONE * 3 / 8;

        for (attempt = 0; attempt < LANDING_EXHAUSTED; attempt++) {
            u16 landing_x;
            u16 landing_y;

            random_x_or_found = random_below_limit(7) - 3;
            random_y = random_below_limit(6) - 2;
            x_offset = random_x_or_found << TILE_SHIFT;
            x = position->x.w.i + x_offset;
            if (x >= 0x1020) {
                continue;
            }
            if (x <= 0) {
                continue;
            }

            y_offset = random_y << TILE_SHIFT;
            y = position->y.w.i + y_offset;
            if (y >= 0x1020) {
                continue;
            }
            if (y <= 0) {
                continue;
            }

            landing_x = x;
            landing_y = y;
            if (is_position_blocked_or_without_floor(landing_x, landing_y, -512) != 0) {
                continue;
            }
            if (sample_terrain_surface_height(landing_x, landing_y, -512) < TERRAIN_NO_FLOOR) {
                continue;
            }

            attempt = random_x_or_found = LANDING_FOUND;
            position->x.w.i += x_offset;
            position->y.w.i += y_offset;
        }

        if (random_x_or_found == LANDING_FOUND) {
            return;
        }

        body->action_phase = BALOON_DEFEAT_REMOVE;
        position->velocity_z.v = 0;
        sprite->flags |= SPRITE_HIDDEN;
        return;

    case BALOON_DEFEAT_FALL:
        if ((body->action_timer++) < 30) {
            return;
        }
        body->action_timer = 0;
        body->action_phase++;
        return;

    case BALOON_DEFEAT_REMOVE:
        if ((body->action_timer++) < 10) {
            return;
        }
        if (actor->creature.property_flags & ACTOR_PARTY_MEMBER) {
            if (!(actor->creature.property_flags & ACTOR_STAND_IN)) {
                announce_familiar_defeat(actor);
            }
        }
        break;
    default:
        return;
    }

    if (g_dungeon_status.pending_display_owner == NODE_HEADER(actor)) {
        g_dungeon_status.pending_display_owner = DISPLAY_OWNER_DONE(g_dungeon_status.pending_display_owner);
    }
    distribute_experience_and_report_gains(actor);
    detach_record_and_update_slot_state(actor);
    tile_x = sprite->tile_x;
    tile_y = sprite->tile_y;
    if (actor->creature.state_flags & ACTOR_PLAYER_SIDE) {
        occupant_mask = TILE_PLAYER_SIDE_COUNT_MASK;
    } else {
        occupant_mask = TILE_OTHER_SIDE_COUNT_MASK;
    }
    update_map_cell_flags_with_item_limit(tile_x, tile_y, occupant_mask);
    unlink_entity_node(actor);
    NODE_MARK_REMOVE(actor);
}
