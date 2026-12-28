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




/* ActorRecord.action_phase of ACTOR_STATE_DEFEAT. */
enum BaloonDefeatPhase {
    BALOON_DEFEAT_TURN = 0, /* face the camera; off screen it is removed at once */
    BALOON_DEFEAT_SHRINK = 1, /* halve the width, start the count */
    BALOON_DEFEAT_CIRCLE = 2, /* fly about in circles for 46 ticks */
    BALOON_DEFEAT_FALL = 3, /* fall on a tile nearby for 31 ticks; left out when none is found */
    BALOON_DEFEAT_REMOVE = 4, /* wait eleven ticks, then remove */
};

/* Update the monster's staged motion, choose a nearby destination, and clean up its actor. */
/* Animates Baloon's spinning defeat and fall, searches nearby tiles, awards experience, and removes the
 * actor. */
void update_baloon_defeat(ActorRecord *body, ObjectPosition *motion, SpriteFrameState *sprite, ActorRecord *actor)
{
    s32 tile_flags;
    ActorDirectionStep direction;
    ActorDirectionStep direction_table[8];
    s16 facing_angle;
    s32 trig_value;
    s32 scaled_speed;
    s32 attempt;
    s32 random_x;
    s32 random_y;
    s32 x_offset;
    s32 y_offset;
    s32 x;
    s32 y;
    s32 direction_index;
    u8 tile_x;
    u8 tile_y;
    u8 *animation_table;
    u16 state_or_height;
    s32 height_offset;
    s32 original_angle;
    ActorDirectionStep *direction_entry;
    s16 angle;
    s32 radial_speed;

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

        animation_table = baloon_hop_frames;
        sprite->frameTable = animation_table;
        direction_index = VIEW_DIRECTION(actor->creature.facing);
        select_sprite_entry(sprite, animation_table[direction_index], 0);
        body->action_state_flags |= ACTION_NO_GRAVITY;
        actor->creature.state_flags &= ~ACTOR_HOVERING;
        body->height_offset.parts.high += actor->creature.ground_height;
        actor->creature.ground_height = 0;
        height_offset = (u16)body->height_offset.parts.high;
        body->action_work.height = 0;
        body->action_phase++;
        state_or_height = motion->z.w.i;
        state_or_height += height_offset;
        body->tail.scratch.baloon.height = state_or_height;
        dungeon_floor_flags |= FLOOR_CAMERA_REFRESH;
        play_sound_if_enabled(0x807);

    /* fallthrough */
    case BALOON_DEFEAT_SHRINK:
        body->action_timer = 0;
        body->action_phase++;
        sprite->offset_y = -0x14;
        sprite->scale_x = ONE / 2;

    /* fallthrough */
    case BALOON_DEFEAT_CIRCLE:
        switch (body->action_timer) {
        case 0:
            break;

        case 1:
        case 2:
            body->tail.scratch.baloon.motion.halves.high = 0x30;
            sprite->angle_z += 0x100;
            break;

        case 3: case 4: case 5: case 6: case 7: case 8:
            body->tail.scratch.baloon.motion.halves.high = 0x28;
            sprite->angle_z += 0x200;
            break;

        case 9:
        case 10:
            body->tail.scratch.baloon.motion.halves.high = 0x30;
            sprite->angle_z += 0x100;
            break;

        case 11: case 12: case 13: case 14:
            body->tail.scratch.baloon.motion.halves.high = 0x70;
            sprite->angle_z += 0x100;
            break;

        case 15: case 16: case 17:
            body->tail.scratch.baloon.motion.halves.high = 0x60;
            sprite->angle_z += 0x200;
            break;

        case 18: case 19: case 20: case 21:
            body->tail.scratch.baloon.motion.halves.high = 0x50;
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
        angle = (s16)angle;

        trig_value = rcos(angle);
        scaled_speed = body->tail.scratch.baloon.motion.halves.high * trig_value;
        original_angle = angle;

        radial_speed = scaled_speed << 4;
        trig_value = rsin(original_angle);

        scaled_speed = body->tail.scratch.baloon.motion.halves.high * trig_value;
        direction_entry = direction_table;
        direction.x = direction_table[FACING_DIRECTION(actor->creature.facing - ANGLE_QUARTER_TURN)].x;
        direction_entry += FACING_DIRECTION(actor->creature.facing - ANGLE_QUARTER_TURN);
        direction.y = direction_entry->y;

        body->height_offset.value += scaled_speed << 4;
        motion->velocity_x.v = (direction.x * radial_speed) >> 4;
        motion->velocity_y.v = (direction.y * radial_speed) >> 4;

        if ((body->action_timer++) < 0x2D) {
            return;
        }

        body->action_timer = 0;
        body->action_phase++;
        sprite->angle_z = ANGLE_HALF_TURN;
        motion->velocity_x.v = motion->velocity_y.v = 0;
        motion->x.w.i = tile_center(sprite->tile_x);
        motion->y.w.i = tile_center(sprite->tile_y);
        motion->z.w.i = body->tail.scratch.baloon.height;
        motion->velocity_z.v = WORLD_UNITS(40);
        body->action_work.height = 0;
        body->height_offset.parts.high = body->tail.scratch.baloon.height - 0x12C;
        sprite->scale_x = ONE * 3 / 8;

        for (attempt = 0; attempt < 0xA; attempt++) {
            u16 landing_x;
            u16 landing_y;

            random_x = random_below_limit(7) - 3;
            random_y = random_below_limit(6) - 2;
            x_offset = random_x << 6;
            x = motion->x.w.i + x_offset;
            if (x >= 0x1020) {
                continue;
            }
            if (x <= 0) {
                continue;
            }

            y_offset = random_y << 6;
            y = motion->y.w.i + y_offset;
            if (y >= 0x1020) {
                continue;
            }
            if (y <= 0) {
                continue;
            }

            landing_x = x;
            landing_y = y;
            if (is_position_blocked_or_without_floor(landing_x, landing_y, -0x200) != 0) {
                continue;
            }
            if (sample_terrain_surface_height(landing_x, landing_y, -0x200) < TERRAIN_NO_FLOOR) {
                continue;
            }

            random_x = 0xB;
            attempt = random_x;
            motion->x.w.i += x_offset;
            motion->y.w.i += y_offset;
        }

        if (random_x == 0xB) {
            return;
        }

        body->action_phase = BALOON_DEFEAT_REMOVE;
        motion->velocity_z.v = 0;
        sprite->flags |= SPRITE_HIDDEN;
        return;

    case BALOON_DEFEAT_FALL:
        if ((body->action_timer++) < 0x1E) {
            return;
        }
        body->action_timer = 0;
        body->action_phase++;
        return;

    case BALOON_DEFEAT_REMOVE:
        if ((body->action_timer++) < 0xA) {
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
        tile_flags = TILE_PLAYER_SIDE_COUNT_MASK;
    } else {
        tile_flags = TILE_OTHER_SIDE_COUNT_MASK;
    }
    update_map_cell_flags_with_item_limit(tile_x, tile_y, tile_flags);
    unlink_entity_node(actor);
    NODE_MARK_REMOVE(actor);
}
