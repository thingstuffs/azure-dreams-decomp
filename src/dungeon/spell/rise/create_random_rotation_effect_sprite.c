#include "shared/object_node.h"
#include "shared/sprite_frame_state.h"
#include "shared/sprite_source.h"
#include "common.h"
#include "shared/slus_callbacks.h"
#include "shared/dungeon_moving_views.h"
#include "sdk/libc.h"
#include "dungeon/effect/motion.h"
#include "dungeon/effect/spell_effect.h"
#include "slus.h"
#include "engine/node/registration.h"
#include "dungeon/data.h"

/* Create a flight trail sprite at the given point. Its first update clears the random starting rotation, and each
 * update keeps the spell busy. */
ObjectNodeHeader *create_random_rotation_effect_sprite(struct OrbitBurstSpell *owner, ObjectPosition *position) {
    s32 random_value;
    s32 random_rotation;
    SpriteFrameState *visual;
    ObjectNodeHeader *object;
    LinkedCounterSpriteBody *body;
    ObjectPosition *object_pos;
    u16 pos_z;
    ObjectNodeHeader *result;

    object = alloc_flagged_object_node(NODE_WITH_SPRITE | NODE_EVICTABLE);
    if (object != NULL) {
        object->update_callback = update_flight_sprite_at_random_rate;
        visual = object->sprite;
        body = NODE_BODY(object);
        body->owner = owner;
        visual->color.c.r = visual->color.c.g = visual->color.c.b = COLOR_NEUTRAL_LEVEL;
        select_record_entry_and_value(visual, orbit_burst_effect_sprite_entries, 0);
        visual->scale_x = visual->scale_y = ONE;
        random_rotation = rand();
        random_value = random_rotation;
        if (random_value < 0) {
            random_rotation = random_value + 0xFFF;
        }
        visual->angle_z = (random_value % 4096);
        register_node(object, project_sprite_chain);
        object_pos = object->position;
        object_pos->x.w.i = position->x.w.i;
        object_pos->y.w.i = position->y.w.i;
        pos_z = position->z.w.i;
        result = object;
        object_pos->z.w.i = pos_z;
        return result;
    } else {
        result = NULL;
        return result;
    }
}
