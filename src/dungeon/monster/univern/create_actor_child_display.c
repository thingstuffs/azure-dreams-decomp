#include "shared/entity.h"
#include "engine/node/registration.h"
#include "shared/actor_status_flags.h"
#include "shared/actor_property_flags.h"
#include "shared/actor_status_ids.h"
#include "shared/object_node.h"
#include "dungeon/monster/univern/create_actor_child_display.h"
#include "shared/monster_ids.h"
#include "dungeon/actor/state_ids.h"
#include "shared/sprite_frame_state.h"
#include "dungeon/effect/sprite.h"
#include "dungeon/monster/death.h"
#include "dungeon/actor.h"
#include "slus/data.h"
#include "dungeon/monster/univern.h"

/* Allocates and initializes an object and its child display items. */
/* Creates Univern with frames at univern_slot_a_direction_frames and a directional child display linked to the actor's sprite
 * resources. */
void *spawn_univern_actor(s32 kind, s32 tile_x, s32 tile_y, s32 copy_value)
{
    ObjectNodeHeader *root;
    ObjectPosition *copy;
    s32 outer_index;
    s32 saved_kind;
    s32 height_or_entry;
    s16 saved_tile_y;
    u16 saved_tile_x;
    ActorRecord *object;
    ActorRecord *stable_object;
    s32 kind_copy;
    SpriteFrameState *part;
    ObjectNodeHeader *allocated;
    ObjectNodeHeader **allocation_pool;

    saved_kind = kind;
    object = 0;
    saved_tile_x = tile_x;
    allocation_pool = &scene_object_list_anchor.next;

    height_or_entry = copy_value;
    saved_tile_y = tile_y;
    allocated = allocate_list_node(0x112, allocation_pool);
    kind_copy = saved_kind;
    root = allocated;
    if (allocated != 0) {
        ObjectNodeHeader *init_root;
        void *setup;
        void *part_callback;
        s32 object_flags;
        s32 state_flags;

        object = NODE_BODY(allocated);
        init_root = allocated;
        setup = project_sprite_chain;
        init_root->update_callback = update_univern_motion_and_facing;
        object->species = MONSTER_UNIVERN;
        register_node(init_root, setup);

        part_callback = univern_direction_frames;
        copy = root->position;
        copy->z.w.i = height_or_entry;
        stable_object = object;
        part = root->sprite;
        part->frameTable = part_callback;
        part->tile_x = saved_tile_x;
        part->tile_y = saved_tile_y;

        if ((saved_kind & 3) == 1) {
            object_flags = object->flags14 | (ACTOR_CLASS_ENABLED | ACTOR_PARTY_MEMBER);
            state_flags = object->flags1C | (ACTOR_PLAYER_SIDE | ACTOR_PARTY_MEMBER);
            object->flags14 = object_flags;
            object->flags1C = state_flags;
        } else if ((saved_kind & 3) >= 2) {
            object_flags = object->flags14 | ACTOR_CLASS_ENABLED;
            state_flags = object->flags1C | ACTOR_PLAYER_SIDE;
            object->flags14 = object_flags;
            object->flags1C = state_flags;
        } else {
            object_flags = saved_kind & ~3;
            if ((s16)object_flags == 0) {
                if ((object->flags14 & ACTOR_RESIST_SLEEP) == 0) {
                    if (generate_random_value() & 1) {
                        object->flags1C |= ACTOR_ASLEEP;
                        set_or_clear_actor_status_slot(object, STATUS_SLEEP,
                            (generate_random_value() & 0x3F) | 0x20);
                        part->frameTable = univern_alt_spawn_direction_frames;
                    }
                }
            }
        }

        initialize_actor_sprite_and_animation(root, copy, part,(s16)((s16)kind_copy));

        outer_index = 0;
        stable_object->action_id = ACTOR_STATE_NONE;
        stable_object->route_room = -1;
        stable_object->action_callback.handler = dispatch_univern_actions;
        object->flags1C |= ACTOR_HOVERING;
        stable_object->height_offset.parts.high = -48;
        stable_object->tail.scratch.univern.bob_frame = 0;
        stable_object->action_count = 1;
        stable_object->action_state_flags |= 0x4000;

        do {
            s32 child_count;


            allocated = allocate_list_node(0x112, &scene_object_list_anchor.next);
            stable_object->action_data.child_nodes[outer_index] = allocated;
            if (allocated != 0) {
                s32 item_index;
                s32 more_items;

                saved_kind = (s32)NODE_BODY(allocated);
                ((BlockSpriteBody *)saved_kind)->entry_count = 1;
                item_index = 0;
                do {
                    BlockSpriteBody *block;
                    SpriteFrameState *item;
                    void **frame_slot;
                    s32 direction_index;
                    struct SpriteBundle **part_value;
                    ObjectNodeHeader *outer_child;

                    block = (BlockSpriteBody *)saved_kind;
                    item = &block->entries[item_index];
                    block->flags |= 0x8000;
                    part_value = part->animation_resource;
                    item->tpage_abr = 0x20;
                    item->color.word = 0x00808080;
                    item->animation_resource = part_value;
                    outer_child = stable_object->action_data.child_nodes[outer_index];
                    height_or_entry = 0;
                    outer_child->update_callback = child_object_update_address;
                    frame_slot = &item->frameTable;
                    *frame_slot = univern_frame_set;
                    direction_index = ((view_facing_angle_alias +
                        object->facing + 0x100) >> 9) & 7;
                    select_sprite_entry(item,
                        univern_frame_set[direction_index], height_or_entry);
                    item_index++;
                    block->source_id = 1;
                    set_animation_child_source(part, child_texture_entries, 1);
                    more_items = item_index < block->entry_count;
                    block->owner_flags = &root->flags;
                } while (more_items);
            }

            child_count = stable_object->action_count;
            outer_index++;
            if (outer_index >= child_count) {
                break;
            }
        } while (1);

        try_move_actor_to_valid_position(stable_object, copy, part, object);
    }
    return object;
}
