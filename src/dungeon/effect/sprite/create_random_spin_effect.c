#include "shared/entity.h"
#include "shared/object_node.h"
#include "shared/sprite_frame_state.h"
#include "common.h"
#include "shared/slus_callbacks.h"
#include "sdk/libc.h"
#include "dungeon/effect/sprite.h"
#include "engine/node.h"
#include "dungeon/data.h"



/* Allocate and initialize a randomized object from the source and initial data. */
ObjectNodeHeader *create_random_spin_effect(FacingTravelSpell *spell, ObjectPosition *origin)
{
    ObjectNodeHeader *object;
    ColorCyclingShrinkEffect *payload;
    SpriteFrameState *part;
    s32 variant_random;
    s32 random_value;

    object = allocate_flagged_object_node(NODE_WITH_SPRITE | NODE_EVICTABLE);
    if (object != 0) {

        payload = NODE_BODY(object);
        object->update_callback = update_color_cycling_shrink_effect;
        payload->owner = spell;
        payload->phase = 0;
        payload->elapsed_ticks = 0;

        variant_random = rand();
        payload->color_step = variant_random % 7;
        payload->duration = spell->duration;

        random_value = rand();
        payload->orbit_angle = random_value % 0x1000;
        payload->target = spell->target;

        part = object->sprite;
        part->color.c.r = part->color.c.g = part->color.c.b = COLOR_NEUTRAL_LEVEL;
        part->clut = CLUT_ID(16, 504);
        part->source = tinted_sprite_entries;
        part->flags = part->flags | (SPRITE_SET_SEMI_TRANS | SPRITE_SEMI_TRANS);
        part->tpage_abr |= BLEND_ADD;
        part->flags |= SPRITE_OWN_CLUT;

        random_value = rand();

        part->angle_z = random_value % 0x1000;
        part->scale_x = part->scale_y = ONE / 4;
        register_node(object, project_sprite_chain);

        *object->position = *origin;
        return object;
    }
    return NULL;
}
