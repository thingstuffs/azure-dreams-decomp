#include "engine/scene.h"
#include "shared/sprite_frame_state.h"
#include "shared/actor_status_flags.h"
#include "common.h"
#include "shared/dir_step.h"
#include "shared/entity.h"
#include "shared/dungeon_moving_views.h"
#include "dungeon/level.h"
#include "dungeon/player.h"
#include "dungeon/globals.h"

#include "engine/graphics.h"
#include "dungeon/actor.h"
#include "dungeon/player/object.h"
#include "dungeon/actor/state.h"
#include "dungeon/actor/motion.h"
#include "dungeon/level/tile.h"
#include "dungeon/level/movement_limits.h"




/* Follow the carrier's attachment point and turn with the carrier. Begin a throw when flagged or look for a place to
 * set the actor down when released. */
s32 update_carried_actor(ActorRecord *body, ObjectPosition *position, SpriteFrameState *sprite, ActorRecord *actor_body) {

    SVECTOR offset;
    u16 dest_x;
    u16 dest_y;
    s32 tile_mask;
    s16 ground_height;
    s32 state_flags;
    u16 parent_height;
    u16 parent_angle_raw;
    s32 parent_angle;
    s32 prev_parent_angle;
    u16 facing;
    s32 angle;
    u8 phase;
    u8 tile_x;
    u8 tile_y;
    SpriteFrameState *parent_sprite;
    ObjectPosition *parent_position;
    void *parent_body;
    ActorRecord *carrier;

    sprite->depth_bias = 0;
    phase = body->action_phase;
    if (phase != 0) {
        if (phase != 1) {
            return 0;
        }
    } else {
        parent_sprite = NODE_HEADER(actor_body->creature.target)->sprite;
        if (find_flagged_record_by_id(parent_sprite->source, 0) == 0) {
            return 0;
        }
        body->action_phase++;
    }
    if (actor_body->creature.hp_delta < 0) {
        clear_player_linked_action_flags();
    }
    if (actor_body->creature.pending_turn_updates != 0) {
        update_actor_status_and_mp(actor_body);
    }
    if (actor_body->creature.state_flags & ACTOR_THROW_ACTIVE) {
        begin_actor_throw_from_attachment(body, position, sprite, actor_body);
        return 0;
    }
    parent_body = actor_body->creature.target;
    parent_sprite = NODE_HEADER(parent_body)->sprite;
    parent_position = NODE_HEADER(parent_body)->position;
    sprite->tile_x = parent_sprite->tile_x;
    sprite->tile_y = parent_sprite->tile_y;
    if (!(actor_body->creature.state_flags & ACTOR_LIFTED)) {
        position->velocity_x.v = position->velocity_y.v = 0;
        body->action_state_flags &= ~ACTION_NO_GRAVITY;
        facing = actor_body->creature.target->creature.facing;
        actor_body->creature.movement_facing = facing;
        sprite->tile_x = parent_sprite->tile_x + dir_step_x[FACING_DIRECTION(facing)];
        sprite->tile_y = parent_sprite->tile_y + dir_step_y[FACING_DIRECTION(actor_body->creature.movement_facing)];
        set_record_integer_tile_center(position, sprite->tile_x, sprite->tile_y);
        ground_height = sample_terrain_surface_height(position->x.w.i, position->y.w.i, actor_body->creature.ground_height - HEIGHT_STEP);
        if (ground_height < TERRAIN_NO_FLOOR) {
            body->height_offset.parts.high = 0;
            actor_body->creature.ground_height = ground_height;
        }
        if (find_valid_nearby_position(actor_body, sprite->tile_x, sprite->tile_y, &dest_x, &dest_y) != 0) {
            sprite->tile_x = dest_x;
            sprite->tile_y = dest_y;
            set_record_integer_tile_center(position, sprite->tile_x, sprite->tile_y);
            state_flags = actor_body->creature.state_flags | ACTOR_REFRESH_GROUND;
            actor_body->creature.state_flags = state_flags;
            tile_x = sprite->tile_x;
            tile_y = sprite->tile_y;
            tile_mask = TILE_OTHER_SIDE_COUNT_MASK;
            if (state_flags & ACTOR_PLAYER_SIDE) {
                tile_mask = TILE_PLAYER_SIDE_COUNT_MASK;
            }
            set_tile_flags_or_count_occupant(tile_x, tile_y, tile_mask);
            actor_body->creature.movement_queue_state = 0;
            return 1;
        }
        set_record_integer_tile_center(position, sprite->tile_x, sprite->tile_y);
        try_move_actor_to_valid_position(body, position, sprite, actor_body);
        return 0;
    }
    if (get_sprite_attachment_offset(parent_sprite->source, parent_sprite, &offset, 0) != 0) {
        position->x.w.i = *lift_jitter_offsets + (parent_position->x.w.i + offset.vx);
        position->y.w.i = lift_jitter_offsets[1] + (parent_position->y.w.i + offset.vy);
        parent_height = actor_body->creature.target->creature.ground_height;
        actor_body->creature.ground_height = parent_height;
        body->height_offset.parts.high = ((parent_position->z.w.i + offset.vz) - parent_height) + 8;
        sprite->depth_bias = 0x10;
        actor_body->creature.state_flags |= ACTOR_REFRESH_GROUND;
        carrier = actor_body->creature.target;
        prev_parent_angle = actor_body->creature.movement_facing;
        parent_angle_raw = carrier->creature.facing;
        parent_angle = carrier->creature.facing;
        angle = (u16)actor_body->creature.facing - (prev_parent_angle - parent_angle);
        actor_body->creature.movement_facing = parent_angle_raw;
        actor_body->creature.facing = angle;
    }
    return 0;
}
