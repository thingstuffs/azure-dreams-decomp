#include "shared/object_node.h"
#include "dungeon/effect/sprite/create_coordinate_sprite_effect.h"
#include "common.h"
#include "shared/slus_callbacks.h"
#include "shared/dungeon_moving_views.h"
#include "engine/node.h"
#include "dungeon/effect/sprite.h"
#include "sdk/libgte.h"
#include "slus.h"
#include "m2c_compat.h"



/* Creates an effect at an indexed radial offset from the supplied position. */
ObjectNodeHeader *create_expanding_spiral_effect(SpiralEffectController *owner, ObjectPosition *position, s16 effect_index)
{
    s16 phase_index;
    s32 phase_step;
    SpriteFrameState *sprite;
    ObjectPosition *effect_position;
    ExpandingSpiralBody *spiral;
    ObjectNodeHeader *effect;

    effect = allocate_flagged_object_node(NODE_WITH_SPRITE | NODE_EVICTABLE);
    if (effect != NULL) {
        phase_step = effect_index * 3;
        spiral = NODE_BODY(effect);
        spiral->owner = owner;
        effect->update_callback = update_expanding_spiral_motion;
        phase_index = phase_step % 8;
        spiral->angle = phase_index << 9;
        spiral->radius = 0x20;
        spiral->angle_step = 0;
        spiral->cycle_tick = -8;
        spiral->cycle_index = phase_index;
        spiral->center_x = position->x.w.i;
        spiral->center_y = position->y.w.i;
        spiral->center_z = position->z.w.i;
        sprite = effect->sprite;
        sprite->color.c.r = sprite->color.c.g = sprite->color.c.b = COLOR_NEUTRAL_LEVEL;
        select_record_entry_and_value(sprite, ribbon_sprite_entries, 0);
        sprite->scale_x = sprite->scale_y = ONE * 3 / 2;
        sprite->clut = CLUT_ID(176, EFFECT_PALETTE_ROW_Y);
        sprite->flags |= SPRITE_SET_SEMI_TRANS | SPRITE_SEMI_TRANS;
        sprite->tpage_abr |= BLEND_ADD;
        sprite->flags |= SPRITE_OWN_CLUT;
        register_node(effect, project_sprite_chain);
        effect_position = effect->position;
        effect_position->x.w.i = spiral->center_x +
            ((rsin(spiral->angle) >> 4) *
             spiral->radius >> 8);
        effect_position->y.w.i = spiral->center_y +
            ((rcos(spiral->angle) >> 4) *
             spiral->radius >> 8);
        effect_position->z.w.i = spiral->center_z - 8;
        return effect;
    }
    return 0;
}
