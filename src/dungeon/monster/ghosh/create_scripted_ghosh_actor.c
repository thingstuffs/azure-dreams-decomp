#include "common.h"
#include "dungeon/monster/ghosh.h"
#include "shared/monster_ids.h"
#include "shared/sprite_frame_state.h"
#include "shared/object_node.h"
#include "shared/tile_object.h"
#include "shared/slus_callbacks.h"
#include "shared/game_work.h"
#include "shared/entity.h"
#include "dungeon/actor/animation.h"
#include "engine/node/allocation.h"
#include "engine/graphics.h"
#include "engine/node.h"
#include "dungeon/item.h"
#include "dungeon/monster/ghosh_frames.h"

#include "dungeon/level/unlink_entity_node_api.h"
#include "dungeon/level/update_map_cell_flags_with_item_limit_api.h"
#include "shared/actor_status_flags.h"


/* Create and initialize an object with offset coordinates and directional animation. */
void create_scripted_ghosh_actor(s32 unused_0, s32 unused_1, s32 unused_2, s32 unused_3) {
    s32 unused;
    SpriteFrameState *sprite;
    ActorRecord *object_state;
    ObjectPosition *model;
    ObjectNodeHeader *object;
    u16 sprite_flags;

    object = allocate_list_node(0x112, &scene_object_list_anchor.next);
    if (object != 0) {
        u8 *facing_frames;

        object_state = NODE_BODY(object);
        object_state->species = MONSTER_U_BOAT;
        object_state->action_id = 0;
        object_state->action_timer = 0;
        object->update_callback = &advance_scripted_actor_motion;
        register_node(object, project_sprite_chain);
        model = object->position;
        model->z.w.i = (u16) scene_object_list_anchor.position->z.w.i;
        sprite = object->sprite;
        sprite->tile_x = (u8) (reference_tile_object.tile_x + 9);
        sprite->tile_y = (u8) (reference_tile_object.tile_y - 9);
        sprite->frameTable = ghosh_frame_set_1;
        initialize_actor_sprite_and_animation(object, model, sprite, 0);
        object_state->tail.scratch.ghosh.progress.parts.unk_B6 = 1;
        object_state->facing = 0x800;
        facing_frames = sprite->frameTable;
        select_sprite_entry(sprite, facing_frames[((s32) (g_game_work.view.camera_rotation.parts.viewAngle + 0x900) >> 9) & 7], 0);
        sprite->scale_y = 0x1000;
        sprite->scale_x = 0x1000;
        update_map_cell_flags_with_item_limit(sprite->tile_x, sprite->tile_y,
                      (object_state->flags1C & ACTOR_PLAYER_SIDE) ? 0x300 : 0x3000);
        unlink_entity_node(object_state);
        *(u32 *)&object->update_callback |= 0x80000000;
        create_tracked_fade_sprite(NODE_BODY(object), model, sprite);
        sprite_flags = sprite->flags;
        ghosh_scripted_actor = object;
        sprite->flags = (u16) (sprite_flags | 0x80);
        retain_spawn_resource(0x18, 1);
    }
}
