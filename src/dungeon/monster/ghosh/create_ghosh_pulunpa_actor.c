#include "engine/node.h"
#include "dungeon/monster/ghosh/entries.h"
#include "common.h"
#include "dungeon/monster/ghosh.h"
#include "engine/graphics.h"
#include "shared/entity.h"
#include "shared/sprite_frame_state.h"
#include "dungeon/actor/animation.h"
#include "slus/data.h"
struct ObjectNodeHeader;
#include "dungeon/level/unlink_entity_node_api.h"
#include "dungeon/level/update_map_cell_flags_with_item_limit_api.h"
#include "shared/slus_callbacks.h"
#include "shared/actor_status_flags.h"
#include "shared/monster_ids.h"

/* Create and initialize an object at the supplied coordinates and store it globally. */
void create_ghosh_pulunpa_actor(u16 x, u16 y, s32 z) {
    u8 saved_x = x;
    u8 saved_y = y;
    ObjectNodeHeader *object;
    ActorRecord *state;
    ObjectPosition *position;
    SpriteFrameState *sprite;
    s32 tile_mask;
    u8 tile_x, tile_y;
    ObjectNodeHeader *call_object;

    object = allocate_list_node(0x112, &scene_object_list_anchor.next);
    call_object = object;
    if (object != 0) {
        u8 *facing_frames;
        s32 z_offset;

        state = NODE_BODY(object);
        state->species = MONSTER_PULUNPA;
        object->update_callback = &D_801714B0;
        register_node(call_object, project_sprite_chain);
        call_object = object;
        z_offset = z - 0x18;
        position = object->position;
        position->z.w.i = z_offset;
        sprite = object->sprite;
        sprite->frameTable = ghosh_frame_set;
        sprite->tile_x = saved_x;
        sprite->tile_y = saved_y;
        sprite->depth_bias = -4;
        initialize_actor_sprite_and_animation(call_object, position, sprite, 0);
        /* BYTES: the halfword is stored through a cast; a plain member store changes the order around select_sprite_entry. */
        *(s16 *)&state->facing = 0x200;
        facing_frames = sprite->frameTable;
        select_sprite_entry(sprite, facing_frames[((view_facing_angle_alias + 0x300) >> 9) & 7], 0);
        sprite->scale_y = 0x1800;
        sprite->scale_x = 0x1800;
        *(u16 *)&position->x.w.i -= 0x10;
        *(u16 *)&position->y.w.i -= 0x10;
        tile_x = sprite->tile_x;
        tile_y = sprite->tile_y;
        tile_mask = 0x3000;
        if (state->flags1C & ACTOR_PLAYER_SIDE)
            tile_mask = 0x300;
        update_map_cell_flags_with_item_limit(tile_x, tile_y, tile_mask);
        unlink_entity_node(state);
        ghosh_pulunpa_node = object;
        *(u32 *)&object->update_callback |= 0x80000000;
    }
}
