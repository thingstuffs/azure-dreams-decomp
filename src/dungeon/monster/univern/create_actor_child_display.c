#include "shared/entity.h"
#include "engine/node/registration.h"
#include "shared/actor_status_flags.h"
#include "shared/actor_property_flags.h"
#include "shared/actor_status_ids.h"
#include "shared/object_node.h"
#include "dungeon/monster/univern/create_actor_child_display.h"
#include "shared/monster_ids.h"
#include "shared/sprite_frame_state.h"
#include "dungeon/effect/sprite.h"
#include "dungeon/monster/death.h"
#include "dungeon/actor.h"
#include "slus/data.h"

/* Allocates and initializes an object and its child display items. */
/* Creates Univern with frames at univern_slot_a_direction_frames and a directional child display linked to the actor's sprite
 * resources. */
void *spawn_univern_actor(s32 kind, s32 part_byte_24, s32 part_byte_25, s32 copy_halfword)
{
    ObjectNodeHeader *root;
    ObjectPosition *copy;
    s32 outer_index;
    s32 saved_kind;
    s32 saved_halfword;
    s16 saved_byte_25;
    u16 saved_part_byte_24;
    ActorRecord *object;
    void *child_slot;
    ActorRecord *stable_object;
    s32 kind_copy;
    SpriteFrameState *part;
    ObjectNodeHeader *allocated;
    s32 allocation_size;
    ObjectNodeHeader **list_head;

    saved_kind = kind;
    object = 0;
    allocation_size = 0x112;
    saved_part_byte_24 = part_byte_24;
    list_head = &scene_object_list_anchor.next;
    saved_halfword = copy_halfword;
    saved_byte_25 = part_byte_25;
    allocated = allocate_list_node(allocation_size, list_head);
    kind_copy = saved_kind;
    root = allocated;
    if (allocated != 0) {
        {
            ObjectNodeHeader *init_root;
            void *setup;

            object = NODE_BODY(allocated);
            init_root = allocated;
            setup = project_sprite_chain;
            init_root->update_callback = func_8014CBB8;
            object->species = MONSTER_UNIVERN;
            register_node(init_root, setup);
        }

        {
            void *part_callback;

            part_callback = univern_slot_a_direction_frames;
            copy = root->position;
            copy->z.w.i = saved_halfword;
            stable_object = object;
            part = root->sprite;
            part->frameTable = part_callback;
        }
        part->tile_x = saved_part_byte_24;
        part->tile_y = saved_byte_25;

        {
            s32 flags_14;
            s32 flags_1c;

            if ((saved_kind & 3) == 1) {
                flags_14 = object->flags14 | (ACTOR_CLASS_ENABLED | ACTOR_PARTY_MEMBER);
                flags_1c = object->flags1C | (ACTOR_PLAYER_SIDE | ACTOR_PARTY_MEMBER);
                object->flags14 = flags_14;
                object->flags1C = flags_1c;
            } else if ((saved_kind & 3) >= 2) {
                flags_14 = object->flags14 | ACTOR_CLASS_ENABLED;
                flags_1c = object->flags1C | ACTOR_PLAYER_SIDE;
                object->flags14 = flags_14;
                object->flags1C = flags_1c;
            } else {
                flags_14 = saved_kind & ~3;
                if ((s16)flags_14 == 0) {
                    if ((object->flags14 & ACTOR_RESIST_SLEEP) == 0) {
                        if (generate_random_value() & 1) {
                            object->flags1C |= ACTOR_ASLEEP;
                            set_or_clear_actor_status_slot(object, STATUS_SLEEP,
                                (generate_random_value() & 0x3F) | 0x20);
                            part->frameTable = univern_slot_a_sleep_direction_frames;
                        }
                    }
                }
            }
        }

        initialize_actor_sprite_and_animation(root, copy, part, (s16)kind_copy);

        child_slot = stable_object;
        outer_index = 0;
        stable_object->action_id = 0xFF;
        stable_object->route_room = -1;
        stable_object->unk_8C.address = update_entity_movement_animation_and_ground;
        object->flags1C |= 0x40000;
        stable_object->height_offset.parts.high = -48;
        stable_object->unk_A8 = 0;
        stable_object->unk_9E = 1;
        stable_object->action_state_flags |= 0x4000;

        do {

            saved_halfword = (s32)allocate_list_node(0x112, &scene_object_list_anchor.next);
            allocated = (void *)saved_halfword;
            ((ActorRecord *)child_slot)->unk_A4.address = allocated;
            if (allocated != 0) {
                s32 item_offset;
                s32 item_index;
                register ActorRecord *slot_base;
                u8 *direction_table;
                s32 more_items;

                saved_kind = (s32)((u8 *)allocated + 0x20);
                ((BlockSpriteBody *)saved_kind)->entry_count = 1;
                item_index = 0;
                slot_base = child_slot;
                direction_table = univern_slot_a_direction_frames + 0x50;
                item_offset = 8;
                do {
                    SpriteFrameState *item;
                    s32 direction_index;
                    s32 part_value;
                    s32 call_zero;
                    ObjectNodeHeader *child_root;

                    item = (u8 *)(void *)saved_kind + item_offset;
                    ((BlockSpriteBody *)saved_kind)->flags |= 0x8000;
                    part_value = part->animation_resource;
                    item->tpage_abr = 0x20;
                    item->color.word = 0x00808080;
                    item->animation_resource = part_value;
                    child_root = slot_base->unk_A4.address;
                    call_zero = 0;
                    child_root->update_callback = advance_block_sprite_entries;
                    (*(void **)((u8 *)item + 0x2C)) = direction_table;
                    direction_index = ((view_facing_angle_alias +
                        object->facing + 0x100) >> 9) & 7;
                    select_sprite_entry(item,
                        *(u8 *)((uptr)direction_index + (uptr)direction_table), call_zero);
                    item_offset += 0x30;
                    item_index++;
                    ((BlockSpriteBody *)saved_kind)->source_id = 1;
                    set_animation_child_source(part, draw_sprite_effect_quads, 1);
                    more_items = item_index < ((BlockSpriteBody *)saved_kind)->entry_count;
                    ((BlockSpriteBody *)saved_kind)->owner_flags = &root->flags;
                } while (more_items);
            }
            child_slot = (u8 *)child_slot + 4;
            {
                s32 child_count;

                child_count = stable_object->unk_9E;
                outer_index++;
                if (outer_index >= child_count) {
                    break;
                }
            }
        } while (1);

        try_move_actor_to_valid_position(stable_object, copy, part, object);

    }

    return object;
}
