#include "shared/actor_status_flags.h"
#include "shared/actor_property_flags.h"
/* Entity sprite initialization. */
#include "dungeon/effect/entity_sprite_initialization_g00339.h"
#include "dungeon/effect.h"
#include "shared/sprite_frame_state.h"
#include "dungeon/actor/state_ids.h"
#include "shared/monster_ids.h"
#include "dungeon/effect_callbacks_api.h"
#include "dungeon/level/tile.h"
#include "sdk/gpu_codes.h"

/* Initialize the entity sprite position, scale, color, and active state. */
void initialize_entity_sprite_effect(ObjectNodeHeader *node, ObjectPosition *position, SpriteFrameState *sprite, s16 unused)
{
    ActorRecord *state = NODE_BODY(node);

    sprite->room_index =
        find_active_rect_containing_point(sprite->tile_x, sprite->tile_y);
    set_record_integer_tile_center(position, sprite->tile_x, sprite->tile_y);

    state->ground_height =
        sample_terrain_surface_height(position->x.w.i, position->y.w.i,
                      position->z.w.i - 0x20);

    sprite->scale_x = sprite->scale_y = ONE;
    sprite->color.word = GPU_COLOR_WORD(GPU_POLY_FT4, 0x808080);
    sprite->flags |= SPRITE_OFFSCREEN;
    insert_node_before_primary_actor(node);

    cycle_map_cell_flags(sprite->tile_x, sprite->tile_y,
                  (state->flags1C & ACTOR_PLAYER_SIDE) ? TILE_PLAYER_SIDE_COUNT_MASK : TILE_OTHER_SIDE_COUNT_MASK);

    state->tail.scratch.common.unk_AC.parts.action_marker = 1;
    state->movement_queue_state = 0;
    state->flags1C |= ACTOR_REFRESH_GROUND;
    create_tracked_effect(node, 0, &sprite->frameTable, &state->facing);
}

/* Create an object and initialize its components and flags from the mode and supplied values. */
void *create_actor_node_at_tile(s16 mode, s32 tile_x, s32 tile_y, s32 spawn_height,
                    SpritePartCommand *sprite_source)
{
    s16 saved_tile_x;
    SpriteFrameState *sprite;
    s16 saved_height;
    ActorRecord *saved_work;
    s16 saved_tile_y;
    s32 kind;
    s16 kind_test;
    s32 flags_14;
    s32 flags_1c;
    ObjectPosition *position;
    ObjectNodeHeader *obj;
    ActorRecord *work;

    work = 0;
    saved_tile_x = tile_x;
    saved_height = spawn_height;
    saved_tile_y = tile_y;
    obj = allocate_list_node(NODE_WITH_ANIMATION, &scene_object_list_anchor.next);
    if (obj != 0) {
        work = NODE_BODY(obj);
        obj->update_callback = update_actor_motion_and_rendering;
        work->species = MONSTER_MANOEVA;
        register_node(obj, project_sprite_chain);

        position = obj->position;
        position->z.w.i = saved_height;
        sprite = obj->sprite;
        kind_test = 1;
        sprite->tile_y = saved_tile_y;
        saved_work = work;
        sprite->tile_x = saved_tile_x;

        kind = mode & 3;
        if (kind == kind_test) {
            flags_14 = work->flags14 | (ACTOR_CLASS_ENABLED | ACTOR_PARTY_MEMBER);
            flags_1c = work->flags1C | (ACTOR_PLAYER_SIDE | ACTOR_PARTY_MEMBER);
        } else {
            kind_test = kind < 2;
            if (kind_test) {
                goto post_kind;
            }
            flags_14 = work->flags14 | ACTOR_CLASS_ENABLED;
            flags_1c = work->flags1C | ACTOR_PLAYER_SIDE;
        }
        work->flags14 = flags_14;
        work->flags1C = flags_1c;

post_kind:
        initialize_entity_sprite_effect(obj, position, sprite, mode);
        saved_work->action_id = ACTOR_STATE_NONE;
        saved_work->route_room = -1;
        saved_work->action_callback.handler = dispatch_target_action;
        sprite->source = sprite_source;
    }
    return work;
}
