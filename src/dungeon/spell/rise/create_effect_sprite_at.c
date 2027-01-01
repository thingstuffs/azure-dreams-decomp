#include "shared/entity.h"
#include "shared/object_node.h"
#include "shared/sprite_frame_state.h"
#include "common.h"
#include "shared/dungeon_sprite_data.h"
#include "shared/slus_callbacks.h"
#include "shared/dungeon_moving_views.h"
#include "engine/node.h"
#include "dungeon/effect/motion.h"
#include "dungeon/effect/spell_effect.h"
#include "slus.h"

/* Creates a double-size effect sprite at the given point, handled by retire_finished_sprite_effect. Returns it, or 0
 * if none could be allocated. */
ObjectNodeHeader *create_effect_sprite_at(ObjectPosition *origin) {
    SpriteFrameState *appearance;
    ObjectNodeHeader *object;
    ObjectPosition *position;
    ObjectNodeHeader *result; /* The return value is kept in the separate local result to match the original. */

    object = alloc_flagged_object_node(NODE_WITH_SPRITE | NODE_EVICTABLE);
    if (object != NULL) {
        object->update_callback = retire_finished_sprite_effect;
        appearance = object->sprite;
        appearance->color.c.r = appearance->color.c.g = appearance->color.c.b = COLOR_NEUTRAL_LEVEL;
        select_record_entry_and_value(appearance, effect_sprite_sources, EFFECT_SPRITE_DEFAULT);
        appearance->scale_x = appearance->scale_y = ONE * 2;
        register_node(object, project_sprite_chain);
        position = object->position;
        position->x.w.i = origin->x.w.i;
        position->y.w.i = origin->y.w.i;
        position->z.w.i = origin->z.w.i;
        result = object;
        return result;
    } else {
        result = NULL;
        return result;
    }
}
