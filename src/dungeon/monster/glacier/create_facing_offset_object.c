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


typedef struct {
    u8 bytes[12];
} Copy12;





#include "dungeon/level/update_map_cell_flags_with_item_limit_api.h"

/* Creates an object offset from the origin in the owner's facing direction and links its secondary object. */
void create_facing_offset_object(ActorRecord *owner, ObjectPosition *position, SpriteFrameState *sprite) {
    ObjectNodeHeader *allocated;
    GlacierPushEffectBody *block;
    ObjectPosition *payload;
    SpriteFrameState *child;
    s32 mode;
    u8 secondary_x;
    u8 secondary_y;
    SpriteFrameState *secondary_child;
    ActorRecord *secondary_block;
    ObjectNodeHeader *secondary;

    allocated = allocate_flagged_object_node(0x212);
    if (allocated != 0) {
        block = NODE_BODY(allocated);
        block->owner = owner;
        block->secondary = 0;
        block->primary = 0;
        allocated->update_callback = glacier_object_callback_2;
        register_node(allocated, project_sprite_chain);
        child = allocated->sprite;
        child->tpage_abr = 0x20;
        child->flags |= 0xc;
        block->tile_x = (s8)(sprite->tile_x + glacier_direction_offsets[(owner->facing >> 9) & 7].x);
        {
            u8 origin_y = sprite->tile_y;
            u16 angle = owner->facing;
            GlacierDirectionOffset *direction_offset = glacier_direction_offsets + ((angle >> 9) & 7);
            block->tile_y = (s8)(origin_y + direction_offset->y);
        }
        child->depth_bias = 6;
        payload = allocated->position;
        payload->x.v = (((block->tile_x << 6) + 0x20) << 0x10);
        payload->y.v = (((block->tile_y << 6) + 0x20) << 0x10);
        payload->z.v = sample_terrain_surface_height((u16)payload->x.w.i, ((u16)(payload->y.w.i)),
            position->z.w.i - 0x20) << 0x10;
        block->angle_copy = owner->facing;
        block->direction = (owner->facing >> 9) & 7;
        child = allocated->sprite;
        child->scale_x = 0x2400;
        child->scale_y = 0x1c00;
        child->color.c.b = 0;
        child->color.c.g = 0;
        child->color.c.r = 0;
        *(Copy12 *)((u8 *)allocated + 0x54) = *(Copy12 *)D_8017612C;
        child->source = (u8 *)allocated + 0x54;
        secondary = find_eligible_actor_on_tile(owner, (u16)(s8)block->tile_x, (u16)(s8)block->tile_y, payload->z.w.i);
        block->secondary = secondary;
        if (secondary != 0) {
            secondary_block = NODE_BODY(secondary);
            secondary_child = secondary->sprite;
            secondary_block->flags14 |= 0x100000;
            secondary_x = secondary_child->tile_x;
            secondary_y = secondary_child->tile_y;
            if (secondary_block->flags1C & ACTOR_PLAYER_SIDE) {
                mode = 0x300;
            } else {
                mode = 0x3000;
            }
            update_map_cell_flags_with_item_limit(secondary_x, secondary_y, mode);
        }
        select_nearby_target_and_initialize_slot(allocated, payload, 8, 0x300);
    }
}
