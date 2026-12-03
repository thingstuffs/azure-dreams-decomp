#include "town/minigame/object_setup.h"
#include "town/minigame/snowball.h"
#include "common.h"
#include "shared/dungeon_moving_views.h"
#include "shared/sprite_frame_state.h"
#include "shared/object_node.h"
#include "shared/slus_callbacks.h"
#include "shared/object_payload.h"
#include "engine/node/allocation.h"
#include "slus.h"
#include "town/minigame.h"

   /* (u8 *)arg0 + count * 4 in create_eight_linked_scene_sprites */


extern s32 register_node(); /* Unprototyped: two, three or four arguments; retail reads only the node and draw key. */



/* Create and initialize eight child objects using the owner's image table selection. */
void create_eight_linked_scene_sprites(TownCollectionSequence *owner) {
    s32 slot_offset;
    s32 slot_index;
    SpriteFrameState *object_data;
    ObjectNodeHeader *object;
    ObjectPosition *image;

    slot_index = 7;
    do {
        object = allocate_list_node(0x136, &scene_object_list_anchor.next);
        ((ObjectPayloadView *)((u8 *)owner + slot_index * 4))->unk_08 = object;
        slot_offset = slot_index * 4;
        if (object != 0) {
            SnowballTargetBody *target = NODE_BODY(object);

            object->update_callback = D_80022698;
            register_node(object, project_sprite_chain);
            target->sequence = owner;
            image = object->position;
            object_data = object->sprite;
            image->x.w.i = snowball_target_spawn_positions[owner->round_index.s][slot_index].x;
            image->y.w.i = snowball_target_spawn_positions[owner->round_index.s][slot_index].y;
            object_data->tpage_abr = 0x60;
            object_data->color.word = 0;
            object_data->scale_y = 0x1000;
            object_data->scale_x = 0x1000;
            object_data->flags |= 0xC;
            select_record_entry_and_value(object_data, snowball_target_sprite_sources, 0);
        }
        slot_index--;
    } while (slot_index >= 0);
}

/* MECHANISM: Two-u16 table records force one snowball_target_spawn_positions base and lhu offsets 0/2.
   Array decay holds D_80022698 in s6; count-indexed slot access lets strength reduction
   place s3 after both held bases, reproducing the -0x30 frame, save order, and loop CFG. */
