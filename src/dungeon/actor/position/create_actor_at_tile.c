#include "engine/node/allocation.h"
#include "shared/actor_status_flags.h"
#include "engine/node/registration.h"
#include "slus.h"
#include "shared/actor_property_flags.h"
#include "shared/monster_ids.h"
#include "dungeon/level.h"

struct ObjectNodeHeader;
#include "common.h"
#include "shared/entity.h"
#include "shared/sprite_frame_state.h"
#include "shared/object_node.h"
#include "shared/slus_callbacks.h"
#include "dungeon/actor/position.h"
#include "dungeon/actor.h"
#include "dungeon/player/object.h"
#include "dungeon/data.h"

#include "dungeon/item/find_active_rect_containing_point_api.h"
void process_actor_status_transitions(ActorRecord *actor, ObjectPosition *action_context, SpriteFrameState *sprite, ActorRecord *state);

/* Creates a dungeon object at the given tile and height, initializing its sprite and tile flags. */
void *create_actor_at_tile(s16 spawn_kind, u16 tile_x, u16 tile_y, s16 height) {
    s32 tile_flags;
    s16 saved_kind;
    SpriteFrameState *sprite;
    ObjectPosition *position;
    ObjectNodeHeader *object;
    ActorRecord *state;
    u8 saved_x;
    s16 saved_height;
    u8 saved_y;
    s32 kind;
    u8 call_x;
    u8 call_y;

    saved_kind = spawn_kind;
    state = 0;
    saved_x = tile_x;
    saved_height = height;
    saved_y = tile_y;
    object = allocate_list_node(0x112, &scene_object_list_anchor.next);
    if (object != 0) {
        state = NODE_BODY(object);
        state->species = MONSTER_WALL_OF_ICE;
        kind = (s16) saved_kind;
        if (kind == 1) {
            state->flags14 = (s32) (state->flags14 | ACTOR_CLASS_ENABLED);
            state->flags1C = (s32) (state->flags1C | ACTOR_PLAYER_SIDE);
        }
        register_node(object, project_sprite_chain);
        position = object->position;
        position->z.w.i = saved_height;
        sprite = object->sprite;
        sprite->color.c.b = 0x80;
        sprite->color.c.g = 0x80;
        sprite->color.c.r = 0x80;
        sprite->tile_x = saved_x;
        sprite->tile_y = saved_y;
        sprite->scale_y = 0x1800;
        sprite->scale_x = 0x1800;
        select_record_entry_and_value(sprite, &tile_actor_sprite_entries, 0);
        object->update_callback = &update_actor_floor_contact;
        state->unk_8C.handler = &process_actor_status_transitions;
        sprite->room_index = find_active_rect_containing_point(sprite->tile_x, sprite->tile_y);
        set_record_integer_tile_center(position, sprite->tile_x, sprite->tile_y);
        state->ground_height = sample_terrain_surface_height(((u16)(position->x.w.i)), ((u16)(position->y.w.i)), position->z.w.i);
        sprite->color.word = 0x2C808080;
        sprite->flags = (u16) (sprite->flags | 0x8000);
        insert_node_before_primary_actor(object);
        call_x = sprite->tile_x;
        call_y = sprite->tile_y;
        tile_flags = 0x3000;
        if (state->flags1C & ACTOR_PLAYER_SIDE) {
            tile_flags = 0x300;
        }
        cycle_map_cell_flags(call_x, call_y, tile_flags);
        state->action_id = 0xE;
        state->route_room = -1;
        state->flags1C = (s32) (state->flags1C | (ACTOR_REFRESH_GROUND | ACTOR_ASLEEP));
    }
    return state;
}
