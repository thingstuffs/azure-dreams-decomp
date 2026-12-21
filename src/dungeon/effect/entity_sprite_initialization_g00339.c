#include "shared/actor_status_flags.h"
#include "shared/actor_property_flags.h"
/* Entity sprite initialization (G00339). */
/* Original-file evidence: inferred (adjacency/recipe/locality), inferred-strong - CL:dungeon/func_800ACB90. */
#include "dungeon/effect/entity_sprite_initialization_g00339.h"
#include "dungeon/effect.h"
#include "shared/sprite_frame_state.h"
#include "dungeon/effect_callbacks_api.h"

/* Initialize the entity sprite position, scale, color, and active state. */
void initialize_entity_sprite_effect(ObjectNodeHeader *node, ObjectPosition *position, SpriteFrameState *sprite, s16 unused)
{
    ActorRecord *state = NODE_BODY(node);

    sprite->room_index =
        find_active_rect_containing_point(sprite->tile_x, sprite->tile_y);
    set_record_integer_tile_center(position, sprite->tile_x, sprite->tile_y);

    state->ground_height =
        sample_terrain_surface_height(((u16)position->x.w.i), ((u16)position->y.w.i),
                      ((u16)position->z.w.i) - 0x20);

    sprite->scale_y = 0x1000;
    sprite->scale_x = 0x1000;
    sprite->color.word = 0x2C808080;
    sprite->flags |= 0x8000;
    insert_node_before_primary_actor(node);

    cycle_map_cell_flags(sprite->tile_x, sprite->tile_y,
                  (state->flags1C & 0x2000) ? 0x300 : 0x3000);

    state->tail.scratch.common.unk_AC.parts.action_marker = 1;
    state->movement_queue_state = 0;
    state->flags1C |= 0x40000000;
    create_tracked_effect(node, 0, &sprite->frameTable, &state->facing);
}

/* Create an object and initialize its components and flags from the mode and supplied values. */
void *create_actor_node_at_tile(s16 mode, s32 part_b_byte_24, s32 part_b_byte_25, s32 part_a_value,
                    void *sprite_source)
{
    s16 saved_byte_24;
    SpriteFrameState *sprite;
    s16 part_a_s16;
    ActorRecord *saved_work;
    s16 byte_25;
    s32 kind;
    s16 kind_test;
    s32 flags_14;
    s32 flags_1c;
    ObjectPosition *position;
    ObjectNodeHeader *obj;
    ActorRecord *work;
    s16 init_mode;

    work = 0;
    saved_byte_24 = part_b_byte_24;
    part_a_s16 = part_a_value;
    byte_25 = part_b_byte_25;
    obj = allocate_list_node(0x112, &scene_object_list_anchor.next);
    init_mode = mode;
    if (obj != 0) {
        work = NODE_BODY(obj);
        obj->update_callback = update_actor_motion_and_rendering;
        work->species = 0x1E;
        register_node(obj, project_sprite_chain);

        position = obj->position;
        position->z.w.i = part_a_s16;
        sprite = obj->sprite;
        kind_test = 1;
        sprite->tile_y = byte_25;
        saved_work = work;
        sprite->tile_x = saved_byte_24;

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
        initialize_entity_sprite_effect(obj, position, sprite, init_mode);
        saved_work->action_id = 0xFF;
        saved_work->route_room = -1;
        saved_work->unk_8C.handler = dispatch_target_action;
        sprite->source = sprite_source;
    }
    return work;
}
