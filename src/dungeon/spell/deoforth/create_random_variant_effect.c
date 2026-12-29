#include "slus.h"
#include "engine/graphics.h"
#include "shared/object_node.h"
#include "shared/sprite_frame_state.h"
#include "common.h"

#include "sdk/libc.h"
#include "engine/node.h"
#include "dungeon/data.h"
#include "dungeon/effect/shade.h"
#include "dungeon/effect.h"

/* Creates an additive burst sprite for a spell at the origin, with a random color step and rotation and a size set by
 * the spell's duration. */
ObjectNodeHeader *create_random_variant_effect(DirectedMovementSpell *owner, ObjectPosition *origin) {
    s32 scale;
    s32 variant_random;
    s32 angle_random;
    SpriteFrameState *render_data;
    ColorCyclingBurstEffect *burst;
    ObjectNodeHeader *object;

    object = allocate_flagged_object_node(NODE_WITH_SPRITE | NODE_EVICTABLE);
    if (object != 0) {
        burst = NODE_BODY(object);
        object->update_callback = animate_color_cycling_sprite_burst;
        burst->owner = owner;
        burst->phase = 0;
        burst->elapsed_ticks = 0;
        variant_random = rand();
        burst->color_step = variant_random % 7;
        burst->duration = owner->duration;
        render_data = object->sprite;
        render_data->color.c.r = render_data->color.c.g = render_data->color.c.b = COLOR_NEUTRAL_LEVEL;
        render_data->clut = CLUT_ID(DUNGEON_EFFECT_CLUT_X, DUNGEON_EFFECT_CLUT_Y);
        render_data->flags = render_data->flags | (SPRITE_SET_SEMI_TRANS | SPRITE_SEMI_TRANS);
        render_data->tpage_abr |= BLEND_ADD;
        render_data->flags |= SPRITE_OWN_CLUT;
        select_record_entry_and_value(render_data, &random_variant_sprite_entries, 0);
        angle_random = rand();
        render_data->angle_z = angle_random % 0x1000;
        scale = 0x1400 / burst->duration;
        render_data->scale_x = render_data->scale_y = scale;
        register_node(object, draw_linked_sprites_clipped);
        *object->position = *origin;
        return object;
    }
    return NULL;
}
