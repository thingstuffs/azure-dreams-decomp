#include "shared/object_node.h"
#include "shared/sprite_frame_state.h"
#include "common.h"
#include "shared/slus_callbacks.h"
#include "dungeon/effect/motion.h"
#include "dungeon/effect/spell_effect.h"
#include "slus.h"

#include "shared/sprite_source.h"
#include "engine/node/registration.h"
#include "dungeon/data.h"

/* Create the positioned sprite that advances the controller's counter. */
ObjectNodeHeader *allocate_effect_at_coordinates(struct OrbitBurstSpell *owner, ObjectPosition *source_coords) {
    SpriteFrameState *sprite;
    ObjectNodeHeader *object;
    LinkedCounterSpriteBody *body;
    ObjectPosition *coords;

    object = allocate_flagged_object_node(NODE_WITH_SPRITE | NODE_EVICTABLE);
    if (object != NULL) {
        object->update_callback = animate_sprite_once_marking_owner_busy;
        sprite = object->sprite;
        body = NODE_BODY(object);
        body->owner = owner;
        sprite->color.c.r = sprite->color.c.g = sprite->color.c.b = COLOR_NEUTRAL_LEVEL;
        select_record_entry_and_value(sprite, &orbit_burst_effect_sprite_entries, 0);
        sprite->scale_x = sprite->scale_y = ONE;
        register_node(object, project_sprite_chain);
        coords = object->position;
        coords->x.w.i = source_coords->x.w.i;
        coords->y.w.i = source_coords->y.w.i;
        coords->z.w.i = source_coords->z.w.i;
        return object;
    } else {
        return NULL;
    }
}
