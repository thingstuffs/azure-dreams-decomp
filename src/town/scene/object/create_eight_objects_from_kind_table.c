#include "common.h"
#include "shared/object_node.h"
#include "shared/sprite_frame_state.h"
#include "town/scene/collection.h"
#include "town/scene/object.h"
#include "town/scene/score_sprite_data.h"
#include "town/devkit/old_minigame_imports.h"

#include "town/scene/object/menu_visual_data.h"

/* Create and initialize the owner's eight objects using its kind-specific table. */
void create_eight_objects_from_kind_table(TownCollectionSequence *owner)
{
    s32 slot;

    for (slot = 7; slot >= 0; slot--) {
        ObjectNodeHeader *object = func_800374FC(0x136, &scene_object_factory_data);
        owner->targets[slot] = object;
        if (object != 0) {
            ObjectPosition *position;
            SpriteFrameState *sprite;
            SnowballTargetBody *target;

            object->update_callback = D_80528B94;
            func_8003BC18(object, score_sprite_draw_callback_address);
            target = NODE_BODY(object);
            target->sequence = owner;
            position = object->position;
            sprite = object->sprite;
            position->x.w.i = kind_table_object_positions[owner->round_index][slot].x;
            position->y.w.i = kind_table_object_positions[owner->round_index][slot].y;
            sprite->tpage_abr = 0x60;
            sprite->color.word = 0;
            sprite->scale_y = 0x1000;
            sprite->scale_x = 0x1000;
            sprite->flags |= SPRITE_SET_SEMI_TRANS | SPRITE_SEMI_TRANS;
            func_80034A1C(sprite, kind_table_target_initial_frames, 0);
        }
    }
}
