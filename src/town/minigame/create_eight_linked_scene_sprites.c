#include "town/minigame/object_setup.h"
#include "town/minigame/snowball.h"
#include "common.h"
#include "shared/dungeon_moving_views.h"
#include "shared/sprite_frame_state.h"
#include "shared/object_node.h"
#include "shared/slus_callbacks.h"
#include "engine/node/allocation.h"
#include "slus.h"
#include "town/minigame.h"
#include "engine/node/registration.h"

/* Create and initialize eight child objects using the owner's image table selection. */
void create_eight_linked_scene_sprites(TownCollectionSequence *owner) {
    s32 slot_index;
    SpriteFrameState *object_data;
    ObjectNodeHeader *object;
    ObjectPosition *image;

    for (slot_index = 7; slot_index >= 0; slot_index--) {
        object = allocate_list_node(NODE_WITH_ANIMATION | NODE_TOWN_OBJECT, &scene_object_list_anchor.next);
        owner->targets[slot_index] = object;
        if (object != 0) {
            SnowballTargetBody *target = NODE_BODY(object);

            object->update_callback = update_snowball_target;
            register_node(object, project_sprite_chain);
            target->sequence = owner;
            image = object->position;
            object_data = object->sprite;
            image->x.w.i = snowball_target_spawn_positions[owner->round_index][slot_index].x;
            image->y.w.i = snowball_target_spawn_positions[owner->round_index][slot_index].y;
            object_data->tpage_abr = BLEND_ADD_QUARTER;
            object_data->color.word = 0;
            object_data->scale_x = object_data->scale_y = ONE;
            object_data->flags |= SPRITE_SET_SEMI_TRANS | SPRITE_SEMI_TRANS;
            select_record_entry_and_value(object_data, snowball_target_sprite_sources, 0);
        }
    }
}

