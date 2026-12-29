#include "shared/sprite_frame_state.h"
#include "shared/actor_status_flags.h"
#include "dungeon/level.h"
#include "engine/node.h"
#include "dungeon/monster/glacier/direction_frames.h"

struct ObjectPosition;
#include "shared/object_node.h"
#include "shared/entity.h"
#include "common.h"
#include "shared/slus_callbacks.h"
#include "dungeon/effect.h"
#include "dungeon/monster/glacier.h"
#include "dungeon/data.h"
#include "dungeon/level/update_map_cell_flags_with_item_limit_api.h"
#include "dungeon/effect/camera_follow.h"
#include "shared/direction.h"
#include "dungeon/level/terrain_surface_height_api.h"

/* Creates Glacier's ice on the tile ahead. */
void create_glacier_ice(ActorRecord *owner, ObjectPosition *position, SpriteFrameState *sprite) {
    ObjectNodeHeader *allocated;
    GlacierIceBody *block;
    ObjectPosition *ice_position;
    SpriteFrameState *child;
    s32 tile_mask;
    u8 held_x;
    u8 held_y;
    SpriteFrameState *held_sprite;
    ActorRecord *held_actor;
    ObjectNodeHeader *held_node;

    allocated = allocate_flagged_object_node(NODE_WITH_SPRITE | NODE_EVICTABLE);
    if (allocated != 0) {
        block = NODE_BODY(allocated);
        block->owner = owner;
        block->start_tile_actor = 0;
        block->actor_ahead = 0;
        allocated->update_callback = glacier_object_callback_2;
        register_node(allocated, project_sprite_chain);
        child = allocated->sprite;
        child->tpage_abr = BLEND_ADD;
        child->flags |= SPRITE_SET_SEMI_TRANS | SPRITE_SEMI_TRANS;
        block->tile_x = sprite->tile_x + glacier_direction_offsets[FACING_DIRECTION(owner->creature.facing)].x;
        block->tile_y = sprite->tile_y + (glacier_direction_offsets + FACING_DIRECTION(owner->creature.facing))->y;
        child->depth_bias = 6;
        ice_position = allocated->position;
        ice_position->x.v = tile_center(block->tile_x) << 0x10;
        ice_position->y.v = tile_center(block->tile_y) << 0x10;
        ice_position->z.v = sample_terrain_surface_height(ice_position->x.w.i, ice_position->y.w.i,
            position->z.w.i - 0x20) << 0x10;
        block->angle_copy = owner->creature.facing;
        block->direction = FACING_DIRECTION(owner->creature.facing);
        child = allocated->sprite;
        child->scale_x = ONE * 9 / 4;
        child->scale_y = ONE * 7 / 4;
        child->color.c.r = child->color.c.g = child->color.c.b = 0;
        block->sprite_source = glacier_ice_sprite_source;
        child->source = &block->sprite_source;
        held_node = find_eligible_actor_on_tile(owner, (u16)block->tile_x, (u16)block->tile_y, ice_position->z.w.i);
        block->start_tile_actor = held_node;
        if (held_node != 0) {
            held_actor = NODE_BODY(held_node);
            held_sprite = held_node->sprite;
            held_actor->creature.property_flags |= ACTOR_MOTION_HELD;
            held_x = held_sprite->tile_x;
            held_y = held_sprite->tile_y;
            if (held_actor->creature.state_flags & ACTOR_PLAYER_SIDE) {
                tile_mask = TILE_PLAYER_SIDE_COUNT_MASK;
            } else {
                tile_mask = TILE_OTHER_SIDE_COUNT_MASK;
            }
            update_map_cell_flags_with_item_limit(held_x, held_y, tile_mask);
        }
        start_camera_tracking_if_near(allocated, ice_position, CAMERA_FOLLOW_FRAMES, CAMERA_FOLLOW_DEPTH);
    }
}
