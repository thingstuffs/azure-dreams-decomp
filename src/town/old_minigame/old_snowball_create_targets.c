#include "common.h"
#include "shared/object_node.h"
#include "shared/sprite_frame_state.h"
#include "town/scene/collection.h"
#include "town/scene/object.h"
#include "town/scene/score_sprite_data.h"
#include "town/devkit/old_minigame_imports.h"

#include "town/scene/object/menu_visual_data.h"

/* Create the current round's eight snowball targets at the positions of that round, with their update and draw
 * callbacks. */
void old_snowball_create_targets(TownCollectionSequence *owner)
{
    s32 slot;

    for (slot = SNOWBALL_LAST_TARGET; slot >= 0; slot--) {
        ObjectNodeHeader *object = allocate_list_node_800374FC(0x136, &old_minigame_node_list);
        owner->targets[slot] = object;
        if (object != 0) {
            ObjectPosition *position;
            SpriteFrameState *sprite;
            SnowballTargetBody *target;

            object->update_callback = old_snowball_update_target;
            register_node_8003BC18(object, project_sprite_chain_8003C558);
            target = NODE_BODY(object);
            target->sequence = owner;
            position = object->position;
            sprite = object->sprite;
            position->x.w.i = old_snowball_target_positions[owner->round_index][slot].x;
            position->y.w.i = old_snowball_target_positions[owner->round_index][slot].y;
            sprite->tpage_abr = BLEND_ADD_QUARTER;
            sprite->color.word = 0;
            sprite->scale_x = sprite->scale_y = ONE;
            sprite->flags |= SPRITE_SET_SEMI_TRANS | SPRITE_SEMI_TRANS;
            select_record_entry_and_value_80034A1C(sprite, old_snowball_target_frames, 0);
        }
    }
}
