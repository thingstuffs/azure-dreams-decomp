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

/* Create up to eight snowball targets at the positions for this round, all using the same sprite source table. */
void create_snowball_targets(TownCollectionSequence *owner) {
    s32 slot_index;
    SpriteFrameState *sprite;
    ObjectNodeHeader *object;
    ObjectPosition *position;

    for (slot_index = SNOWBALL_LAST_TARGET; slot_index >= 0; slot_index--) {
        object = alloc_list_node(NODE_WITH_ANIMATION | NODE_TOWN_OBJECT, &scene_object_list_anchor.next);
        owner->targets[slot_index] = object;
        if (object != NULL) {
            SnowballTargetBody *target = NODE_BODY(object);

            object->update_callback = update_snowball_target;
            register_node(object, project_sprite_chain);
            target->sequence = owner;
            position = object->position;
            sprite = object->sprite;
            position->x.w.i = snowball_target_spawn_positions[owner->round_index][slot_index].x;
            position->y.w.i = snowball_target_spawn_positions[owner->round_index][slot_index].y;
            sprite->tpage_abr = BLEND_ADD_QUARTER;
            sprite->color.word = 0;
            sprite->scale_x = sprite->scale_y = ONE;
            sprite->flags |= SPRITE_SET_SEMI_TRANS | SPRITE_SEMI_TRANS;
            select_record_entry_and_value(sprite, snowball_target_sprite_sources, 0);
        }
    }
}

