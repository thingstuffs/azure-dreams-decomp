#include "shared/entity.h"
#include "shared/object_node.h"
#include "shared/sprite_frame_state.h"
#include "common.h"
#include "engine/node.h"
#include "dungeon/effect/sprite.h"
#include "dungeon/effect.h"

/* Creates a ramping color effect at the origin, shifted in Z by three quarters of the offset, that grows up to that
 * offset. */
ObjectNodeHeader *create_offset_color_effect(ColorCyclingShrinkEffect *source_effect, ObjectPosition *origin,
                                             s16 offset) {
    ObjectPosition *position;
    ObjectNodeHeader *obj;
    SpriteFrameState *scale_state;

    obj = alloc_flagged_object_node(NODE_WITH_SPRITE | NODE_EVICTABLE);
    if (obj != NULL) {
        OffsetColorEffectBody *init_state;

        obj->update_callback = update_ramping_color_effect;
        register_node(obj, draw_four_shaded_quads);

        init_state = NODE_BODY(obj);
        init_state->owner = source_effect->owner;
        init_state->elapsed_ticks = 0;
        init_state->reserved_06 = 0;
        init_state->extent = 0;
        init_state->max_extent = offset;
        init_state->clut = CLUT_ID(DUNGEON_EFFECT_CLUT_X, DUNGEON_EFFECT_CLUT_Y);
        init_state->brightness = 0;

        scale_state = obj->sprite;
        scale_state->scale_x = scale_state->scale_y = ONE;

        position = obj->position;
        *position = *origin;

        position->z.w.i += offset * 3 / 4;
        return obj;
    }
    return NULL;
}
