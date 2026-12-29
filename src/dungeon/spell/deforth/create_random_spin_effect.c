#include "shared/entity.h"
#include "shared/object_node.h"
#include "shared/sprite_frame_state.h"
#include "common.h"
#include "shared/slus_callbacks.h"
#include "sdk/libc.h"
#include "dungeon/effect/sprite.h"
#include "engine/node.h"
#include "dungeon/data.h"
#include "dungeon/effect.h"



/* Create a quarter-size sprite at the origin with the spell's target and duration and random starting color step,
 * orbit angle and rotation. */
ObjectNodeHeader *create_random_spin_effect(FacingTravelSpell *spell, ObjectPosition *origin)
{
    ObjectNodeHeader *object;
    ColorCyclingShrinkEffect *body;
    SpriteFrameState *sprite;
    s32 variant_random;
    s32 roll;

    object = allocate_flagged_object_node(NODE_WITH_SPRITE | NODE_EVICTABLE);
    if (object != 0) {

        body = NODE_BODY(object);
        object->update_callback = update_color_cycling_shrink_effect;
        body->owner = spell;
        body->phase = 0;
        body->elapsed_ticks = 0;

        variant_random = rand();
        body->color_step = variant_random % 7;
        body->duration = spell->duration;

        roll = rand();
        body->orbit_angle = roll % 0x1000;
        body->target = spell->target;

        sprite = object->sprite;
        sprite->color.c.r = sprite->color.c.g = sprite->color.c.b = COLOR_NEUTRAL_LEVEL;
        sprite->clut = CLUT_ID(16, EFFECT_PALETTE_ROW_Y);
        sprite->source = tinted_sprite_entries;
        sprite->flags = sprite->flags | (SPRITE_SET_SEMI_TRANS | SPRITE_SEMI_TRANS);
        sprite->tpage_abr |= BLEND_ADD;
        sprite->flags |= SPRITE_OWN_CLUT;

        roll = rand();

        sprite->angle_z = roll % 0x1000;
        sprite->scale_x = sprite->scale_y = ONE / 4;
        register_node(object, project_sprite_chain);

        *object->position = *origin;
        return object;
    }
    return NULL;
}
