#include "shared/actor_status_flags.h"
#include "slus.h"
#include "shared/actor_property_flags.h"
#include "shared/monster_ids.h"
#include "engine/node/allocation.h"
#include "dungeon/level.h"
#include "engine/node.h"
struct Entry;

struct ObjectNodeHeader;
#include "common.h"
#include "dungeon/actor.h"
#include "shared/entity.h"
#include "shared/sprite_frame_state.h"
#include "shared/object_node.h"
#include "m2c_compat.h"

#include "slus/gp_shared_81510.h"
#include "dungeon/actor/state.h"
#include "dungeon/player/object.h"

#include "dungeon/item/find_active_rect_containing_point_api.h"

void advance_actor_status_turn_second(ActorRecord *actor, ObjectPosition *action_context, SpriteFrameState *sprite, ActorRecord *state);
#include "shared/sprite_source.h"
#include "dungeon/actor/position.h"
#include "dungeon/effect/transform.h"

/* Creates a dungeon object at the given tile and initializes its graphics and state. */
void *create_actor_graphics_at_tile(s16 object_kind, u16 tile_x, u16 tile_y, s16 height) {
    s32 tile_flags;
    s16 saved_kind;
    SpriteFrameState *graphics;
    ObjectPosition *position;
    ObjectNodeHeader *object;
    ActorRecord *state;
    u8 saved_x;
    s16 saved_height;
    u8 saved_y;
    s32 kind;
    u8 call_x;
    u8 call_y;

    saved_kind = object_kind;
    state = NULL;
    saved_x = tile_x;
    saved_height = height;
    saved_y = tile_y;
    object = allocate_list_node(0x112, &scene_object_list_anchor.next);
    if (object != NULL) {
        state = NODE_BODY(object);
        state->species = MONSTER_WALL_OF_ICE;
        kind = (s16) saved_kind;
        if (kind == 1) {
            state->flags14 = (s32) (state->flags14 | ACTOR_CLASS_ENABLED);
            state->flags1C = (s32) (state->flags1C | ACTOR_PLAYER_SIDE);
        }
        register_node(object, &render_actor_part_chain);
        position = object->position;
        position->z.w.i = saved_height;
        graphics = object->sprite;
        graphics->tile_x = saved_x;
        graphics->tile_y = saved_y;
        select_record_entry_and_value(graphics, ice_wall_sprite_source, 0);
        graphics->clut = 0x7E02;
        graphics->scale_x = 0x1800;
        graphics->scale_y = 0x2000;
        graphics->flags = (u16) (graphics->flags | 0xC);
        graphics->tpage_abr = (u16) (graphics->tpage_abr | 0x20);
        graphics->flags = (u16) (graphics->flags | 0x100);
        object->update_callback = &dispatch_actor_actions_and_integrate_gravity;
        state->unk_8C.handler = &advance_actor_status_turn_second;
        graphics->room_index = find_active_rect_containing_point(graphics->tile_x, graphics->tile_y);
        set_record_integer_tile_center(position, graphics->tile_x, graphics->tile_y);
        state->ground_height = sample_terrain_surface_height(((u16)(position->x.w.i)), ((u16)(position->y.w.i)), position->z.w.i);
        graphics->color.word = 0x808080;
        graphics->flags = (u16) (graphics->flags | 0x8000);
        insert_node_before_primary_actor(object);
        call_x = graphics->tile_x;
        call_y = graphics->tile_y;
        tile_flags = 0x3000;
        if (state->flags1C & ACTOR_PLAYER_SIDE) {
            tile_flags = 0x300;
        }
        cycle_map_cell_flags(call_x, call_y, tile_flags);
        state->action_id = 0xE;
        state->route_room = -1;
        state->unk_9E = 0;
        state->flags1C = (s32) (state->flags1C | (ACTOR_REFRESH_GROUND | ACTOR_ASLEEP));
    }
    return state;
}
